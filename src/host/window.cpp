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

#include "host/options.h"
#include "host/window.h"
#include "host/windowsize.h"
#include "game/hints.h"
#include "game/notes.h"
#include "launcher/launcher.h"

#include "audio/audiostream.h"
#include "audio/decoders/raw.h"
#include "audio/mixer_intern.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/textconsole.h"
#include "common/system.h"
#include "engines/engine.h"
#include "image/png.h"

namespace Host {

// Marks input that a test script sent, so that a real mouse cannot disturb it
static const SDL_MouseID kTestDevice = 0x544B4B47;
// Shortest time between two pictures in nanoseconds (about 125 per second)
static const uint64 kPresentInterval = 8000000;

// --- Window ---------------------------------------------------------------

Window::~Window() {
	_gamepad.reset();
	_borders.close();
	_frame.free();
	if (_texture)
		SDL_DestroyTexture(_texture);
	if (_renderer)
		SDL_DestroyRenderer(_renderer);
	if (_window)
		SDL_DestroyWindow(_window);
	SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

Graphics::PixelFormat Window::pixelFormat() {
	return Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24); // SDL_PIXELFORMAT_ARGB8888
}

bool Window::open(bool fullscreen) {
	SDL_SetMainReady();
	// A click into the window should reach the game right away
	SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}

	const SDL_Rect place = WindowSizes(rememberedScreen()).place(g_options.windowSize, g_options.borders != 0);
	_shownBorders = g_options.borders;
	_shownSize = g_options.windowSize;

	// Placed before it is shown, because full screen takes the screen where the window is
	SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN;
	_window = SDL_CreateWindow("Detektiv Launcher", place.w, place.h, flags);
	if (_window) {
		SDL_SetWindowPosition(_window, place.x, place.y);
		if (fullscreen || inGamingMode())
			SDL_SetWindowFullscreen(_window, true);
	}
	if (_window)
		_renderer = SDL_CreateRenderer(_window, nullptr);
	if (!_renderer) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	SDL_SetWindowMinimumSize(_window, 320, 240);
	SDL_ShowWindow(_window);
	debug("Window: %d x %d, %s", place.w, place.h, SDL_GetRendererName(_renderer));
	// A test script must not be disturbed by a real controller
	if (g_options.testScript.empty() || g_options.testPad)
		_gamepad.reset(new Gamepad(g_options.testPad));
	return true;
}

