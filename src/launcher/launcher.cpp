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
#define SDL_MAIN_HANDLED

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "launcher/launcher.h"

#include "game/games.h"
#include "host/options.h"
#include "host/window.h"

#include "common/file.h"
#include "common/formats/ini-file.h"
#include "common/fs.h"
#include "common/memstream.h"
#include "common/ptr.h"
#include "common/textconsole.h"
#include "graphics/font.h"
#include "graphics/fonts/ttf.h"
#include "graphics/managed_surface.h"
#include "image/png.h"

// The fonts are part of the program
#define EMBED(symbol, file) \
	asm(".section .rdata\n.balign 16\n.global " #symbol "\n" #symbol ":\n.incbin \"" file "\"\n" \
	    ".global " #symbol "_end\n" #symbol "_end:\n.byte 0\n.text\n"); \
	extern "C" const byte symbol[]; \
	extern "C" const byte symbol##_end[];

EMBED(font_regular, "resources/LiberationSans-Regular.ttf")
EMBED(font_bold, "resources/LiberationSans-Bold.ttf")

using Host::g_options;

namespace Launcher {

static const int kWidth = 680;
static const int kHeight = 400;

enum Control {
	kPlay,
	kChooseImage,
	kChooseFolder,
	kFullscreen,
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
static const Color kDisabled   = { 62, 62, 70 };
static const Color kText       = { 244, 244, 246 };
static const Color kDim        = { 178, 178, 188 };
static const Color kGood       = { 140, 214, 130 };
static const Color kBad        = { 255, 170, 110 };
static const Color kFocus      = { 255, 255, 255 };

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
	bool enabled(Control control) const { return control != kPlay || _status == Game::kPlayable; }
	void moveFocus(int step);
	Control controlAt(float x, float y) const;

	/** Sends the input of a test through SDL. */
	void sendTestInput();
	void savePicture();

	void draw();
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
	Common::Rect(24, 340, 160, 372)
};

Window::~Window() {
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
	_window = SDL_CreateWindow("TKKG Launcher", px(kWidth), px(kHeight), SDL_WINDOW_HIGH_PIXEL_DENSITY);
	if (_window)
		_renderer = SDL_CreateRenderer(_window, nullptr);
	if (!_renderer) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	_chosenEvent = SDL_RegisterEvents(2);
	_testEndEvent = _chosenEvent + 1;
	return true;
}

void Window::loadFonts() {
	int width = 0, height = 0;
	SDL_GetRenderOutputSize(_renderer, &width, &height);
	_scale = MAX(1.0f, width / (float)kWidth);
	_picture.create(width, height, Host::Window::pixelFormat());

	const struct {
		Common::ScopedPtr<Graphics::Font> &font;
		const byte *start, *end;
		int size;
	} fonts[] = {
		{ _title, font_bold, font_bold_end, 28 },
		{ _heading, font_bold, font_bold_end, 20 },
		{ _strong, font_bold, font_bold_end, 17 },
		{ _normal, font_regular, font_regular_end, 14 }
	};
	for (const auto &f : fonts) {
		f.font.reset(Graphics::loadTTFFont(new Common::MemoryReadStream(f.start, f.end - f.start), DisposeAfterUse::YES, px(f.size)));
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
	_settings.setKey("vollbild", "anzeige", g_options.fullscreen ? "ja" : "nein");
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
	if (!files)
		SDL_Log("File dialog: %s", SDL_GetError());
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
	case kFullscreen:
		g_options.fullscreen = !g_options.fullscreen;
		saveSettings();
		break;
	default:
		break;
	}
	return false;
}

void Window::moveFocus(int step) {
	_keyboard = true;
	int next = _focus;
	do {
		next = (next + step + kControls) % kControls;
	} while (!enabled((Control)next));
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
	box(rect, !enabled(control) ? kDisabled : main ? (hot ? kMainHot : kMain) : (hot ? kButtonHot : kButton));
	if (_keyboard && _focus == control)
		frame(rect, kFocus);
	text(main ? *_strong : *_normal, Common::U32String(label), rect, enabled(control) ? kText : kDim, Graphics::kTextAlignCenter);
}

void Window::draw() {
	_picture.fillRect(Common::Rect(_picture.w, _picture.h), color(kBackground));
	box(Common::Rect(0, 0, kWidth, 68), kHeader);
	text(*_title, Common::U32String("TKKG Launcher"), Common::Rect(24, 0, kWidth - 24, 68), kText);

	box(Common::Rect(24, 92, kWidth - 24, 306), kCard);
	text(*_heading, Common::U32String("TKKG 1: Katjas Geheimnis"), Common::Rect(48, 114, 440, 144), kText);
	text(*_normal, Common::U32String(Game::describe(_status)), Common::Rect(48, 148, 440, 170),
	     _status == Game::kPlayable ? kGood : _status == Game::kNothingChosen ? kDim : kBad);
	if (!_path.empty())
		text(*_normal, shorten(_path.decode(), kWidth - 96), Common::Rect(48, 184, kWidth - 48, 206), kDim);
	button(kPlay, "Spielen");
	button(kChooseImage, "CD-Abbild auswählen");
	button(kChooseFolder, "Ordner oder CD-Laufwerk");

	const Common::Rect &full = kRects[kFullscreen];
	const Common::Rect check(full.left, full.top + 6, full.left + 20, full.top + 26);
	box(check, _hot == kFullscreen ? kButtonHot : kButton);
	if (g_options.fullscreen)
		box(Common::Rect(check.left + 5, check.top + 5, check.right - 5, check.bottom - 5), kText);
	if (_keyboard && _focus == kFullscreen)
		frame(Common::Rect(full.left - 6, full.top, full.right, full.bottom), kFocus);
	text(*_normal, Common::U32String("Vollbild"), Common::Rect(check.right + 10, full.top, full.right, full.bottom), kText);
	text(*_normal, Common::U32String("Du kannst das Abbild auch auf dieses Fenster ziehen."),
	     Common::Rect(170, full.top, kWidth - 24, full.bottom), kDim, Graphics::kTextAlignRight);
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
	for (uint i = 0; i <= g_options.launcherInput.size(); i++) {
		if (i < g_options.launcherInput.size() && g_options.launcherInput[i] != '|') {
			step += g_options.launcherInput[i];
			continue;
		}
		SDL_Event event;
		SDL_zero(event);
		int x, y;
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

	show();
	if (!g_options.launcherInput.empty() || !g_options.launcherPicture.empty())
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
			continue;
		}
		if (event.type == _testEndEvent) {
			savePicture();
			return false;
		}
		switch (event.type) {
		case SDL_EVENT_QUIT:
			return false;
		case SDL_EVENT_DROP_FILE:
			choose(event.drop.data);
			break;
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			loadFonts();
			break;
		case SDL_EVENT_WINDOW_EXPOSED:
			break;
		case SDL_EVENT_WINDOW_MOUSE_LEAVE:
			_hot = kNoControl;
			break;
		case SDL_EVENT_MOUSE_MOTION: {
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
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (event.button.button != SDL_BUTTON_LEFT)
				continue;
			if (_pressed == controlAt(event.button.x, event.button.y))
				play = activate(_pressed);
			_pressed = kNoControl;
			break;
		case SDL_EVENT_KEY_DOWN:
			if (event.key.repeat)
				continue;
			switch (event.key.key) {
			case SDLK_TAB:
				moveFocus(event.key.mod & SDL_KMOD_SHIFT ? -1 : 1);
				break;
			case SDLK_RIGHT:
			case SDLK_DOWN:
				moveFocus(1);
				break;
			case SDLK_LEFT:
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
