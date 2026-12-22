/* TKKG Launcher - standalone engine for the TKKG adventure games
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
#include <thread>
#include <time.h>

#include "host/system.h"
#include "host/options.h"
#include "test/playthrough.h"

#include "audio/mixer_intern.h"
#include "backends/audiocd/default/default-audiocd.h"
#include "backends/mutex/null/null-mutex.h"
#include "backends/saves/default/default-saves.h"
#include "backends/timer/default/default-timer.h"
#include "backends/fs/windows/windows-fs-factory.h"
#include "common/archive.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/printman.h"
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
	static_cast<HeadlessSystem *>(g_system)->catchUp();
	Test::feedInput();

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

HeadlessSystem::HeadlessSystem(bool virtualClock) : _virtualClock(virtualClock), _startTime(realMillis()) {
	_fsFactory = new WindowsFilesystemFactory();
	memset(_palette, 0, sizeof(_palette));
}

HeadlessSystem::~HeadlessSystem() {
	delete _mixer;
	_screen.free();
	if (_log)
		fclose((FILE *)_log);
}

void HeadlessSystem::initBackend() {
	_timerManager = new DefaultTimerManager();
	_eventManager = new EventManager();
	_savefileManager = new DefaultSaveFileManager();
	_printingManager = new Common::PrintingManager();
	_mixer = new Audio::MixerImpl(kMixRate, true, kMixFrames);
	_mixer->setReady(true);
	_audiocdManager = new DefaultAudioCDManager();
	initSize(640, 480, nullptr);
	_caughtUp = getMillis(true);
	OSystem::initBackend();
}

void HeadlessSystem::catchUp() {
	if (_catchingUp || !_mixer)
		return;
	_catchingUp = true;

	static_cast<DefaultTimerManager *>(_timerManager)->checkTimers();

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

void HeadlessSystem::idle(uint32 ms) {
	if (_virtualClock) {
		_clock += ms;
		catchUp();
	}
}

void HeadlessSystem::realSleep(uint32 ms) {
	std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

Common::List<Graphics::PixelFormat> HeadlessSystem::getSupportedFormats() const {
	Common::List<Graphics::PixelFormat> formats;
	formats.push_back(Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0));
	formats.push_back(Graphics::PixelFormat::createFormatCLUT8());
	return formats;
}

void HeadlessSystem::initSize(uint width, uint height, const Graphics::PixelFormat *format) {
	_screen.free();
	_screen.create(width, height, format ? *format : Graphics::PixelFormat::createFormatCLUT8());
}

void HeadlessSystem::copyRectToScreen(const void *buf, int pitch, int x, int y, int w, int h) {
	assert(x >= 0 && y >= 0 && x + w <= _screen.w && y + h <= _screen.h);
	_screen.copyRectToSurface(buf, pitch, x, y, w, h);
}

bool HeadlessSystem::saveScreenshot(const Common::Path &path) const {
	Common::DumpFile file;
	return file.open(path, true) && Image::writePNG(file, _screen, _palette);
}

void HeadlessSystem::fillScreen(uint32 col) {
	fillScreen(Common::Rect(_screen.w, _screen.h), col);
}

void HeadlessSystem::fillScreen(const Common::Rect &r, uint32 col) {
	_screen.fillRect(r, col);
}

void HeadlessSystem::setPalette(const byte *colors, uint start, uint num) {
	assert(start + num <= 256);
	memcpy(_palette + start * 3, colors, num * 3);
}

void HeadlessSystem::grabPalette(byte *colors, uint start, uint num) const {
	assert(start + num <= 256);
	memcpy(colors, _palette + start * 3, num * 3);
}

bool HeadlessSystem::showMouse(bool visible) {
	const bool last = _mouseVisible;
	_mouseVisible = visible;
	return last;
}

void HeadlessSystem::warpMouse(int x, int y) {
	static_cast<EventManager *>(_eventManager)->warpMouse(x, y);
}

uint32 HeadlessSystem::getMillis(bool skipRecord) {
	if (!_virtualClock)
		return (uint32)(realMillis() - _startTime);

	// Loops that only watch the clock must come to an end, too
	if (++_clockQueries % 20 == 0)
		_clock++;
	return _clock;
}

void HeadlessSystem::delayMillis(uint msecs) {
	if (_virtualClock)
		_clock += msecs;
	else
		realSleep(msecs);
	catchUp();
}

void HeadlessSystem::getTimeAndDate(TimeDate &td, bool skipRecord) const {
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

Common::MutexInternal *HeadlessSystem::createMutex() {
	// One thread only: mixer and timers run inside catchUp()
	return new NullMutexInternal();
}

Audio::Mixer *HeadlessSystem::getMixer() {
	return _mixer;
}

void HeadlessSystem::quit() {
	if (_log)
		fflush((FILE *)_log);
	exit(0);
}

void HeadlessSystem::fatalError() {
	if (_log)
		fflush((FILE *)_log);
	exit(1);
}

void HeadlessSystem::displayMessageOnOSD(const Common::U32String &msg) {
	logMessage(LogMessageType::kInfo, (msg.encode() + "\n").c_str());
}

void HeadlessSystem::setLogFile(const Common::String &path) {
	uint16 *wide = path.decode().encodeUTF16Native();
	_log = _wfopen((const wchar_t *)wide, L"wb");
	delete[] wide;
	if (!_log)
		warning("Cannot write the log file %s", path.c_str());
}

void HeadlessSystem::logMessage(LogMessageType::Type type, const char *message) {
	if (_log)
		fputs(message, (FILE *)_log);
	if (!_log || type == LogMessageType::kError) {
		fputs(message, type == LogMessageType::kError ? stderr : stdout);
		fflush(type == LogMessageType::kError ? stderr : stdout);
	}
}

void HeadlessSystem::addSysArchivesToSearchSet(Common::SearchSet &s, int priority) {
	if (!g_options.enginePath.empty())
		s.addDirectory("engine-data", Common::FSNode(Common::Path(g_options.enginePath, Common::Path::kNativeSeparator)), priority);
}

}