void Window::setGameSize(int width, int height) {
	if (width == _width && height == _height)
		return;
	_width = width;
	_height = height;
	_frame.free();
	_frame.create(width, height, pixelFormat());
	if (_texture)
		SDL_DestroyTexture(_texture);
	_texture = SDL_CreateTexture(_renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
	if (!_texture)
		error("SDL: %s", SDL_GetError());
	// Sharp pixels at every window size, unless the player likes them soft
	SDL_SetTextureScaleMode(_texture, g_options.smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_PIXELART);
	SDL_SetRenderLogicalPresentation(_renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	_dirty = true;
}

void Window::present(const Graphics::Surface &screen, const uint32 *palette, const MouseCursor &cursor, bool now) {
	if (!_texture || (!_dirty && !now))
		return;
	const uint64 time = SDL_GetTicksNS();
	if (!now && time - _lastPresent < kPresentInterval)
		return; // stays marked, one of the next calls shows it
	_lastPresent = time;
	_dirty = false;

	if (screen.format.bytesPerPixel == 1) {
		for (int y = 0; y < screen.h; y++) {
			const byte *src = (const byte *)screen.getBasePtr(0, y);
			uint32 *dst = (uint32 *)_frame.getBasePtr(0, y);
			for (int x = 0; x < screen.w; x++)
				dst[x] = palette[src[x]];
		}
	} else {
		for (int y = 0; y < screen.h; y++) {
			for (int x = 0; x < screen.w; x++) {
				byte r, g, b;
				screen.format.colorToRGB(screen.getPixel(x, y), r, g, b);
				_frame.setPixel(x, y, pixelFormat().RGBToColor(r, g, b));
			}
		}
	}

	if (_keyboard.visible())
		_keyboard.draw(_frame);
	if (g_options.notebook)
		_notebook.draw(_frame, g_system->getMillis(true));
	_hintBox.draw(_frame);
	if (cursor.visible && cursor.mask && _mouseInside) {
		for (int y = 0; y < cursor.pixels.h; y++) {
			const int screenY = _mouse.y - cursor.hotspotY + y;
			if (screenY < 0 || screenY >= _height)
				continue;
			for (int x = 0; x < cursor.pixels.w; x++) {
				const int screenX = _mouse.x - cursor.hotspotX + x;
				if (screenX < 0 || screenX >= _width)
					continue;
				uint32 *dst = (uint32 *)_frame.getBasePtr(screenX, screenY);
				const byte mask = cursor.mask[y * cursor.pixels.w + x];
				if (mask == kCursorMaskOpaque)
					*dst = cursor.pixels.getPixel(x, y);
				else if (mask == kCursorMaskInvert)
					*dst ^= 0x00FFFFFF;
			}
		}
	}

	SDL_UpdateTexture(_texture, nullptr, _frame.getPixels(), _frame.pitch);
	drawPicture();
	SDL_RenderPresent(_renderer);
}

void Window::drawPicture() {
	SDL_SetRenderLogicalPresentation(_renderer, _width, _height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	SDL_FRect place = { 0, 0, 0, 0 };
	SDL_GetRenderLogicalPresentationRect(_renderer, &place);
	SDL_SetRenderLogicalPresentation(_renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
	SDL_SetRenderDrawColor(_renderer, 0, 0, 0, 255);
	SDL_RenderClear(_renderer);
	if (g_options.borders) {
		Borders::State state;
		int width = 0, height = 0;
		SDL_GetRenderOutputSize(_renderer, &width, &height);
		state.width = (int)SDL_ceilf(place.x);
		state.height = place.x > 0 ? (int)SDL_ceilf(place.h) : 0;
		state.blurred = g_options.borders == kBordersPicture;
		state.english = Game::g_notes.english();
		state.gamepad = _gamepad && _gamepad->connected();
		state.notebook = g_options.notebook;
		state.hints = Game::hasHints();
		state.fullscreen = !inGamingMode();
		state.news = Game::g_notes.news() - _readNews;
		_borders.draw(_renderer, state, _hot, _frame, width, (int)place.y);
	} else {
		_borders.clear();
	}
	SDL_SetRenderLogicalPresentation(_renderer, _width, _height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	SDL_RenderTexture(_renderer, _texture, nullptr, nullptr);
}

void Window::fitToBorders() {
	if ((_shownBorders != 0) == (g_options.borders != 0))
		return;
	_shownBorders = g_options.borders;
	if (SDL_GetWindowFlags(_window) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED))
		return;
	int x = 0, y = 0, width = 0, height = 0;
	SDL_Rect desktop;
	SDL_GetWindowSize(_window, &width, &height);
	if (!SDL_GetDisplayUsableBounds(SDL_GetDisplayForWindow(_window), &desktop))
		return;
	const int narrow = height * 4 / 3, wide = MAX(narrow, MIN(desktop.w - 20, height * 16 / 9));
	// Only if the player has not chosen another shape
	if (SDL_abs(width - (g_options.borders ? narrow : wide)) > 8)
		return;
	const int fitting = g_options.borders ? wide : narrow;
	if (SDL_GetWindowPosition(_window, &x, &y))
		SDL_SetWindowPosition(_window, CLIP(x + (width - fitting) / 2, desktop.x, MAX(desktop.x, desktop.x + desktop.w - fitting)), y);
	SDL_SetWindowSize(_window, fitting, height);
}

void Window::fitToSize() {
	if (_shownSize == g_options.windowSize)
		return;
	_shownSize = g_options.windowSize;
	const WindowSizes sizes(SDL_GetDisplayForWindow(_window));
	SDL_Rect place = sizes.place(g_options.windowSize, g_options.borders != 0);
	if (SDL_GetWindowFlags(_window) & SDL_WINDOW_MAXIMIZED) {
		SDL_RestoreWindow(_window);
		SDL_SyncWindow(_window);
	} else if (!(SDL_GetWindowFlags(_window) & SDL_WINDOW_FULLSCREEN)) {
		// Its middle stays where the player put it
		int x = 0, y = 0, width = 0, height = 0;
		SDL_GetWindowPosition(_window, &x, &y);
		SDL_GetWindowSize(_window, &width, &height);
		place.x = x + (width - place.w) / 2;
		place.y = y + (height - place.h) / 2;
		sizes.keepInside(place);
	}
	SDL_SetWindowSize(_window, place.w, place.h);
	SDL_SetWindowPosition(_window, place.x, place.y);
	SDL_SyncWindow(_window);
}

bool Window::saveScreenshot(const Common::Path &path) {
	// The picture is drawn again because its content is undefined once it was shown
	drawPicture();
	SDL_SetRenderLogicalPresentation(_renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
	const bool result = savePixels(path);
	SDL_SetRenderLogicalPresentation(_renderer, _width, _height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	return result;
}

bool Window::savePixels(const Common::Path &path) {
	SDL_Surface *raw = SDL_RenderReadPixels(_renderer, nullptr);
	SDL_Surface *shot = raw ? SDL_ConvertSurface(raw, SDL_PIXELFORMAT_XRGB8888) : nullptr;
	SDL_DestroySurface(raw);
	if (!shot)
		return false;

	Graphics::Surface surface;
	surface.init(shot->w, shot->h, shot->pitch, shot->pixels, Graphics::PixelFormat(4, 8, 8, 8, 0, 16, 8, 0, 0));
	Common::DumpFile file;
	const bool result = file.open(path, true) && Image::writePNG(file, surface);
	SDL_DestroySurface(shot);
	return result;
}

void Window::toggleFullscreen() {
	SDL_SetWindowFullscreen(_window, !(SDL_GetWindowFlags(_window) & SDL_WINDOW_FULLSCREEN));
	SDL_SyncWindow(_window);
	_dirty = true;
}

// --- Options in the game ----------------------------------------------------

void Window::showOptions() {
	_optionsWanted = false;
	if (!_texture)
		return;
	setHot(Borders::kNoButton, false);
	g_options.fullscreen = SDL_GetWindowFlags(_window) & SDL_WINDOW_FULLSCREEN;
	SDL_ShowCursor();
	Launcher::showOptions(*this);
	// Only now, because the options would move away from under the mouse
	fitToSize();
	if (g_engine)
		g_system->getMixer()->stopHandle(_tone);
	SDL_SetRenderLogicalPresentation(_renderer, _width, _height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	if (_mouseInside)
		SDL_HideCursor();
	_dirty = true;
}

void Window::applyOptions() {
	const bool fullscreen = SDL_GetWindowFlags(_window) & SDL_WINDOW_FULLSCREEN;
	if (g_options.fullscreen != fullscreen && !inGamingMode())
		toggleFullscreen();
	fitToBorders();
	if (_texture)
		SDL_SetTextureScaleMode(_texture, g_options.smooth ? SDL_SCALEMODE_LINEAR : SDL_SCALEMODE_PIXELART);
	if (!g_options.notebook)
		_notebook.close();
	const int volume = g_options.volume * Audio::Mixer::kMaxMixerVolume / 100;
	for (const char *type : { "music_volume", "sfx_volume", "speech_volume" })
		ConfMan.setInt(type, volume, Common::ConfigManager::kTransientDomain);
	if (g_engine)
		g_engine->syncSoundSettings();
}

void Window::playTone() {
	if (!g_engine)
		return;
	const int rate = 22050, count = rate / 5;
	int16 *samples = (int16 *)malloc(count * sizeof(int16));
	for (int i = 0; i < count; i++)
		samples[i] = (int16)(9000 * SDL_sinf(i * 2 * SDL_PI_F * 660 / rate) * (count - i) / count);
	byte flags = Audio::FLAG_16BITS;
#ifdef SCUMM_LITTLE_ENDIAN
	flags |= Audio::FLAG_LITTLE_ENDIAN;
#endif
	Audio::Mixer *mixer = g_system->getMixer();
	mixer->stopHandle(_tone);
	mixer->playStream(Audio::Mixer::kSFXSoundType, &_tone, Audio::makeRawStream((byte *)samples, count * sizeof(int16), rate, flags));
}

void Window::drawBehind() {
	drawPicture();
	SDL_SetRenderLogicalPresentation(_renderer, 0, 0, SDL_LOGICAL_PRESENTATION_DISABLED);
	SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(_renderer, 0, 0, 0, 150);
	SDL_RenderFillRect(_renderer, nullptr);
	SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE);
}

int Window::showMessage(const Common::U32String &text, const Common::U32StringArray &buttons) {
	Common::Array<Common::String> labels;
	for (const auto &button : buttons)
		labels.push_back(button.encode());
	Common::Array<SDL_MessageBoxButtonData> data;
	for (uint i = 0; i < labels.size(); i++) {
		SDL_MessageBoxButtonData button;
		button.flags = i == 0 ? SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT : 0;
		if (i + 1 == labels.size())
			button.flags |= SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT;
		button.buttonID = i;
		button.text = labels[i].c_str();
		data.push_back(button);
	}

	const Common::String message = text.encode();
	SDL_MessageBoxData box;
	SDL_zero(box);
	box.flags = SDL_MESSAGEBOX_INFORMATION | SDL_MESSAGEBOX_BUTTONS_LEFT_TO_RIGHT;
	box.window = _window;
	box.title = "Detektiv Launcher";
	box.message = message.c_str();
	box.numbuttons = data.size();
	box.buttons = data.begin();

	SDL_ShowCursor();
	int pressed = -1;
	if (!SDL_ShowMessageBox(&box, &pressed))
		warning("SDL: %s", SDL_GetError());
	_dirty = true;
	// Closing the box counts as the last button, which is the harmless one
	return pressed < 0 ? (int)labels.size() - 1 : pressed;
}

// --- Borders and hints --------------------------------------------------------

void Window::setHot(Borders::Button button, bool hand) {
	if (button != _hot) {
		_hot = button;
		_dirty = true;
	}
	if (hand == _hand)
		return;
	_hand = hand;
	// SDL keeps them until the end
	static SDL_Cursor *const pointer = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_POINTER);
	SDL_SetCursor(hand && pointer ? pointer : SDL_GetDefaultCursor());
}

bool Window::clickBeside(const SDL_Event &event) {
	const uint32 button = 1u << event.button.button;
	if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
		// Somebody may pull something out of the picture, then the game has to know that he let it go
		const bool mine = _besideButtons & button;
		_besideButtons &= ~button;
		return mine;
	}
	const float x = event.button.x, y = event.button.y;
	if (!g_options.borders || (x >= 0 && y >= 0 && x < _width && y < _height))
		return false;
	_besideButtons |= button;
	if (event.button.button != SDL_BUTTON_LEFT)
		return true;
	switch (_borders.at(x, y)) {
	case Borders::kNotebook:
		toggleNotebook();
		break;
	case Borders::kHints:
		toggleHints();
		break;
	case Borders::kOptions:
		_hintBox.close();
		_optionsWanted = true;
		break;
	case Borders::kFullscreen:
		toggleFullscreen();
		break;
	default:
		break;
	}
	return true;
}

void Window::toggleHints() {
	if (!Game::hasHints())
		return;
	if (_hintBox.visible())
		_hintBox.close();
	else
		_hintsWanted = true;
	_dirty = true;
}

void Window::openHints() {
	_hintsWanted = false;
	if (!_texture)
		return;
	_keyboard.close();
	_notebook.close();
	_hintBox.open(_width, _height);
	SDL_ShowCursor(); // the game may have hidden its own
	_dirty = true;
}

void Window::hintsClosed() {
	setHot(_hot, _hot != Borders::kNoButton);
	if (_mouseInside)
		SDL_HideCursor();
	_dirty = true;
}

// --- Input ----------------------------------------------------------------

static Common::KeyCode toKeyCode(SDL_Keycode key) {
	if ((key >= SDLK_A && key <= SDLK_Z) || (key >= SDLK_0 && key <= SDLK_9))
		return (Common::KeyCode)key;

	switch (key) {
	case SDLK_BACKSPACE: return Common::KEYCODE_BACKSPACE;
	case SDLK_TAB: return Common::KEYCODE_TAB;
	case SDLK_CLEAR: return Common::KEYCODE_CLEAR;
	case SDLK_RETURN: return Common::KEYCODE_RETURN;
	case SDLK_PAUSE: return Common::KEYCODE_PAUSE;
	case SDLK_ESCAPE: return Common::KEYCODE_ESCAPE;
	case SDLK_SPACE: return Common::KEYCODE_SPACE;
	case SDLK_EXCLAIM: return Common::KEYCODE_EXCLAIM;
	case SDLK_DBLAPOSTROPHE: return Common::KEYCODE_QUOTEDBL;
	case SDLK_HASH: return Common::KEYCODE_HASH;
	case SDLK_DOLLAR: return Common::KEYCODE_DOLLAR;
	case SDLK_AMPERSAND: return Common::KEYCODE_AMPERSAND;
	case SDLK_APOSTROPHE: return Common::KEYCODE_QUOTE;
	case SDLK_LEFTPAREN: return Common::KEYCODE_LEFTPAREN;
	case SDLK_RIGHTPAREN: return Common::KEYCODE_RIGHTPAREN;
	case SDLK_ASTERISK: return Common::KEYCODE_ASTERISK;
	case SDLK_PLUS: return Common::KEYCODE_PLUS;
	case SDLK_COMMA: return Common::KEYCODE_COMMA;
	case SDLK_MINUS: return Common::KEYCODE_MINUS;
	case SDLK_PERIOD: return Common::KEYCODE_PERIOD;
	case SDLK_SLASH: return Common::KEYCODE_SLASH;
	case SDLK_COLON: return Common::KEYCODE_COLON;
	case SDLK_SEMICOLON: return Common::KEYCODE_SEMICOLON;
	case SDLK_LESS: return Common::KEYCODE_LESS;
	case SDLK_EQUALS: return Common::KEYCODE_EQUALS;
	case SDLK_GREATER: return Common::KEYCODE_GREATER;
	case SDLK_QUESTION: return Common::KEYCODE_QUESTION;
	case SDLK_AT: return Common::KEYCODE_AT;
	case SDLK_LEFTBRACKET: return Common::KEYCODE_LEFTBRACKET;
	case SDLK_BACKSLASH: return Common::KEYCODE_BACKSLASH;
	case SDLK_RIGHTBRACKET: return Common::KEYCODE_RIGHTBRACKET;
	case SDLK_CARET: return Common::KEYCODE_CARET;
	case SDLK_UNDERSCORE: return Common::KEYCODE_UNDERSCORE;
	case SDLK_GRAVE: return Common::KEYCODE_BACKQUOTE;
	case SDLK_DELETE: return Common::KEYCODE_DELETE;
	case SDLK_KP_PERIOD: return Common::KEYCODE_KP_PERIOD;
	case SDLK_KP_DIVIDE: return Common::KEYCODE_KP_DIVIDE;
	case SDLK_KP_MULTIPLY: return Common::KEYCODE_KP_MULTIPLY;
	case SDLK_KP_MINUS: return Common::KEYCODE_KP_MINUS;
	case SDLK_KP_PLUS: return Common::KEYCODE_KP_PLUS;
	case SDLK_KP_ENTER: return Common::KEYCODE_KP_ENTER;
	case SDLK_KP_EQUALS: return Common::KEYCODE_KP_EQUALS;
	case SDLK_UP: return Common::KEYCODE_UP;
	case SDLK_DOWN: return Common::KEYCODE_DOWN;
	case SDLK_RIGHT: return Common::KEYCODE_RIGHT;
	case SDLK_LEFT: return Common::KEYCODE_LEFT;
	case SDLK_INSERT: return Common::KEYCODE_INSERT;
	case SDLK_HOME: return Common::KEYCODE_HOME;
	case SDLK_END: return Common::KEYCODE_END;
	case SDLK_PAGEUP: return Common::KEYCODE_PAGEUP;
	case SDLK_PAGEDOWN: return Common::KEYCODE_PAGEDOWN;
	case SDLK_F1: return Common::KEYCODE_F1;
	case SDLK_F2: return Common::KEYCODE_F2;
	case SDLK_F3: return Common::KEYCODE_F3;
	case SDLK_F4: return Common::KEYCODE_F4;
	case SDLK_F5: return Common::KEYCODE_F5;
	case SDLK_F6: return Common::KEYCODE_F6;
	case SDLK_F7: return Common::KEYCODE_F7;
	case SDLK_F8: return Common::KEYCODE_F8;
	case SDLK_F9: return Common::KEYCODE_F9;
	case SDLK_F10: return Common::KEYCODE_F10;
	case SDLK_F11: return Common::KEYCODE_F11;
	case SDLK_F12: return Common::KEYCODE_F12;
	case SDLK_F13: return Common::KEYCODE_F13;
	case SDLK_F14: return Common::KEYCODE_F14;
	case SDLK_F15: return Common::KEYCODE_F15;
	case SDLK_CAPSLOCK: return Common::KEYCODE_CAPSLOCK;
	case SDLK_RSHIFT: return Common::KEYCODE_RSHIFT;
	case SDLK_LSHIFT: return Common::KEYCODE_LSHIFT;
	case SDLK_RCTRL: return Common::KEYCODE_RCTRL;
	case SDLK_LCTRL: return Common::KEYCODE_LCTRL;
	case SDLK_RALT: return Common::KEYCODE_RALT;
	case SDLK_LALT: return Common::KEYCODE_LALT;
	case SDLK_MODE: return Common::KEYCODE_MODE;
	case SDLK_HELP: return Common::KEYCODE_HELP;
	case SDLK_SYSREQ: return Common::KEYCODE_SYSREQ;
	case SDLK_MENU: return Common::KEYCODE_MENU;
	case SDLK_POWER: return Common::KEYCODE_POWER;
	case SDLK_UNDO: return Common::KEYCODE_UNDO;
	case SDLK_SCROLLLOCK: return Common::KEYCODE_SCROLLOCK;
	case SDLK_NUMLOCKCLEAR: return Common::KEYCODE_NUMLOCK;
	case SDLK_LGUI: return Common::KEYCODE_LSUPER;
	case SDLK_RGUI: return Common::KEYCODE_RSUPER;
	case SDLK_PRINTSCREEN: return Common::KEYCODE_PRINT;
	case SDLK_APPLICATION: return Common::KEYCODE_COMPOSE;
	case SDLK_KP_0: return Common::KEYCODE_KP0;
	case SDLK_KP_1: return Common::KEYCODE_KP1;
	case SDLK_KP_2: return Common::KEYCODE_KP2;
	case SDLK_KP_3: return Common::KEYCODE_KP3;
	case SDLK_KP_4: return Common::KEYCODE_KP4;
	case SDLK_KP_5: return Common::KEYCODE_KP5;
	case SDLK_KP_6: return Common::KEYCODE_KP6;
	case SDLK_KP_7: return Common::KEYCODE_KP7;
	case SDLK_KP_8: return Common::KEYCODE_KP8;
	case SDLK_KP_9: return Common::KEYCODE_KP9;
	case SDLK_PERCENT: return Common::KEYCODE_PERCENT;
	case SDLK_F16: return Common::KEYCODE_F16;
	case SDLK_F17: return Common::KEYCODE_F17;
	case SDLK_F18: return Common::KEYCODE_F18;
	case SDLK_CUT: return Common::KEYCODE_CUT;
	case SDLK_COPY: return Common::KEYCODE_COPY;
	case SDLK_PASTE: return Common::KEYCODE_PASTE;
	case SDLK_SELECT: return Common::KEYCODE_SELECT;
	case SDLK_CANCEL: return Common::KEYCODE_CANCEL;
	default: return Common::KEYCODE_INVALID;
	}
}

static byte toFlags(SDL_Keymod mod) {
	byte flags = 0;
	if (mod & SDL_KMOD_CTRL)
		flags |= Common::KBD_CTRL;
	if (mod & SDL_KMOD_ALT)
		flags |= Common::KBD_ALT;
	if (mod & SDL_KMOD_SHIFT)
		flags |= Common::KBD_SHIFT;
	if (mod & SDL_KMOD_GUI)
		flags |= Common::KBD_META;
	if (mod & SDL_KMOD_NUM)
		flags |= Common::KBD_NUM;
	if (mod & SDL_KMOD_CAPS)
		flags |= Common::KBD_CAPS;
	return flags;
}

// The character a key types with the keyboard layout and the modifiers of the player
static uint16 toCharacter(const SDL_KeyboardEvent &event, Common::KeyCode code) {
	if (code >= Common::KEYCODE_F1 && code <= Common::KEYCODE_F9)
		return code - Common::KEYCODE_F1 + Common::ASCII_F1;
	if (code >= Common::KEYCODE_KP0 && code <= Common::KEYCODE_KP9)
		return (event.mod & SDL_KMOD_NUM) ? code - Common::KEYCODE_KP0 + '0' : 0;
	if (code >= Common::KEYCODE_UP && code <= Common::KEYCODE_PAGEDOWN)
		return code;
	if (code >= Common::KEYCODE_NUMLOCK)
		return 0;

	const SDL_Keycode typed = SDL_GetKeyFromScancode(event.scancode, event.mod, false);
	if (typed >= 0x20 && typed <= 0xFF)
		return typed;
	return code;
}

Common::Point Window::toGame(float x, float y) const {
	return Common::Point(CLIP((int)SDL_floorf(x), 0, _width - 1), CLIP((int)SDL_floorf(y), 0, _height - 1));
}

void Window::handle(SDL_Event &event, Common::EventManager &events) {
	const bool scripted = !g_options.testScript.empty();
	Common::Event out;

	switch (event.type) {
	case SDL_EVENT_QUIT:
		_hintBox.close();
		out.type = Common::EVENT_QUIT;
		events.pushEvent(out);
		break;

	case SDL_EVENT_WINDOW_EXPOSED:
	case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
		_dirty = true;
		break;

	case SDL_EVENT_WINDOW_MOUSE_LEAVE:
		if (!scripted) {
			_mouseInside = false;
			setHot(Borders::kNoButton, false);
			_dirty = true;
		}
		break;

	case SDL_EVENT_MOUSE_MOTION:
		if (scripted && event.motion.which != kTestDevice)
			break;
		SDL_ConvertEventToRenderCoordinates(_renderer, &event);
		_mouse = out.mouse = toGame(event.motion.x, event.motion.y);
		_mouseInside = event.motion.x >= 0 && event.motion.y >= 0 && event.motion.x < _width && event.motion.y < _height;
		if (_hintBox.visible()) {
			const Borders::Button button = _mouseInside ? Borders::kNoButton : _borders.at(event.motion.x, event.motion.y);
			_hintBox.hover(_mouse);
			setHot(button, button != Borders::kNoButton || (_mouseInside && _hintBox.onButton(_mouse)));
			SDL_ShowCursor();
			break;
		}
		setHot(_mouseInside ? Borders::kNoButton : _borders.at(event.motion.x, event.motion.y), !_mouseInside && _borders.at(event.motion.x, event.motion.y) != Borders::kNoButton);
		// Beside the picture the normal cursor helps to find the way back
		if (_mouseInside)
			SDL_HideCursor();
		else
			SDL_ShowCursor();
		_dirty = true;
		out.type = Common::EVENT_MOUSEMOVE;
		events.pushEvent(out);
		break;

	case SDL_EVENT_MOUSE_BUTTON_DOWN:
	case SDL_EVENT_MOUSE_BUTTON_UP: {
		if (scripted && event.button.which != kTestDevice)
			break;
		const bool down = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
		if (event.button.button == SDL_BUTTON_LEFT)
			out.type = down ? Common::EVENT_LBUTTONDOWN : Common::EVENT_LBUTTONUP;
		else if (event.button.button == SDL_BUTTON_RIGHT)
			out.type = down ? Common::EVENT_RBUTTONDOWN : Common::EVENT_RBUTTONUP;
		else
			break;
		SDL_ConvertEventToRenderCoordinates(_renderer, &event);
		if (clickBeside(event))
			break;
		_mouse = out.mouse = toGame(event.button.x, event.button.y);
		if (event.button.button == SDL_BUTTON_LEFT && typeClick(down, events))
			break;
		if (event.button.button != SDL_BUTTON_LEFT && (_notebook.visible() || _hintBox.visible()))
			break;
		events.pushEvent(out);
		break;
	}

	case SDL_EVENT_KEY_DOWN:
	case SDL_EVENT_KEY_UP: {
		if (scripted && event.key.which != kTestDevice)
			break;
		const bool down = event.type == SDL_EVENT_KEY_DOWN;
		bool fullscreen = event.key.key == SDLK_F11 || (event.key.key == SDLK_RETURN && (event.key.mod & SDL_KMOD_ALT));
#ifdef MACOSX
		// F11 often belongs to the system. Ctrl+Cmd+F is in the menu that SDL adds.
		fullscreen = fullscreen || (event.key.key == SDLK_F && (event.key.mod & SDL_KMOD_GUI) && !(event.key.mod & SDL_KMOD_CTRL));
#endif
		if (fullscreen) {
			if (down && !event.key.repeat)
				toggleFullscreen();
			break;
		}
		if (event.key.key == SDLK_TAB && g_options.notebook) {
			if (down && !event.key.repeat)
				toggleNotebook();
			break;
		}
		if (event.key.key == SDLK_F1) {
			if (down && !event.key.repeat)
				toggleHints();
			break;
		}
		if (_hintBox.visible()) {
			if (down && !event.key.repeat)
				_hintBox.key(event.key.key);
			_dirty = true;
			break;
		}
		if (down && readNotebook(event))
			break;
		if (event.key.key == SDLK_ESCAPE) {
			if (down && !event.key.repeat)
				_optionsWanted = true;
			break;
		}
		out.type = down ? Common::EVENT_KEYDOWN : Common::EVENT_KEYUP;
		out.kbd.keycode = toKeyCode(event.key.key);
		out.kbd.flags = toFlags(event.key.mod);
		out.kbd.ascii = toCharacter(event.key, out.kbd.keycode);
		out.kbdRepeat = event.key.repeat;
		events.pushEvent(out);
		break;
	}

	case SDL_EVENT_MOUSE_WHEEL:
		if (_notebook.visible() && event.wheel.y != 0) {
			_notebook.scroll(event.wheel.y > 0 ? -3 : 3);
			_dirty = true;
		}
		break;

	default:
		if (_gamepad && !_gamepad->connection(event) && !typeGamepad(event, events))
			handleGamepad(event, events);
		break;
	}
}

void Window::handleGamepad(const SDL_Event &event, Common::EventManager &events) {
	if (_notebook.visible()) {
		SDL_Event key = event;
		if (event.type != SDL_EVENT_GAMEPAD_BUTTON_UP && _gamepad->toKey(key) && readNotebook(key))
			return;
	}
	bool down = false;
	Common::Event out;
	const Gamepad::Action action = _gamepad->action(event, down);
	if (_hintBox.visible() && action != Gamepad::kFullscreen && action != Gamepad::kOptions && action != Gamepad::kNotebook) {
		SDL_Event key = event;
		if (action == Gamepad::kHints && down)
			_hintBox.close();
		else if (_gamepad->toKey(key))
			_hintBox.key(key.key.key);
		_dirty = true;
		return;
	}
	switch (action) {
	case Gamepad::kHints:
		if (down)
			toggleHints();
		return;
	case Gamepad::kClick:
		if (typeClick(down, events))
			return;
		out.type = down ? Common::EVENT_LBUTTONDOWN : Common::EVENT_LBUTTONUP;
		break;
	case Gamepad::kNotebook:
		if (down && g_options.notebook)
			toggleNotebook();
		return;
	case Gamepad::kOptions:
		if (down) {
			_hintBox.close();
			_optionsWanted = true;
		}
		return;
	case Gamepad::kRightClick:
		out.type = down ? Common::EVENT_RBUTTONDOWN : Common::EVENT_RBUTTONUP;
		break;
	case Gamepad::kKeyboard:
		if (down)
			toggleKeyboard();
		return;
	case Gamepad::kFullscreen:
		if (down && !inGamingMode())
			toggleFullscreen();
		return;
	default:
		return;
	}
	out.mouse = _mouse;
	events.pushEvent(out);
}

void Window::movePointer(Common::EventManager &events) {
	const uint32 now = g_system->getMillis(true);
	// After a pause such as a scene change the pointer must not jump
	const float seconds = MIN<uint32>(now - _pointerTime, 50) / 1000.0f;
	_pointerTime = now;
	if (!_gamepad || !_gamepad->connected() || _hintBox.visible())
		return;
	if (_testMoving)
		steerTestPad();
	float x, y;
	_gamepad->speed(x, y, _keyboard.visible());
	if ((x == 0 && y == 0) || seconds == 0)
		return;
	// The mouse may have moved in between
	if (!_mouseInside && _mouse == Common::Point(0, 0))
		_mouse = Common::Point(_width / 2, _height / 2);
	if (toGame(_pointerX, _pointerY) != _mouse) {
		_pointerX = _mouse.x + 0.5f;
		_pointerY = _mouse.y + 0.5f;
	}
	_pointerX = CLIP<float>(_pointerX + x * seconds, 0, _width - 0.5f);
	_pointerY = CLIP<float>(_pointerY + y * seconds, 0, _height - 0.5f);
	const Common::Point place = toGame(_pointerX, _pointerY);
	if (place == _mouse && _mouseInside)
		return;
	if (!_mouseInside)
		SDL_HideCursor();
	_mouseInside = true;
	_dirty = true;
	Common::Event out;
	out.type = Common::EVENT_MOUSEMOVE;
	out.mouse = _mouse = place;
	events.pushEvent(out);
}

void Window::steerTestPad() {
	const float x = _testTarget.x - _mouse.x, y = _testTarget.y - _mouse.y;
	const float distance = SDL_sqrtf(x * x + y * y);
	if (distance < 1 && _mouseInside) {
		_gamepad->steer(0, 0, 0, 0);
		_testMoving = false;
	} else if (distance < 1) {
		_gamepad->steer(0, 0, 0.6f, 0); // only to make the pointer appear
	} else if (distance > 40 && !_keyboard.visible()) { // which needs the left stick for itself
		const float tilt = distance > 120 ? 1 : 0.6f;
		_gamepad->steer(tilt * x / distance, tilt * y / distance, 0, 0);
	} else {
		const float tilt = distance > 8 ? 1 : 0.6f;
		_gamepad->steer(0, 0, tilt * x / distance, tilt * y / distance);
	}
}

// --- Notebook ---------------------------------------------------------------

void Window::toggleNotebook() {
	_hintBox.close();
	if (_notebook.visible()) {
		_notebook.close();
	} else {
		_keyboard.close();
		_notebook.open(_width, _height);
	}
	_dirty = true;
}

bool Window::readNotebook(const SDL_Event &event) {
	if (!_notebook.visible())
		return false;
	switch (event.key.key) {
	case SDLK_UP: _notebook.scroll(-1); break;
	case SDLK_DOWN: _notebook.scroll(1); break;
	case SDLK_PAGEUP: _notebook.page(-1); break;
	case SDLK_PAGEDOWN: _notebook.page(1); break;
	case SDLK_HOME: _notebook.scroll(-100000); break;
	case SDLK_END: _notebook.scroll(100000); break;
	case SDLK_ESCAPE: _notebook.close(); break;
	default: break;
	}
	_dirty = true;
	return true;
}

// --- Keyboard on the screen -----------------------------------------------

void Window::toggleKeyboard() {
	if (_keyboard.visible())
		_keyboard.close();
	else
		_keyboard.open(_mouse, _width, _height);
	_dirty = true;
}

void Window::typeKey(bool down, Common::EventManager &events, bool backspace) {
	_dirty = true;
	if (down == _typing)
		return;
	if (down && backspace)
		_typed = Common::KeyState(Common::KEYCODE_BACKSPACE, Common::ASCII_BACKSPACE);
	else if (down && !_keyboard.press(_typed))
		return;
	// The game wants to see a key go down and up like on a real keyboard
	_typing = down;
	Common::Event out;
	out.type = down ? Common::EVENT_KEYDOWN : Common::EVENT_KEYUP;
	out.kbd = _typed;
	events.pushEvent(out);
}

bool Window::typeClick(bool down, Common::EventManager &events) {
	if (!down) {
		const bool mine = _typeClicked;
		_typeClicked = false;
		if (mine)
			typeKey(false, events);
		if (_notebookClicked) {
			_notebookClicked = false;
			return true;
		}
		return mine;
	}
	if (_hintBox.visible()) {
		_hintBox.click(_mouse);
		setHot(Borders::kNoButton, _hintBox.onButton(_mouse));
		_notebookClicked = true; // the release is not for the game either
		_dirty = true;
		return true;
	}
	if (g_options.notebook && _notebook.click(_mouse, _width, _height)) {
		_notebookClicked = true;
		_dirty = true;
		return true;
	}
	if (!_keyboard.choose(_mouse))
		return false;
	_typeClicked = true;
	typeKey(true, events);
	return true;
}

bool Window::typeGamepad(const SDL_Event &event, Common::EventManager &events) {
	if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_UP) {
		const bool backspace = event.gbutton.button == SDL_GAMEPAD_BUTTON_EAST;
		if (backspace || event.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) {
			const uint32 button = 1u << event.gbutton.button;
			if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
				if (!_keyboard.visible())
					return false;
				_typeButtons |= button;
				typeKey(true, events, backspace);
				return true;
			}
			// The game never sees the release if it did not see the press, even after the keyboard has closed
			if (!(_typeButtons & button))
				return false;
			_typeButtons &= ~button;
			if (!_typeButtons)
				typeKey(false, events);
			return true;
		}
	}
	if (!_keyboard.visible())
		return false;
	SDL_Event key = event;
	if (event.type == SDL_EVENT_GAMEPAD_BUTTON_UP || !_gamepad->toKey(key))
		return false;
	const SDL_Keycode code = key.key.key;
	if (code != SDLK_UP && code != SDLK_DOWN && code != SDLK_LEFT && code != SDLK_RIGHT)
		return false;
	_keyboard.step((code == SDLK_RIGHT) - (code == SDLK_LEFT), (code == SDLK_DOWN) - (code == SDLK_UP));
	_stepKey = code;
	_stepTime = g_system->getMillis(true) + 400;
	_dirty = true;
	return true;
}

void Window::repeatStep() {
	if (!_stepKey)
		return;
	if (!_keyboard.visible() || !_gamepad || !_gamepad->held(_stepKey)) {
		_stepKey = 0;
		return;
	}
	const uint32 now = g_system->getMillis(true);
	if (now < _stepTime)
		return;
	_stepTime = now + 110;
	_keyboard.step((_stepKey == SDLK_RIGHT) - (_stepKey == SDLK_LEFT), (_stepKey == SDLK_DOWN) - (_stepKey == SDLK_UP));
	_dirty = true;
}

// Types with the simulated controller: every call presses or releases one button
void Window::typeTestPad() {
	if (_testButton >= 0) {
		_gamepad->press(_testButton, false);
		_testButton = -1;
		return;
	}
	if (!_testKey && !_testClosing)
		return;
	if (_testClosing ? _keyboard.visible() : !_keyboard.visible()) {
		_testButton = SDL_GAMEPAD_BUTTON_NORTH;
	} else if (_testClosing) {
		_testClosing = false;
		return;
	} else {
		const Common::Point way = _keyboard.distance(_testKey);
		const bool shift = _keyboard.needsShift(_testKey);
		if (way.y)
			_testButton = way.y > 0 ? SDL_GAMEPAD_BUTTON_DPAD_DOWN : SDL_GAMEPAD_BUTTON_DPAD_UP;
		else if (way.x)
			_testButton = way.x > 0 ? SDL_GAMEPAD_BUTTON_DPAD_RIGHT : SDL_GAMEPAD_BUTTON_DPAD_LEFT;
		else if (shift)
			_testButton = SDL_GAMEPAD_BUTTON_SOUTH;
		else {
			_gamepad->press(SDL_GAMEPAD_BUTTON_SOUTH, true); // until the script lets the key go
			_testKey = 0;
			return;
		}
	}
	_gamepad->press(_testButton, true);
}

void Window::pump(Common::EventManager &events) {
	SDL_Event event;
	while (SDL_PollEvent(&event))
		handle(event, events);
	if (g_options.testPad)
		typeTestPad();
	repeatStep();
	if (g_options.notebook && _notebook.update(g_system->getMillis(true)))
		_dirty = true;
	if (_notebook.visible())
		_readNews = Game::g_notes.news();
	movePointer(events);
}

void Window::warpMouse(int x, int y) {
	float windowX, windowY;
	if (_mouseInside && SDL_RenderCoordinatesToWindow(_renderer, x + 0.5f, y + 0.5f, &windowX, &windowY))
		SDL_WarpMouseInWindow(_window, windowX, windowY);
	_mouse = Common::Point(x, y);
	_dirty = true;
}

void Window::inject(const Common::Event &event) {
	SDL_Event out;
	SDL_zero(out);
	const SDL_WindowID window = SDL_GetWindowID(_window);
	float x, y;
	SDL_RenderCoordinatesToWindow(_renderer, event.mouse.x + 0.5f, event.mouse.y + 0.5f, &x, &y);
	if (g_options.testPad && event.type == Common::EVENT_MOUSEMOVE) {
		_testTarget = event.mouse;
		_testMoving = true;
		return;
	}
	if (g_options.testPad && (event.type == Common::EVENT_LBUTTONDOWN || event.type == Common::EVENT_LBUTTONUP)) {
		_gamepad->press(SDL_GAMEPAD_BUTTON_SOUTH, event.type == Common::EVENT_LBUTTONDOWN);
		return;
	}
	if (g_options.testPad && event.type == Common::EVENT_KEYDOWN) {
		_testKey = event.kbd.ascii;
		return;
	}
	if (g_options.testPad && event.type == Common::EVENT_KEYUP) {
		_gamepad->press(SDL_GAMEPAD_BUTTON_SOUTH, false);
		_testClosing = true;
		return;
	}

	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		out.type = SDL_EVENT_MOUSE_MOTION;
		out.motion.windowID = window;
		out.motion.which = kTestDevice;
		out.motion.x = x;
		out.motion.y = y;
		break;
	case Common::EVENT_LBUTTONDOWN:
	case Common::EVENT_LBUTTONUP:
		out.type = event.type == Common::EVENT_LBUTTONDOWN ? SDL_EVENT_MOUSE_BUTTON_DOWN : SDL_EVENT_MOUSE_BUTTON_UP;
		out.button.windowID = window;
		out.button.which = kTestDevice;
		out.button.button = SDL_BUTTON_LEFT;
		out.button.down = event.type == Common::EVENT_LBUTTONDOWN;
		out.button.x = x;
		out.button.y = y;
		break;
	case Common::EVENT_KEYDOWN:
	case Common::EVENT_KEYUP: {
		SDL_Keymod mod = SDL_KMOD_NONE;
		out.type = event.type == Common::EVENT_KEYDOWN ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
		out.key.windowID = window;
		out.key.which = kTestDevice;
		// Keys without a character, see the command taste of the test scripts
		const SDL_Keycode typed = event.kbd.ascii == 1 ? SDLK_F1 : event.kbd.ascii == 2 ? SDLK_RIGHT : event.kbd.ascii;
		out.key.scancode = SDL_GetScancodeFromKey(typed, &mod);
		out.key.key = SDL_GetKeyFromScancode(out.key.scancode, SDL_KMOD_NONE, false);
		out.key.mod = mod;
		out.key.down = event.type == Common::EVENT_KEYDOWN;
		break;
	}
	default:
		out.type = SDL_EVENT_QUIT;
		break;
	}
	SDL_PushEvent(&out);
}

// --- Sound ----------------------------------------------------------------

static void SDLCALL feedSound(void *userdata, SDL_AudioStream *stream, int needed, int total) {
	Audio::MixerImpl *mixer = (Audio::MixerImpl *)userdata;
	byte buffer[4096];
	while (needed > 0) {
		const int size = MIN<int>(needed + 3, sizeof(buffer)) & ~3; // whole stereo samples
		mixer->mixCallback(buffer, size);
		SDL_PutAudioStreamData(stream, buffer, size);
		needed -= size;
	}
}

bool Sound::open(Audio::MixerImpl *mixer, uint rate) {
	if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, (int)rate };
	_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feedSound, mixer);
	if (!_stream) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	debug("Sound: %u Hz, %s", rate, SDL_GetCurrentAudioDriver());
	return SDL_ResumeAudioStreamDevice(_stream);
}

