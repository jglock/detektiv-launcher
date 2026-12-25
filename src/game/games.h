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

#ifndef TKKG_GAME_GAMES_H
#define TKKG_GAME_GAMES_H

#include "common/str.h"

namespace Director {
struct DirectorGameDescription;
}

namespace Game {

/** The number of the TKKG game on the disc that open() has found, 0 if there is none. */
extern int g_running;

/** Finds out which supported game lies in the folder; nullptr if none does. */
const Director::DirectorGameDescription *identify(const Common::String &path);

enum Status {
	kPlayable,
	kNothingChosen,
	kNotFound,        ///< the file or folder does not exist
	kNoDiscImage,     ///< a file that is no readable CD image
	kIncomplete,      ///< a CD image that ends too early
	kNoGame,          ///< a disc or folder without a supported TKKG game
	kUnknownVersion   ///< a TKKG game, but not in a version that was tested
};

static const int kGameCount = 2;

/** The name of a game by its number, in German. */
const char *title(int number);

/** Checks a CD image or folder and makes its files available to the game. */
Status open(const Common::String &path);
/** What to tell the player about it, in German. */
const char *describe(Status status);

}

#endif
