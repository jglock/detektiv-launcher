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

#ifndef TKKG_HOST_WINDOWSIZE_H
#define TKKG_HOST_WINDOWSIZE_H

#include <SDL3/SDL_video.h>

#include "common/array.h"
#include "common/str.h"

namespace Host {

// Values of Options::windowSize besides a height in pixels
enum {
	kSizeAutomatic = 0,
	kSizeLargest = -1
};

/** The sizes a window can have on one screen. */
class WindowSizes {
public:
	/** With 0 the main screen. */
	explicit WindowSizes(SDL_DisplayID display);

	/** The next larger or smaller choice, or the same one at the end of the list. */
	int next(int choice, int step) const;
	/** Such as "Automatisch (1280 x 960)". */
	Common::String describe(int choice, bool wide) const;
	/** Such as "1920 x 1080". */
	Common::String screen() const;
	/** Where the window belongs without its frame: in the middle of the screen, in the units of SDL. */
	SDL_Rect place(int choice, bool wide) const;
	/** Moves a window so far that it is on the screen with its title bar. */
	void keepInside(SDL_Rect &window) const;

private:
	/** Height in pixels of the choice on this screen. */
	int height(int choice) const;
	int width(int height, bool wide) const;
	uint find(int choice) const;

	SDL_Rect _desktop;          ///< without the taskbar, in the units of SDL
	int _title = 0;             ///< room for the title bar, in the units of SDL
	float _density = 1;         ///< pixels for each unit of SDL
	int _screenWidth = 0, _screenHeight = 0; ///< in pixels
	int _largest = 0;           ///< largest height that fits, in pixels
	Common::Array<int> _choices;
};

/** Remembers the screen of the launcher, so that the game opens on the same one. */
void rememberScreen(SDL_Window *window);
/** The remembered screen, or 0. */
SDL_DisplayID rememberedScreen();

}

#endif
