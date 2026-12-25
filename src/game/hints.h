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

#ifndef DETEKTIV_GAME_HINTS_H
#define DETEKTIV_GAME_HINTS_H

#include "common/ustr.h"

namespace Game {

/** Help for the next step of the story, German and English. */
struct Hint {
	const char *id;
	const char *nudge[2];     ///< points into the right direction
	const char *solution[2];  ///< says what has to be done
};

/** Whether there are hints for the running game. */
bool hasHints();
/** The hint that fits what the player of TKKG 1 has done so far and where he is. */
const Hint &currentHint();

/** For tests: all hints. */
extern const Hint kHints[];
extern const uint kHintCount;

}

#endif
