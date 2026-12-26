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
/** The hint that fits what the player has done so far and where he is. */
const Hint &currentHint();

/** One step of TKKG 2 to 9. The hint of the first step that applies is shown. */
struct Step {
	Hint hint;
	bool (*applies)();
};

struct StepTable {
	const Step *steps;
	uint count;
};

// One file for every game (hints-tkkg2.cpp and so on)
extern const StepTable kSteps2, kSteps3, kSteps4, kSteps5, kSteps6, kSteps7, kSteps8, kSteps9;

// What the steps can ask for
/** Whether the current movie begins with this name. */
bool inMovie(const char *name);
/** The part of the story: 1, 2 or 3. TKKG 5 has 1 twice, the second one is 1 with isLevel("1b"). */
int phase();
bool isLevel(const char *level);
/** Who is on the way: t, k, w or g. */
char person();
/** TKKG 2 to 4: whether an event is in the list of the game (mLevel1 and mLevel2, or mLevel). */
bool happened(const char *event);
/** TKKG 5 to 9: whether a clue is in the list of the game; some have a name like x24. */
bool clue(int number);
bool clue(const char *name);
/** Whether something is in the box. */
bool inBox(const char *thing);

}

#endif
