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

#ifndef DETEKTIV_GAME_LIVE_H
#define DETEKTIV_GAME_LIVE_H

namespace Director {
class Movie;
}

namespace Game {

// What can change while a game is running

/** The language of the game: 'd' or 'e', also if a change still has to wait. */
char language();

/**
 * Changes the language. The story does not depend on it, so nothing gets lost.
 * What is being said ends in the old language. Two scenes compare what the
 * player does with texts in one language; there the change waits for the end of
 * the visit. TKKG 2 changes only on its map, where it has flags for that too.
 */
void setLanguage(char language);

/** Called for every frame: passes on the options to the scripts of the game. */
void updateOptions(Director::Movie *movie);

}

#endif
