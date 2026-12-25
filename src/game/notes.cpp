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

#include "game/games.h"
#include "host/hooks.h"
#include "host/options.h"

#include "common/debug.h"
#include "common/formats/ini-file.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/textconsole.h"
#include "common/tokenizer.h"

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/movie.h"

namespace Game {

Notes g_notes;

static Common::Path notesFile() {
	return Common::Path(Host::g_options.dataPath, Common::Path::kNativeSeparator).appendComponent("notizen.ini");
}

// Names may contain characters that an INI file does not take
static Common::String sectionName(const Common::String &player) {
	Common::String result = "spieler-";
	for (uint i = 0; i < player.size(); i++)
		result += Common::String::format("%02x", (byte)player[i]);
	return result;
}

static void loadFile(Common::INIFile &ini) {
	const Common::FSNode file(notesFile());
	if (!file.exists())
		return;
	Common::ScopedPtr<Common::SeekableReadStream> stream(file.createReadStream());
	if (stream)
		ini.loadFromStream(*stream);
}

void Notes::load() {
	_known.clear();
	_known.resize(kNoteCount);
	for (uint i = 0; i < kNoteCount; i++)
		_known[i] = false;
	Common::INIFile ini;
	loadFile(ini);
	Common::String ids;
	if (!ini.getKey("notizen", sectionName(_player), ids))
		return;
	Common::StringTokenizer list(ids, " ");
	while (!list.empty()) {
		const Common::String id = list.nextToken();
		for (uint i = 0; i < kNoteCount; i++) {
			if (id == kNotes[i].id)
				_known[i] = true;
		}
	}
}

void Notes::save() const {
	Common::INIFile ini;
	loadFile(ini);
	Common::String ids;
	for (uint i = 0; i < kNoteCount; i++) {
		if (_known[i])
			ids += (ids.empty() ? "" : " ") + Common::String(kNotes[i].id);
	}
	ini.setKey("notizen", sectionName(_player), ids);
	if (!ini.saveToFile(notesFile()))
		warning("Cannot save the notes");
}

void Notes::setPlayer(const Common::String &name, bool isNew) {
	_player = name;
	load();
	if (isNew) {
		for (uint i = 0; i < kNoteCount; i++)
			_known[i] = false;
		save();
	}
}

void Notes::heard(const Common::String &file) {
	if (_player.empty())
		return;
	// Sz03_TON\d03g1raa.AIF: the letter in front is the language
	uint start = file.size();
	while (start > 0 && file[start - 1] != '\\' && file[start - 1] != '/' && file[start - 1] != ':')
		start--;
	if (start + 1 >= file.size())
		return;
	Common::String clip = file.substr(start + 1);
	clip.toLowercase();
	bool found = false;
	for (uint i = 0; i < kNoteCount; i++) {
		if (_known[i])
			continue;
		Common::StringTokenizer clips(kNotes[i].clips, " ");
		while (!clips.empty()) {
			if (clip.hasPrefix(clips.nextToken())) {
				_known[i] = found = true;
				debug("Note: %s", kNotes[i].id);
				break;
			}
		}
	}
	if (found) {
		_news++;
		save();
	}
}

Common::Array<const Note *> Notes::known() const {
	Common::Array<const Note *> result;
	for (uint i = 0; i < _known.size(); i++) {
		if (_known[i])
			result.push_back(&kNotes[i]);
	}
	return result;
}

}

namespace Host {

void onSoundFile(const Common::String &file) {
	if (!g_options.testScript.empty())
		debug("TKKGTON %s", file.c_str());
	Game::g_notes.heard(file);
}

// The identity card asks for the name, the next movie belongs to that player
void followPlayer(Director::Movie *movie) {
	static Common::String last;
	const Common::String name = movie->getMacName();
	if (name == last)
		return;
	const bool signedIn = last.equalsIgnoreCase("ausweis.Dxr");
	last = name;
	Director::DatumHash &globals = Director::g_lingo->_globalvars;
	Game::g_notes.setEnglish(globals.contains("gSprache") && globals.getVal("gSprache").asString().equalsIgnoreCase("e"));
	if (Game::g_running != 1 || !signedIn || !globals.contains("gMember") || !globals.contains("gLevel"))
		return;
	Director::Datum level = globals.getVal("gLevel");
	const bool isNew = level.type == Director::OBJECT && level.u.obj->hasProp("mNewMember") && level.u.obj->getProp("mNewMember").asInt() == 1;
	Game::g_notes.setPlayer(globals.getVal("gMember").asString(), isNew);
}

}
