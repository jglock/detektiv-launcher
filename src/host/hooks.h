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

#ifndef TKKG_HOST_HOOKS_H
#define TKKG_HOST_HOOKS_H

// The few places where the Director engine reports to the host program.
// Everything here is cheap and does nothing in normal play.

#include "common/scummsys.h"
#include "common/str.h"

namespace Director {
class Movie;
}

namespace Host {

/** A new frame of a movie is about to be processed. */
void onFrame(Director::Movie *movie, int frame);

/** Notices who signs in to TKKG 1, for the notebook. */
void followPlayer(Director::Movie *movie);

/** Lingo plays a sound file, for example an answer. */
void onSoundFile(const Common::String &file);

/** Lingo drew a random number. */
void onRandom(int max, int result);

/** Lingo executed "nothing", usually inside a loop that waits for something. */
void onIdle();

/** New handlers for a script of the game, or nullptr to leave it as it is. */
const char *scriptPatch(const Common::String &movie, int type, int id);

/** Whether anybody looks at the picture. */
bool wantsPicture();

/** Whether the player may leave although the game asks not to be interrupted. */
bool mayQuitAnytime();

}

#endif
