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
#ifndef DETEKTIV_GAME_NOTES_H
#define DETEKTIV_GAME_NOTES_H

#include "common/array.h"
#include "common/str.h"

namespace Game {

/** Something the player can learn from an answer. */
struct Note {
	const char *id;       ///< stays the same for ever, it is in the saved notes
	const char *clips;    ///< the answers that say it: names of the sound files without language and ending; the start is enough
	const char *topic[2]; ///< heading, German and English
	const char *text[2];
};

/** What there is to learn in one game, in the order of the notebook. */
struct NoteTable {
	const Note *notes;
	uint count;
};

// One file for every game (notes-tkkg1.cpp and so on)
extern const NoteTable kNotes1, kNotes2, kNotes3, kNotes4, kNotes5, kNotes6, kNotes7, kNotes8, kNotes9;

/** The notes of the running game. */
const NoteTable &noteTable();

/**
 * Remembers for every player what the answers have revealed. The
 * notes are in notizen.ini beside the saves. They are collected even while the
 * notebook is switched off, so that it is complete when somebody switches it on.
 */
class Notes {
public:
	/** Another player signed in; somebody new starts with an empty notebook. */
	void setPlayer(const Common::String &name, bool isNew);
	void setEnglish(bool english) { _english = english; }
	bool english() const { return _english; }

	/** A sound file starts to play. */
	void heard(const Common::String &file);

	/** What the player knows, in the order of the notebook. */
	Common::Array<const Note *> known() const;
	/** Goes up with every new note. */
	uint news() const { return _news; }

private:
	void load();
	void save() const;

	Common::String _player;
	Common::Array<bool> _known;
	bool _english = false;
	uint _news = 0;
};

extern Notes g_notes;

}

#endif
