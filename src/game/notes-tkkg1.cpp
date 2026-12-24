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
#include "game/notes.h"

#include "common/util.h"

namespace Game {

// What the answers reveal, in the order of the notebook. The texts are our own
// short summaries, not the words of the game.
const Note kNotes[] = {
	{ "platzhalter", "03t1ra", { "Kiosk", "Kiosk" }, { "Platzhalter", "Placeholder" } }
};

const uint kNoteCount = ARRAYSIZE(kNotes);

}
