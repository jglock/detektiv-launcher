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

#include "host/options.h"
#include "host/windowsize.h"

#include "common/util.h"

namespace Host {

static const int kHeights[] = { 480, 600, 720, 840, 960, 1080, 1200, 1440, 1680, 1920, 2160, 2400, 2880 };
// Room beside the window, in the units of SDL
static const int kSideRoom = 20;

static SDL_Point g_screen = { 0, 0 };
static bool g_hasScreen = false;

WindowSizes::WindowSizes(SDL_DisplayID display) {
	if (!display)
		display = SDL_GetPrimaryDisplay();
	SDL_Rect bounds = { 0, 0, 640, 480 };
	SDL_GetDisplayBounds(display, &bounds);
	if (!SDL_GetDisplayUsableBounds(display, &_desktop))
		_desktop = bounds;
	const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(display);
	if (mode && mode->pixel_density > 0)
		_density = mode->pixel_density;
	float scale = SDL_GetDisplayContentScale(display);

	int testWidth, testHeight;
	float testScale = 1;
	if (sscanf(g_options.testScreen.c_str(), "%dx%d@%f", &testWidth, &testHeight, &testScale) >= 2) {
		scale = testScale;
		bounds.w = testWidth;
		bounds.h = testHeight;
		_desktop = bounds;
		_desktop.h -= (int)(40 * scale); // the taskbar
	}
	_screenWidth = (int)(bounds.w * _density + 0.5f);
	_screenHeight = (int)(bounds.h * _density + 0.5f);
	// Title bars grow with the scale of the desktop
	_title = MAX(40, (int)(40 * scale / _density));

	const int room = MIN(_desktop.h - _title, (_desktop.w - kSideRoom) * 3 / 4);
	_largest = MAX(240, (int)(room * _density) / 12 * 12);
	_choices.push_back(kSizeAutomatic);
	for (const int height : kHeights) {
		if (height + 24 <= _largest)
			_choices.push_back(height);
	}
	_choices.push_back(kSizeLargest);
}

int WindowSizes::height(int choice) const {
	if (choice == kSizeLargest)
		return _largest;
	if (choice > 0)
		return MIN(choice, _largest);
	// Whole multiples of the original are the sharpest, but should not waste the screen
	const int whole = _largest / 480 * 480;
	if (whole * 4 >= _largest * 3)
		return whole;
	int result = _largest;
	for (const int height : kHeights) {
		if (height * 10 <= _largest * 9)
			result = height;
	}
	return result;
}

int WindowSizes::width(int height, bool wide) const {
	const int narrow = height * 4 / 3;
	return wide ? MAX(narrow, MIN((int)((_desktop.w - kSideRoom) * _density), height * 16 / 9)) : narrow;
}

uint WindowSizes::find(int choice) const {
	uint result = 0;
	for (uint i = 0; i < _choices.size(); i++) {
		if (_choices[i] == choice)
			return i;
		// A size from a larger screen
		if (choice > 0 && (_choices[i] == kSizeLargest ? _largest : _choices[i]) <= choice)
			result = i;
	}
	return result;
}

int WindowSizes::next(int choice, int step) const {
	return _choices[CLIP<int>((int)find(choice) + step, 0, (int)_choices.size() - 1)];
}

Common::String WindowSizes::describe(int choice, bool wide) const {
	choice = _choices[find(choice)];
	const int pixels = height(choice);
	const Common::String size = Common::String::format("%d x %d", width(pixels, wide), pixels);
	return choice == kSizeAutomatic ? "Automatisch (" + size + ")" : choice == kSizeLargest ? "Größtmöglich (" + size + ")" : size;
}

Common::String WindowSizes::screen() const {
	return Common::String::format("%d x %d", _screenWidth, _screenHeight);
}

SDL_Rect WindowSizes::place(int choice, bool wide) const {
	const int pixels = height(choice);
	SDL_Rect result;
	result.w = (int)(width(pixels, wide) / _density + 0.5f);
	result.h = (int)(pixels / _density + 0.5f);
	result.x = _desktop.x + (_desktop.w - result.w) / 2;
	result.y = _desktop.y + _title + (_desktop.h - _title - result.h) / 2;
	keepInside(result);
	return result;
}

void WindowSizes::keepInside(SDL_Rect &window) const {
	window.x = MAX(_desktop.x, MIN(window.x, _desktop.x + _desktop.w - window.w));
	window.y = MAX(_desktop.y + _title, MIN(window.y, _desktop.y + _desktop.h - window.h));
}

void rememberScreen(SDL_Window *window) {
	SDL_Rect bounds;
	// Not its number, which can change when SDL starts again for the game
	g_hasScreen = SDL_GetDisplayBounds(SDL_GetDisplayForWindow(window), &bounds);
	if (g_hasScreen)
		g_screen = { bounds.x + bounds.w / 2, bounds.y + bounds.h / 2 };
}

SDL_DisplayID rememberedScreen() {
	return g_hasScreen ? SDL_GetDisplayForPoint(&g_screen) : 0;
}

}
