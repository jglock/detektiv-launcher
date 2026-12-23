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
#define SDL_MAIN_HANDLED

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "launcher/launcher.h"
#include "launcher/update.h"

#include "game/games.h"
#include "host/fonts.h"
#include "host/gamepad.h"
#include "host/options.h"
#include "host/window.h"

#include "common/file.h"
#include "common/formats/ini-file.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/textconsole.h"
#include "graphics/font.h"
#include "graphics/managed_surface.h"
#include "image/png.h"

using Host::g_options;

namespace Launcher {

static const int kWidth = 680;
static const int kHeight = 510;
static const int kVolumeStep = 5;

enum Control {
	kPlay,
	kChooseImage,
	kChooseFolder,
	kQuestions,
	kFullscreen,
	kSmooth,
	kVolume,
	kUpdateCheck,
	kNotes,
	kUpdate,
	kControls,
	kNoControl = kControls
};

struct Color {
	byte r, g, b;
};

static const Color kBackground = { 34, 34, 40 };
static const Color kHeader     = { 140, 12, 16 };
static const Color kCard       = { 50, 50, 58 };
static const Color kButton     = { 74, 74, 86 };
static const Color kButtonHot  = { 94, 94, 108 };
static const Color kMain       = { 186, 24, 26 };
static const Color kMainHot    = { 214, 40, 38 };
static const Color kUpdateNew  = { 40, 112, 58 };
static const Color kUpdateHot  = { 52, 136, 72 };
static const Color kDisabled   = { 62, 62, 70 };
static const Color kText       = { 244, 244, 246 };
static const Color kDim        = { 178, 178, 188 };
static const Color kGood       = { 140, 214, 130 };
static const Color kBad        = { 255, 170, 110 };
static const Color kFocus      = { 255, 255, 255 };

/** A line of the release notes, already wrapped. */
struct NoteLine {
	Common::U32String text;
	bool heading;
	bool bullet;    ///< first line of a list item
	int indent;
};

static const Common::Rect kNotesText(48, 160, 632, 380);
static const int kNotesLine = 20;
static const int kNotesVisible = 11;

class Window {
public:
	~Window();
	bool run();

private:
	bool open();
	void loadFonts();
	void loadSettings();
	void saveSettings();
	void choose(const Common::String &path);
	void showDialog(bool folder);
	/** Does what a button says; returns true if the launcher is finished. */
	bool activate(Control control);
	bool enabled(Control control) const;
	Common::String updateLabel() const;
	/** Reacts to the update thread; returns true if the launcher has to end for the new version. */
	bool updateChanged();
	void moveFocus(int step);
	void setVolume(int percent);
	/** Sets the volume from a mouse position in window coordinates. */
	void dragVolume(float x);
	void checkbox(Control control, bool checked, const char *label);
	Control controlAt(float x, float y) const;

	/** Sends the input of a test through SDL, up to the next Wait. */
	void sendTestInput();
	void savePicture();

	void draw();
	void openNotes();
	void closeNotes();
	/** Turns the Markdown of the release notes into lines that fit the window. */
	void layOutNotes();
	void scrollNotes(int lines);
	void drawNotes();
	void show();
	int px(int value) const { return (int)(value * _scale + 0.5f); }
	uint32 color(const Color &c) const { return _picture.format.RGBToColor(c.r, c.g, c.b); }
	void box(const Common::Rect &rect, const Color &fill);
	void frame(const Common::Rect &rect, const Color &line);
	void text(const Graphics::Font &font, const Common::U32String &string, const Common::Rect &rect, const Color &ink,
	          Graphics::TextAlign align = Graphics::kTextAlignLeft);
	void button(Control control, const char *label);
	/** Shortens a path in the middle, since start and end say the most. */
	Common::U32String shorten(const Common::U32String &path, int width) const;

	static const Common::Rect kRects[kControls];