Sound::~Sound() {
	if (_stream)
		SDL_DestroyAudioStream(_stream);
	SDL_QuitSubSystem(SDL_INIT_AUDIO);
}

// --- Everything else ------------------------------------------------------

void preciseSleep(uint32 ms) {
	SDL_DelayPrecise(SDL_MS_TO_NS((uint64)ms));
}

Common::String defaultDataPath() {
	char *path = SDL_GetPrefPath(nullptr, "Detektiv Launcher");
	const Common::String result = path ? path : "";
	SDL_free(path);
	if (result.empty())
		return result;
	// Up to version 1.1.0 the program had another name. Take over its folder with the
	// saves as long as the new one is empty, only then can it be removed.
	const Common::String folder(result.c_str(), result.size() - 1);
	const Common::String old = Common::String(folder.c_str(), folder.size() - strlen("Detektiv Launcher")) + "TKKG Launcher";
	SDL_PathInfo info;
	if (SDL_GetPathInfo(old.c_str(), &info) && info.type == SDL_PATHTYPE_DIRECTORY && SDL_RemovePath(folder.c_str())
	    && !SDL_RenamePath(old.c_str(), folder.c_str()))
		return old + result.lastChar();
	return result;
}

Common::String programPath() {
	const char *path = SDL_GetBasePath();
	return path ? path : "";
}

void showError(const Common::String &text) {
	fprintf(stderr, "%s\n", text.c_str());
	if (!g_options.headless && g_options.testScript.empty() && g_options.launcherInput.empty())
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Detektiv Launcher", text.c_str(), nullptr);
}

class ThreadMutex final : public Common::MutexInternal {
public:
	ThreadMutex() : _mutex(SDL_CreateMutex()) {}
	~ThreadMutex() override { SDL_DestroyMutex(_mutex); }

	bool lock() override {
		SDL_LockMutex(_mutex);
		return true;
	}
	bool unlock() override {
		SDL_UnlockMutex(_mutex);
		return true;
	}

private:
	SDL_Mutex *_mutex;
};

Common::MutexInternal *createThreadMutex() {
	return new ThreadMutex();
}

}
