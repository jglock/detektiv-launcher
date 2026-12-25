/* Detektiv Launcher - standalone engine for the TKKG adventure games
 *
 * Contains code derived from ScummVM. ScummVM is the legal property of its
 * developers, whose names are listed in scummvm/COPYRIGHT and scummvm/AUTHORS.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include <chrono>
#include <stdio.h>
#include <time.h>

#include "host/disc.h"
#include "host/system.h"
#include "host/options.h"
#include "test/playthrough.h"

#include "audio/mixer_intern.h"
#include "backends/audiocd/default/default-audiocd.h"
#include "backends/mutex/null/null-mutex.h"
#include "backends/saves/default/default-saves.h"
#include "backends/timer/default/default-timer.h"
#include "common/archive.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/printman.h"
#include "engines/engine.h"
#include "image/png.h"

namespace Host {

static const uint kMixRate = 22050;
static const uint kMixFrames = 512;

static uint64 realMillis() {
	using namespace std::chrono;
	return (uint64)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

// --- Events ---------------------------------------------------------------

void EventManager::track(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP:
		_modifierState = event.kbd.flags;
		break;
	case Common::EVENT_LBUTTONDOWN:
		_buttonState |= LBUTTON;
		_mousePos = event.mouse;
		break;
	case Common::EVENT_LBUTTONUP:
		_buttonState &= ~LBUTTON;
		_mousePos = event.mouse;
		break;
	case Common::EVENT_RBUTTONDOWN:
		_buttonState |= RBUTTON;
		_mousePos = event.mouse;
		break;
	case Common::EVENT_RBUTTONUP:
		_buttonState &= ~RBUTTON;
		_mousePos = event.mouse;
		break;
	case Common::EVENT_MOUSEMOVE:
		_mousePos = event.mouse;
		break;
	case Common::EVENT_QUIT:
		_shouldQuit = true;
		break;
	default:
		break;
	}
}

bool EventManager::pollEvent(Common::Event &event) {
	System *system = static_cast<System *>(g_system);
	system->catchUp();
	Test::feedInput();
	system->refresh();

	if (_queue.empty())
		return false;
	event = _queue.pop();
	track(event);
	return true;
}

void EventManager::pushEvent(const Common::Event &event) {
	if (event.type != Common::EVENT_QUIT || !_shouldQuit)
		_queue.push(event);
}

void EventManager::purge(bool mouse) {
	Common::Queue<Common::Event> rest;
	while (!_queue.empty()) {
		Common::Event event = _queue.pop();
		const bool isMouse = Common::isMouseEvent(event);
		const bool isKey = event.type == Common::EVENT_KEYDOWN || event.type == Common::EVENT_KEYUP;
		if (mouse ? isMouse : isKey) {
			// Buttons and modifiers must stay in step even if nobody sees the event
			const Common::Point pos = _mousePos;
			track(event);
			if (event.type == Common::EVENT_MOUSEMOVE)
				_mousePos = pos;
		} else {
			rest.push(event);
		}
	}
	_queue = rest;
}

void EventManager::purgeMouseEvents() { purge(true); }
void EventManager::purgeKeyboardEvents() { purge(false); }

// --- System ---------------------------------------------------------------

System::System(bool window, bool virtualClock) : _virtualClock(virtualClock), _startTime(realMillis()) {
	_fsFactory = new FileSystem();
	memset(_palette, 0, sizeof(_palette));
	memset(_windowPalette, 0, sizeof(_windowPalette));
	memset(_cursorPalette, 0, sizeof(_cursorPalette));
	if (window)
		_window = new Window();
}

System::~System() {
	delete _sound; // before the mixer it plays
	delete _mixer;
	_screen.free();
	_cursorPixels.free();
	_cursor.pixels.free();
	delete[] _cursorMask;
	delete[] _cursor.mask;
	delete _window;
	if (_log)
		fclose((FILE *)_log);
}

void System::initBackend() {
	_timerManager = new DefaultTimerManager();
	_eventManager = new EventManager();
	_savefileManager = new DefaultSaveFileManager();
	_printingManager = new Common::PrintingManager();
	_mixer = new Audio::MixerImpl(kMixRate, true, kMixFrames);
	_mixer->setReady(true);
	_audiocdManager = new DefaultAudioCDManager();
	if (_window && !_window->open(g_options.fullscreen))
		error("Cannot open a window");
	if (_window && !_virtualClock) {
		_sound = new Sound();
		if (!_sound->open(_mixer, kMixRate)) {
			delete _sound;
			_sound = nullptr;
		}
	}
	initSize(640, 480, nullptr);
	_caughtUp = getMillis(true);
	OSystem::initBackend();
}

void System::unmountDisc() {
	static_cast<FileSystem *>(_fsFactory)->mount(nullptr);
}

bool System::mountDisc(const Common::String &path, bool &complete) {
	unmountDisc();
	DiscImage *image = DiscImage::open(path);
	static_cast<FileSystem *>(_fsFactory)->mount(image);
	complete = image && image->isComplete();
	return image != nullptr;
}

void System::catchUp() {
	if (_catchingUp || !_mixer)
		return;
	_catchingUp = true;

	static_cast<DefaultTimerManager *>(_timerManager)->checkTimers();

	if (_sound) { // the audio thread runs the mixer
		_catchingUp = false;
		return;
	}

	const uint32 now = getMillis(true);
	_pendingFrames += (uint64)(now - _caughtUp) * kMixRate;
	_caughtUp = now;
	byte buffer[kMixFrames * 4];
	while (_pendingFrames >= (uint64)kMixFrames * 1000) {
		_pendingFrames -= (uint64)kMixFrames * 1000;
		_mixer->mixCallback(buffer, sizeof(buffer));
	}
	_catchingUp = false;
}

void System::idle(uint32 ms) {
	if (_virtualClock)
		_clock += ms;
	catchUp();
	refresh();
}

void System::touch() {
	if (_window)
		_window->touch();
}

void System::refresh(bool now) {
	if (!_window)
		return;
	_window->pump(*_eventManager);
	if (_window->optionsWanted())
		showOptions();
	else if (_window->hintsWanted())
		showHints();
	_window->present(_screen, _windowPalette, _cursor, now);
}

void System::releaseButton() {
	if (_eventManager->getButtonState() & Common::EventManager::LBUTTON) {
		Common::Event release;
		release.type = Common::EVENT_LBUTTONUP;
		release.mouse = _eventManager->getMousePos();
		_eventManager->pushEvent(release);
	}
}

void System::showHints() {
	const uint64 begin = realMillis();
	releaseButton();
	PauseToken pause;
	if (g_engine)
		pause = g_engine->pauseEngine();
	_window->openHints();
	while (_window->hintsVisible()) {
		if (_virtualClock)
			_clock += 5; // for the test script
		Test::feedInput();
		_window->pump(*_eventManager);
		_window->present(_screen, _windowPalette, MouseCursor());
		if (!_virtualClock)
			realSleep(5);
	}
	_window->hintsClosed();
	_startTime += realMillis() - begin;
	pause.clear();
}

void System::showOptions() {
	const uint64 begin = realMillis();
	releaseButton();
	PauseToken pause;
	if (g_engine)
		pause = g_engine->pauseEngine();
	_window->present(_screen, _windowPalette, MouseCursor(), true); // without the cursor of the game
	_window->showOptions();
	// For the game no time has passed. Sounds go on afterwards, they look at the clock, too.
	_startTime += realMillis() - begin;
	pause.clear();
}

void System::realSleep(uint32 ms) {
	preciseSleep(ms);
}

Common::List<Graphics::PixelFormat> System::getSupportedFormats() const {
	Common::List<Graphics::PixelFormat> formats;
	formats.push_back(Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0));
	formats.push_back(Graphics::PixelFormat::createFormatCLUT8());
	return formats;
}

void System::initSize(uint width, uint height, const Graphics::PixelFormat *format) {
	_screen.free();
	_screen.create(width, height, format ? *format : Graphics::PixelFormat::createFormatCLUT8());
	if (_window)
		_window->setGameSize(width, height);
	touch();
}

void System::copyRectToScreen(const void *buf, int pitch, int x, int y, int w, int h) {
	assert(x >= 0 && y >= 0 && x + w <= _screen.w && y + h <= _screen.h);
	_screen.copyRectToSurface(buf, pitch, x, y, w, h);
	touch();
}

bool System::saveScreenshot(const Common::Path &path) const {
	Common::DumpFile file;
	return file.open(path, true) && Image::writePNG(file, _screen, _palette);
}

void System::fillScreen(uint32 col) {
	fillScreen(Common::Rect(_screen.w, _screen.h), col);
}

void System::fillScreen(const Common::Rect &r, uint32 col) {
	_screen.fillRect(r, col);
	touch();
}

void System::setPalette(const byte *colors, uint start, uint num) {
	assert(start + num <= 256);
	memcpy(_palette + start * 3, colors, num * 3);
	for (uint i = start; i < start + num; i++)
		_windowPalette[i] = Window::pixelFormat().RGBToColor(_palette[i * 3], _palette[i * 3 + 1], _palette[i * 3 + 2]);
	if (!_cursorPaletteUsed)
		updateCursor();
	touch();
}

void System::grabPalette(byte *colors, uint start, uint num) const {
	assert(start + num <= 256);
	memcpy(colors, _palette + start * 3, num * 3);
}

// --- Mouse cursor ---

bool System::hasFeature(Feature f) {
	return f == kFeatureCursorPalette || f == kFeatureCursorMask || f == kFeatureCursorMaskInvert;
}

void System::setFeatureState(Feature f, bool enable) {
	if (f == kFeatureCursorPalette) {
		_cursorPaletteUsed = enable;
		updateCursor();
	}
}

bool System::getFeatureState(Feature f) {
	return f == kFeatureCursorPalette && _cursorPaletteUsed;
}

void System::setCursorPalette(const byte *colors, uint start, uint num) {
	assert(start + num <= 256);
	memcpy(_cursorPalette + start * 3, colors, num * 3);
	_cursorPaletteUsed = true;
	updateCursor();
}

bool System::showMouse(bool visible) {
	const bool last = _cursor.visible;
	_cursor.visible = visible;
	if (visible != last)
		touch();
	return last;
}

void System::setMouseCursor(const void *buf, uint w, uint h, int hotspotX, int hotspotY, uint32 keycolor, const Graphics::PixelFormat *format, const byte *mask, frac_t scaleX, frac_t scaleY) {
	_cursorPixels.free();
	delete[] _cursorMask;
	_cursorMask = nullptr;
	if (buf && w && h) {
		_cursorPixels.create(w, h, format ? *format : Graphics::PixelFormat::createFormatCLUT8());
		_cursorPixels.copyRectToSurface(buf, w * _cursorPixels.format.bytesPerPixel, 0, 0, w, h);
		if (mask) {
			_cursorMask = new byte[w * h];
			memcpy(_cursorMask, mask, w * h);
		}
	}
	_cursorKey = keycolor;
	_cursor.hotspotX = hotspotX;
	_cursor.hotspotY = hotspotY;
	updateCursor();
}

// Turns the cursor into window colors. The game rarely changes it, so that is
// cheaper than doing it for every picture.
void System::updateCursor() {
	_cursor.pixels.free();
	delete[] _cursor.mask;
	_cursor.mask = nullptr;
	touch();
	if (!_window || !_cursorPixels.getPixels())
		return;

	const int w = _cursorPixels.w, h = _cursorPixels.h;
	const byte *palette = _cursorPaletteUsed ? _cursorPalette : _palette;
	_cursor.pixels.create(w, h, Window::pixelFormat());
	_cursor.mask = new byte[w * h];
	for (int y = 0; y < h; y++) {
		for (int x = 0; x < w; x++) {
			const uint32 color = _cursorPixels.getPixel(x, y);
			byte r, g, b;
			if (_cursorPixels.format.bytesPerPixel == 1) {
				r = palette[color * 3];
				g = palette[color * 3 + 1];
				b = palette[color * 3 + 2];
			} else {
				_cursorPixels.format.colorToRGB(color, r, g, b);
			}
			_cursor.pixels.setPixel(x, y, Window::pixelFormat().RGBToColor(r, g, b));
			_cursor.mask[y * w + x] = _cursorMask ? _cursorMask[y * w + x] :
				(byte)(color == _cursorKey ? kCursorMaskTransparent : kCursorMaskOpaque);
		}
	}
}

void System::warpMouse(int x, int y) {
	static_cast<EventManager *>(_eventManager)->warpMouse(x, y);
	if (_window)
		_window->warpMouse(x, y);
}

uint32 System::getMillis(bool skipRecord) {
	if (!_virtualClock)
		return (uint32)(realMillis() - _startTime);

	// Loops that only watch the clock must come to an end, too
	if (++_clockQueries % 20 == 0)
		_clock++;
	return _clock;
}

void System::delayMillis(uint msecs) {
	if (_virtualClock) {
		_clock += msecs;
		catchUp();
		refresh();
		return;
	}

	// Wait in short steps so that mouse and window stay responsive
	const uint32 end = getMillis(true) + msecs;
	for (;;) {
		catchUp();
		refresh();
		const int32 left = (int32)(end - getMillis(true));
		if (left <= 0)
			break;
		realSleep(MIN<uint32>(left, 5));
	}
}

void System::getTimeAndDate(TimeDate &td, bool skipRecord) const {
	const time_t now = time(nullptr);
	const struct tm t = *localtime(&now);
	td.tm_sec = t.tm_sec;
	td.tm_min = t.tm_min;
	td.tm_hour = t.tm_hour;
	td.tm_mday = t.tm_mday;
	td.tm_mon = t.tm_mon;
	td.tm_year = t.tm_year;
	td.tm_wday = t.tm_wday;
}

Common::MutexInternal *System::createMutex() {
	if (_window)
		return createThreadMutex();
	// One thread only: mixer and timers run inside catchUp()
	return new NullMutexInternal();
}

Audio::Mixer *System::getMixer() {
	return _mixer;
}

void System::quit() {
	if (_log)
		fflush((FILE *)_log);
	exit(0);
}

void System::messageBox(LogMessageType::Type type, const char *message) {
	if (type != LogMessageType::kError)
		return;
	Common::String text = Common::String::format("Das Spiel musste wegen eines Fehlers beendet werden.\n\n%s", message);
	if (!g_options.logFile.empty())
		text += Common::String::format("\nDas Protokoll liegt hier:\n%s", g_options.logFile.c_str());
	showError(text);
}

void System::fatalError() {
	if (_log)
		fflush((FILE *)_log);
	exit(1);
}

void System::displayMessageOnOSD(const Common::U32String &msg) {
	logMessage(LogMessageType::kInfo, (msg.encode() + "\n").c_str());
}

void System::setLogFile(const Common::String &path) {
#ifdef WIN32
	uint16 *wide = path.decode().encodeUTF16Native();
	_log = _wfopen((const wchar_t *)wide, L"wb");
	delete[] wide;
#else
	_log = fopen(path.c_str(), "wb");
#endif
	if (!_log)
		warning("Cannot write the log file %s", path.c_str());
}

void System::logMessage(LogMessageType::Type type, const char *message) {
	if (_log) {
		fputs(message, (FILE *)_log);
		fflush((FILE *)_log); // keep the last lines if the program crashes
	}
	if (!_log || type == LogMessageType::kError) {
		fputs(message, type == LogMessageType::kError ? stderr : stdout);
		fflush(type == LogMessageType::kError ? stderr : stdout);
	}
}

void System::addSysArchivesToSearchSet(Common::SearchSet &s, int priority) {
	if (!g_options.enginePath.empty())
		s.addDirectory("engine-data", Common::FSNode(Common::Path(g_options.enginePath, Common::Path::kNativeSeparator)), priority);
}

}