	SDL_Window *_window = nullptr;
	SDL_Renderer *_renderer = nullptr;
	SDL_Texture *_texture = nullptr;
	Uint32 _chosenEvent = 0;
	Uint32 _testEndEvent = 0;
	Uint32 _updateEvent = 0;
	uint _testPosition = 0;
	bool _testWaiting = false;
	bool _showNotes = false;
	Common::Array<NoteLine> _noteLines;
	int _noteTop = 0;
	Common::String _seenVersion;  ///< last version whose notes were shown
	bool _updateCheck = true;  ///< look for updates at the start
	Common::ScopedPtr<Update> _update;
	Common::ScopedPtr<Host::Gamepad> _gamepad;
	float _scale = 1;
	Graphics::ManagedSurface _picture;
	Common::ScopedPtr<Graphics::Font> _title, _heading, _normal, _strong;
	Common::Path _settingsFile;
	Common::INIFile _settings;
	Common::String _path;
	Game::Status _status = Game::kNothingChosen;
	Control _focus = kChooseImage;
	Control _hot = kNoControl;
	Control _pressed = kNoControl;
	bool _keyboard = false;    ///< show the focus only to players who use the keyboard
	bool _dialogOpen = false;
};

const Common::Rect Window::kRects[kControls] = {
	Common::Rect(456, 118, 632, 170),
	Common::Rect(48, 246, 268, 282),
	Common::Rect(280, 246, 500, 282),
	Common::Rect(48, 294, 500, 326),
	Common::Rect(24, 372, 130, 404),
	Common::Rect(152, 372, 330, 404),
	Common::Rect(452, 372, 608, 404),
	Common::Rect(24, 408, 330, 440),
	Common::Rect(424, 408, 656, 440),
	Common::Rect(424, 18, 656, 50)
};

Window::~Window() {
	_gamepad.reset();
	if (_texture)
		SDL_DestroyTexture(_texture);
	if (_renderer)
		SDL_DestroyRenderer(_renderer);
	if (_window)
		SDL_DestroyWindow(_window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool Window::open() {
	SDL_SetMainReady();
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	_scale = MAX(1.0f, SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay()));
	_window = SDL_CreateWindow("Detektiv Launcher", px(kWidth), px(kHeight), SDL_WINDOW_HIGH_PIXEL_DENSITY);
	if (_window)
		_renderer = SDL_CreateRenderer(_window, nullptr);
	if (!_renderer) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	_chosenEvent = SDL_RegisterEvents(3);
	_testEndEvent = _chosenEvent + 1;
	_updateEvent = _chosenEvent + 2;
	_update.reset(new Update(_updateEvent));
	_gamepad.reset(new Host::Gamepad());
	return true;
}

void Window::loadFonts() {
	int width = 0, height = 0;
	SDL_GetRenderOutputSize(_renderer, &width, &height);
	_scale = MAX(1.0f, width / (float)kWidth);
	_picture.create(width, height, Host::Window::pixelFormat());

	const struct {
		Common::ScopedPtr<Graphics::Font> &font;
		bool bold;
		int size;
	} fonts[] = {
		{ _title, true, 28 },
		{ _heading, true, 20 },
		{ _strong, true, 17 },
		{ _normal, false, 14 }
	};
	for (const auto &f : fonts) {
		f.font.reset(Host::loadFont(f.bold, px(f.size)));
		if (!f.font)
			error("Cannot load the fonts of the launcher");
	}
	if (_texture)
		SDL_DestroyTexture(_texture);
	_texture = SDL_CreateTexture(_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
}

// --- Settings ---------------------------------------------------------------

void Window::loadSettings() {
	const Common::Path data(g_options.dataPath, Common::Path::kNativeSeparator);
	const Common::FSNode folder(data);
	if (!folder.exists())
		folder.createDirectory();
	_settingsFile = data.appendComponent("einstellungen.ini");
	_settings.allowNonEnglishCharacters();
	const Common::FSNode file(_settingsFile);
	if (file.exists()) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(file.createReadStream());
		if (stream)
			_settings.loadFromStream(*stream);
	}

	Common::String value;
	if (_settings.getKey("vollbild", "anzeige", value) && value == "ja")
		g_options.fullscreen = true;
	if (_settings.getKey("weich", "anzeige", value) && value == "ja")
		g_options.smooth = true;
	if (_settings.getKey("mehrfragen", "tkkg1", value) && value == "ja")
		g_options.moreQuestions = true;
	if (_settings.getKey("suchen", "updates", value) && value == "nein")
		_updateCheck = false;
	if (_settings.getKey("lautstaerke", "ton", value))
		g_options.volume = CLIP(atoi(value.c_str()), 0, 100);
	// The first version that remembers this is 1.1.0, so settings without it come from before an update
	_seenVersion = Update::version();
	if (file.exists() && !_settings.getKey("gesehen", "updates", _seenVersion))
		_seenVersion.clear();
	Common::String path = g_options.gamePath;
	if (path.empty())
		_settings.getKey("cd", "tkkg1", path);
	_path = path;
	_status = Game::open(_path);
	_focus = _status == Game::kPlayable ? kPlay : kChooseImage;
}

void Window::saveSettings() {
	if (_status == Game::kPlayable)
		_settings.setKey("cd", "tkkg1", _path);
	_settings.setKey("mehrfragen", "tkkg1", g_options.moreQuestions ? "ja" : "nein");
	_settings.setKey("vollbild", "anzeige", g_options.fullscreen ? "ja" : "nein");
	_settings.setKey("weich", "anzeige", g_options.smooth ? "ja" : "nein");
	_settings.setKey("suchen", "updates", _updateCheck ? "ja" : "nein");
	_settings.setKey("gesehen", "updates", _seenVersion);
	_settings.setKey("lautstaerke", "ton", Common::String::format("%d", g_options.volume));
	if (!_settings.saveToFile(_settingsFile))
		warning("Cannot save the settings");
}

// --- Choosing the disc --------------------------------------------------------

void Window::choose(const Common::String &path) {
	_path = path;
	_status = Game::open(path);
	if (_status == Game::kPlayable) {
		_focus = kPlay;
		saveSettings();
	}
}

// SDL may call this from another thread, so the answer travels as an event
static void SDLCALL dialogClosed(void *userdata, const char *const *files, int filter) {
	SDL_Event event;
	SDL_zero(event);
	event.type = (Uint32)(uintptr)userdata;
	if (!files) {
		SDL_Log("File dialog: %s", SDL_GetError());
		event.user.code = 1;
	}
	event.user.data1 = files && files[0] ? SDL_strdup(files[0]) : nullptr;
	SDL_PushEvent(&event);
}

void Window::showDialog(bool folder) {
	if (_dialogOpen)
		return;
	_dialogOpen = true;
	static const SDL_DialogFileFilter filters[] = {
		{ "CD-Abbilder (ISO, CUE, BIN, IMG, MDF)", "iso;cue;bin;img;mdf" },
		{ "Alle Dateien", "*" }
	};
	void *userdata = (void *)(uintptr)_chosenEvent;
	if (folder)
		SDL_ShowOpenFolderDialog(dialogClosed, userdata, _window, nullptr, false);
	else
		SDL_ShowOpenFileDialog(dialogClosed, userdata, _window, filters, ARRAYSIZE(filters), nullptr, false);
}

bool Window::activate(Control control) {
	if (control == kNoControl || !enabled(control) || _dialogOpen)
		return false;
	switch (control) {
	case kPlay:
		// The disc may be gone since the launcher opened
		_status = Game::open(_path);
		return _status == Game::kPlayable;
	case kChooseImage:
	case kChooseFolder:
		showDialog(control == kChooseFolder);
		break;
	case kQuestions:
		g_options.moreQuestions = !g_options.moreQuestions;
		saveSettings();
		break;
	case kFullscreen:
		g_options.fullscreen = !g_options.fullscreen;
		saveSettings();
		break;
	case kSmooth:
		g_options.smooth = !g_options.smooth;
		saveSettings();
		break;
	case kUpdateCheck:
		_updateCheck = !_updateCheck;
		saveSettings();
		break;
	case kNotes:
		if (_showNotes)
			closeNotes();
		else
			openNotes();
		break;
	case kUpdate:
		if (_update->state() == Update::kAvailable)
			_update->load();
		else
			_update->check(true);
		break;
	default:
		break;
	}
	return false;
}

bool Window::enabled(Control control) const {
	if (_showNotes && control != kNotes && control != kUpdate)
		return false; // hidden behind the notes
	switch (control) {
	case kNotes:
		return _showNotes || !_update->notes().empty();
	case kPlay:
		return _status == Game::kPlayable && _update->state() != Update::kLoading;
	case kUpdateCheck:
		return Update::allowed();
	case kUpdate:
		return Update::allowed() && !_update->busy();
	default:
		return true;
	}
}

Common::String Window::updateLabel() const {
	switch (_update->state()) {
	case Update::kChecking:
		return "Suche nach Updates ...";
	case Update::kCurrent:
		return "Kein Update verfügbar";
	case Update::kCheckFailed:
		return "Update-Suche fehlgeschlagen";
	case Update::kAvailable:
#ifndef WIN32
		return "Update auf " + _update->newVersion() + " laden";
#else
		return "Update auf " + _update->newVersion() + " installieren";
#endif
	case Update::kLoading:
	case Update::kLoaded:
		return Common::String::format("Update wird geladen: %d %%", _update->progress());
	default:
		return "Nach Updates suchen";
	}
}

bool Window::updateChanged() {
	Common::String problem = _update->poll();
	if (_update->state() == Update::kLoaded) {
		problem = _update->install();
		if (problem.empty())
			return true;
	}
	// Once after an update, as soon as GitHub has answered
	if (_seenVersion != Update::version() && _update->notesVersion() == Update::version()) {
		_seenVersion = Update::version();
		saveSettings();
		openNotes();
	}
	if (!problem.empty()) {
		show();
		Host::showError(problem);
	}
	return false;
}

// --- Release notes --------------------------------------------------------------

void Window::openNotes() {
	if (_update->notes().empty())
		return;
	_showNotes = true;
	_focus = kNotes;
	_noteTop = 0;
	layOutNotes();
}

void Window::closeNotes() {
	_showNotes = false;
}

/** Leaves out marks for bold text and code and keeps only the words of a link. */
static Common::U32String plainText(const Common::U32String &source) {
	Common::U32String result;
	for (uint i = 0; i < source.size(); i++) {
		const uint32 c = source[i];
		if (c == '`' || (c == '*' && i + 1 < source.size() && source[i + 1] == '*')) {
			i += c == '*';
			continue;
		}
		if (c == '[') {
			uint end = i + 1;
			while (end < source.size() && source[end] != ']')
				end++;
			uint close = end + 1;
			if (close < source.size() && source[close] == '(') {
				while (close < source.size() && source[close] != ')')
					close++;
				if (close < source.size()) {
					result += plainText(source.substr(i + 1, end - i - 1));
					i = close;
					continue;
				}
			}
		}
		// The font has no emoji
		if (c >= 32 && c < 0x10000 && c != 0xFE0F && c != 0x200D)
			result += c;
	}
	return result;
}

void Window::layOutNotes() {
	_noteLines.clear();
	const Common::U32String notes = _update->notes().decode();
	Common::U32String source;
	for (uint i = 0; i <= notes.size() && _noteLines.size() < 2000; i++) {
		if (i < notes.size() && notes[i] != '\n') {
			if (notes[i] != '\r')
				source += notes[i];
			continue;
		}
		uint start = 0;
		while (start < source.size() && source[start] == ' ')
			start++;
		NoteLine line = { Common::U32String(), false, false, 0 };
		uint marks = start;
		while (marks < source.size() && source[marks] == '#')
			marks++;
		if (marks > start && marks < source.size() && source[marks] == ' ') {
			line.heading = true;
			start = marks + 1;
		} else if (start + 1 < source.size() && (source[start] == '-' || source[start] == '*' || source[start] == '+') && source[start + 1] == ' ') {
			line.bullet = true;
			line.indent = 16 + (start >= 2 ? 16 : 0);
			start += 2;
		}
		const Common::U32String text = plainText(source.substr(start));
		source.clear();
		Common::Array<Common::U32String> wrapped;
		if (!text.empty())
			(line.heading ? *_strong : *_normal).wordWrapText(text, px(kNotesText.width() - line.indent - 16), wrapped);
		// One empty line is enough, and none at the start
		if (wrapped.empty() && (_noteLines.empty() || _noteLines.back().text.empty()))
			continue;
		if (wrapped.empty())
			_noteLines.push_back(line);
		for (const Common::U32String &part : wrapped) {
			line.text = part;
			_noteLines.push_back(line);
			line.bullet = false;
		}
	}
	while (!_noteLines.empty() && _noteLines.back().text.empty())
		_noteLines.pop_back();
	scrollNotes(0);
}

void Window::scrollNotes(int lines) {
	_noteTop = CLIP<int>(_noteTop + lines, 0, MAX<int>(0, (int)_noteLines.size() - kNotesVisible));
}

void Window::drawNotes() {
	box(Common::Rect(24, 92, kWidth - 24, 392), kCard);
	text(*_heading, Common::U32String("Neu in Version " + _update->notesVersion()), Common::Rect(48, 110, kWidth - 48, 140), kText);
	for (int i = 0; i < kNotesVisible && _noteTop + i < (int)_noteLines.size(); i++) {
		const NoteLine &line = _noteLines[_noteTop + i];
		const Common::Rect rect(kNotesText.left + line.indent, kNotesText.top + i * kNotesLine,
		                        kNotesText.right - 16, kNotesText.top + (i + 1) * kNotesLine);
		if (line.bullet)
			box(Common::Rect(rect.left - 12, rect.top + 8, rect.left - 7, rect.top + 13), kDim);
		text(line.heading ? *_strong : *_normal, line.text, rect, kText);
	}
	const int count = _noteLines.size();
	if (count > kNotesVisible) {
		const int height = kNotesText.height();
		const int top = kNotesText.top + height * _noteTop / count;
		box(Common::Rect(kNotesText.right - 6, kNotesText.top, kNotesText.right, kNotesText.bottom), kButton);
		box(Common::Rect(kNotesText.right - 6, top, kNotesText.right, top + height * kNotesVisible / count), kDim);
	}
}

void Window::setVolume(int percent) {
	g_options.volume = CLIP(percent, 0, 100);
	saveSettings();
}

void Window::dragVolume(float x) {
	const Common::Rect &bar = kRects[kVolume];
	const float position = (x * SDL_GetWindowPixelDensity(_window) / _scale - bar.left) / bar.width();
	g_options.volume = CLIP((int)(position * 100 / kVolumeStep + 0.5f) * kVolumeStep, 0, 100);
}

void Window::moveFocus(int step) {
	_keyboard = true;
	int next = _focus;
	do {
		next = (next + step + kControls) % kControls;
		// The update button is only disabled for a moment
	} while (!enabled((Control)next) && (next != kUpdate || !Update::allowed()));
	_focus = (Control)next;
}

Control Window::controlAt(float x, float y) const {
	const float density = SDL_GetWindowPixelDensity(_window);
	const Common::Point point((int)(x * density / _scale), (int)(y * density / _scale));
	for (int i = 0; i < kControls; i++) {
		if (kRects[i].contains(point))
			return (Control)i;
	}
	return kNoControl;
}

// --- Drawing ------------------------------------------------------------------

void Window::box(const Common::Rect &rect, const Color &fill) {
	_picture.fillRect(Common::Rect(px(rect.left), px(rect.top), px(rect.right), px(rect.bottom)), color(fill));
}

void Window::frame(const Common::Rect &rect, const Color &line) {
	box(Common::Rect(rect.left, rect.top, rect.right, rect.top + 2), line);
	box(Common::Rect(rect.left, rect.bottom - 2, rect.right, rect.bottom), line);
	box(Common::Rect(rect.left, rect.top, rect.left + 2, rect.bottom), line);
	box(Common::Rect(rect.right - 2, rect.top, rect.right, rect.bottom), line);
}

void Window::text(const Graphics::Font &font, const Common::U32String &string, const Common::Rect &rect, const Color &ink,
                  Graphics::TextAlign align) {
	const int y = px(rect.top) + (px(rect.height()) - font.getFontHeight()) / 2;
	font.drawString(&_picture, string, px(rect.left), y, px(rect.width()), color(ink), align);
}

Common::U32String Window::shorten(const Common::U32String &path, int width) const {
	if (_normal->getStringWidth(path) <= px(width))
		return path;
	const Common::U32String dots("...");
	for (uint keep = path.size() - 1; keep > 8; keep--) {
		const uint start = keep / 3;
		const Common::U32String result = path.substr(0, start) + dots + path.substr(path.size() - (keep - start));
		if (_normal->getStringWidth(result) <= px(width))
			return result;
	}
	return dots;
}

void Window::button(Control control, const char *label) {
	const Common::Rect &rect = kRects[control];
	const bool hot = _hot == control || _pressed == control;
	const bool main = control == kPlay;
	const bool update = control == kUpdate && _update->state() == Update::kAvailable;
	box(rect, !enabled(control) ? kDisabled : update ? (hot ? kUpdateHot : kUpdateNew) : main ? (hot ? kMainHot : kMain) : (hot ? kButtonHot : kButton));
	if (_keyboard && _focus == control)
		frame(rect, kFocus);
	text(main ? *_strong : *_normal, Common::U32String(label), rect, enabled(control) ? kText : kDim, Graphics::kTextAlignCenter);
}

void Window::checkbox(Control control, bool checked, const char *label) {
	const Common::Rect &rect = kRects[control];
	const Common::Rect check(rect.left, rect.top + 6, rect.left + 20, rect.top + 26);
	box(check, _hot == control ? kButtonHot : kButton);
	if (checked)
		box(Common::Rect(check.left + 5, check.top + 5, check.right - 5, check.bottom - 5), kText);
	if (_keyboard && _focus == control)
		frame(Common::Rect(rect.left - 6, rect.top, rect.right, rect.bottom), kFocus);
	text(*_normal, Common::U32String(label), Common::Rect(check.right + 10, rect.top, rect.right, rect.bottom), kText);
}

void Window::draw() {
	_picture.fillRect(Common::Rect(_picture.w, _picture.h), color(kBackground));
	box(Common::Rect(0, 0, kWidth, 68), kHeader);
	text(*_title, Common::U32String("Detektiv Launcher"), Common::Rect(24, 0, 400, 68), kText);
	if (Update::allowed())
		button(kUpdate, updateLabel().c_str());
	else
		text(*_normal, Common::U32String("Updates über RecompLauncher"), kRects[kUpdate], kText, Graphics::kTextAlignRight);

	if (enabled(kNotes))
		button(kNotes, _showNotes ? "Zurück" : ("Neu in Version " + _update->notesVersion()).c_str());
	text(*_normal, Common::U32String("Version " + Update::version()),
	     Common::Rect(500, 474, kWidth - 24, 494), kDim, Graphics::kTextAlignRight);
	if (_showNotes) {
		drawNotes();
		return;
	}

	box(Common::Rect(24, 92, kWidth - 24, 342), kCard);
	text(*_heading, Common::U32String("TKKG 1: Katjas Geheimnis"), Common::Rect(48, 114, 440, 144), kText);
	text(*_normal, Common::U32String(Game::describe(_status)), Common::Rect(48, 148, 440, 170),
	     _status == Game::kPlayable ? kGood : _status == Game::kNothingChosen ? kDim : kBad);
	if (!_path.empty())
		text(*_normal, shorten(_path.decode(), kWidth - 96), Common::Rect(48, 184, kWidth - 48, 206), kDim);
	button(kPlay, "Spielen");
	button(kChooseImage, "CD-Abbild auswählen");
	button(kChooseFolder, "Ordner oder CD-Laufwerk");

	checkbox(kQuestions, g_options.moreQuestions, "Mehrere Fragen bei einem Besuch stellen");

	checkbox(kFullscreen, g_options.fullscreen, "Vollbild");
	checkbox(kSmooth, g_options.smooth, "Weiches Bild");

	if (Update::allowed())
		checkbox(kUpdateCheck, _updateCheck, "Beim Start nach Updates suchen");

	const Common::Rect &volume = kRects[kVolume];
	const int middle = (volume.top + volume.bottom) / 2;
	const int knob = volume.left + volume.width() * g_options.volume / 100;
	text(*_normal, Common::U32String("Lautstärke"), Common::Rect(volume.left - 112, volume.top, volume.left - 14, volume.bottom), kText, Graphics::kTextAlignRight);
	box(Common::Rect(volume.left, middle - 3, volume.right, middle + 3), kButton);
	box(Common::Rect(volume.left, middle - 3, knob, middle + 3), kMain);
	box(Common::Rect(knob - 5, middle - 10, knob + 5, middle + 10), _hot == kVolume || _pressed == kVolume ? kFocus : kDim);
	if (_keyboard && _focus == kVolume)
		frame(Common::Rect(volume.left - 10, volume.top, volume.right + 10, volume.bottom), kFocus);
	text(*_normal, Common::U32String(Common::String::format("%d %%", g_options.volume)),
	     Common::Rect(volume.right + 8, volume.top, kWidth - 16, volume.bottom), kDim, Graphics::kTextAlignRight);

	text(*_normal, Common::U32String(_gamepad->connected() ? "Controller: Stick bewegt den Zeiger, A klickt, Y öffnet die Tastatur, Start das Vollbild."
	                                                       : "Du kannst das CD-Abbild auch auf dieses Fenster ziehen."),
	     Common::Rect(24, 454, kWidth - 24, 474), kDim);
#ifdef MACOSX
	const char *const fullscreen = "Im Spiel wechselt Cmd+F zwischen Fenster und Vollbild.";
#else
	const char *const fullscreen = "Im Spiel wechselt F11 zwischen Fenster und Vollbild.";
#endif
	text(*_normal, Common::U32String(fullscreen),
	     Common::Rect(24, 474, kWidth - 24, 494), kDim);
}

void Window::show() {
	draw();
	SDL_UpdateTexture(_texture, nullptr, _picture.getPixels(), _picture.pitch);
	SDL_RenderClear(_renderer);
	SDL_RenderTexture(_renderer, _texture, nullptr, nullptr);
	SDL_RenderPresent(_renderer);
}

// --- Tests ------------------------------------------------------------------------

void Window::sendTestInput() {
	const SDL_WindowID window = SDL_GetWindowID(_window);
	const float density = SDL_GetWindowPixelDensity(_window);
	Common::String step;
	_testWaiting = false;
	for (uint i = _testPosition; i <= g_options.launcherInput.size(); i++) {
		if (i < g_options.launcherInput.size() && g_options.launcherInput[i] != '|') {
			step += g_options.launcherInput[i];
			continue;
		}
		SDL_Event event;
		SDL_zero(event);
		int x, y;
		if (step == "Wait") {
			_testPosition = i + 1;
			event.type = _updateEvent;
			event.user.code = 1;
			SDL_PushEvent(&event);
			return;
		}
		if (step.hasPrefix("=")) {
			event.type = _chosenEvent;
			event.user.data1 = SDL_strdup(step.c_str() + 1);
			SDL_PushEvent(&event);
		} else if (sscanf(step.c_str(), "%d,%d", &x, &y) == 2) {
			event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
			event.button.windowID = window;
			event.button.button = SDL_BUTTON_LEFT;
			event.button.x = px(x) / density;
			event.button.y = px(y) / density;
			SDL_PushEvent(&event);
			event.type = SDL_EVENT_MOUSE_BUTTON_UP;
			SDL_PushEvent(&event);
		} else if (step.hasPrefix("Pad ")) {
			event.gbutton.button = SDL_GetGamepadButtonFromString(step.c_str() + 4);
			event.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
			event.gbutton.down = true;
			SDL_PushEvent(&event);
			event.type = SDL_EVENT_GAMEPAD_BUTTON_UP;
			event.gbutton.down = false;
			SDL_PushEvent(&event);
		} else if (!step.empty()) {
			event.type = SDL_EVENT_KEY_DOWN;
			event.key.windowID = window;
			event.key.key = SDL_GetKeyFromName(step.c_str());
			SDL_PushEvent(&event);
		}
		step.clear();
	}
	SDL_Event end;
	SDL_zero(end);
	end.type = _testEndEvent;
	SDL_PushEvent(&end);
}

void Window::savePicture() {
	if (g_options.launcherPicture.empty())
		return;
	draw();
	Common::DumpFile file;
	if (file.open(Common::Path(g_options.launcherPicture, Common::Path::kNativeSeparator)))
		Image::writePNG(file, _picture.rawSurface());
}

// --- Main loop ------------------------------------------------------------------

bool Window::run() {
	if (!open()) {
		Host::showError("Das Fenster lässt sich nicht öffnen.");
		return false;
	}
	loadFonts();
	loadSettings();

	const bool test = !g_options.launcherInput.empty() || !g_options.launcherPicture.empty();
	_update->check(_updateCheck && (!test || !g_options.updateUrl.empty()));
	show();
	if (test)
		sendTestInput();
	SDL_Event event;
	while (SDL_WaitEvent(&event)) {
		bool play = false;
		if (event.type == _chosenEvent) {
			_dialogOpen = false;
			if (event.user.data1) {
				choose((const char *)event.user.data1);
				SDL_free(event.user.data1);
			}
			show();
			if (event.user.code == 1) // for example on Linux without a desktop portal and zenity
				Host::showError("Das Auswahlfenster lässt sich nicht öffnen. Du kannst das CD-Abbild stattdessen auf das Fenster des Launchers ziehen.");
			continue;
		}
		if (event.type == _updateEvent) {
			if (updateChanged())
				return false;
			show();
			if (event.user.code == 1)
				_testWaiting = true;
			if (_testWaiting && !_update->busy())
				sendTestInput();
			continue;
		}
		if (event.type == _testEndEvent) {
			savePicture();
			return false;
		}
		if (_gamepad->connection(event)) {
			_keyboard = _keyboard || _gamepad->connected(); // show where the controller is
			show();
			continue;
		}
		if (_gamepad->toKey(event) && event.key.key == SDLK_ESCAPE && !_showNotes)
			continue; // too easy to press by accident
		switch (event.type) {
		case SDL_EVENT_QUIT:
			return false;
		case SDL_EVENT_DROP_FILE:
			closeNotes();
			choose(event.drop.data);
			break;
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			loadFonts();
			if (_showNotes)
				layOutNotes();
			break;
		case SDL_EVENT_WINDOW_EXPOSED:
			break;
		case SDL_EVENT_WINDOW_MOUSE_LEAVE:
			_hot = kNoControl;
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			if (!_showNotes)
				continue;
			scrollNotes(event.wheel.y > 0 ? -3 : event.wheel.y < 0 ? 3 : 0);
			break;
		case SDL_EVENT_MOUSE_MOTION: {
			if (_pressed == kVolume) {
				dragVolume(event.motion.x);
				break;
			}
			const Control hot = controlAt(event.motion.x, event.motion.y);
			if (hot == _hot)
				continue;
			_hot = hot;
			break;
		}
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			if (event.button.button != SDL_BUTTON_LEFT)
				continue;
			_keyboard = false;
			_pressed = controlAt(event.button.x, event.button.y);
			if (!enabled(_pressed))
				_pressed = kNoControl;
			if (_pressed == kVolume)
				dragVolume(event.button.x);
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (event.button.button != SDL_BUTTON_LEFT)
				continue;
			if (_pressed == kVolume)
				saveSettings();
			else if (_pressed == controlAt(event.button.x, event.button.y))
				play = activate(_pressed);
			_pressed = kNoControl;
			break;
		case SDL_EVENT_KEY_DOWN:
			if (_showNotes) {
				int lines = 0;
				switch (event.key.key) {
				case SDLK_UP: lines = -1; break;
				case SDLK_DOWN: lines = 1; break;
				case SDLK_PAGEUP: lines = 1 - kNotesVisible; break;
				case SDLK_PAGEDOWN: lines = kNotesVisible - 1; break;
				case SDLK_HOME: lines = -10000; break;
				case SDLK_END: lines = 10000; break;
				case SDLK_ESCAPE:
					closeNotes();
					show();
					continue;
				default: break;
				}
				if (lines) {
					scrollNotes(lines);
					show();
					continue;
				}
			}
			if (event.key.repeat && _focus != kVolume)
				continue;
			switch (event.key.key) {
			case SDLK_TAB:
				moveFocus(event.key.mod & SDL_KMOD_SHIFT ? -1 : 1);
				break;
			case SDLK_RIGHT:
			case SDLK_LEFT: {
				const int step = event.key.key == SDLK_RIGHT ? 1 : -1;
				if (_keyboard && _focus == kVolume)
					setVolume(g_options.volume + step * kVolumeStep);
				else
					moveFocus(step);
				break;
			}
			case SDLK_DOWN:
				moveFocus(1);
				break;
			case SDLK_UP:
				moveFocus(-1);
				break;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
			case SDLK_SPACE:
				play = activate(_focus);
				break;
			case SDLK_ESCAPE:
				return false;
			default:
				continue;
			}
			break;
		default:
			continue;
		}
		if (play) {
			saveSettings();
			g_options.gamePath = _path;
			return true;
		}
		show();
	}
	return false;
}

bool run() {
	Window window;
	return window.run();
}

}
