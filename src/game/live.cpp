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

#include "game/live.h"

#include "game/games.h"
#include "game/notes.h"
#include "host/options.h"

#include "common/debug.h"
#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-object.h"
#include "director/movie.h"
#include "director/score.h"

namespace Game {

static char g_waiting = 0;   ///< language that has to wait, or 0

static Director::DatumHash &globals() {
	return Director::g_lingo->_globalvars;
}

// The names of the sound files: Sz03_TON\d03g1. Every person and place keeps the
// beginning of its names for the whole part of the story.
static bool translate(Common::String &text, char language) {
	const size_t place = text.find("_TON");
	if (place == Common::String::npos || place + 5 >= text.size())
		return false;
	const char now = text[place + 5];
	if ((now != 'd' && now != 'e') || now == language)
		return false;
	text.setChar(language, place + 5);
	return true;
}

static void translate(const Director::Datum &value, char language, Common::Array<void *> &seen) {
	switch (value.type) {
	case Director::ARRAY:
	case Director::PARRAY:
	case Director::OBJECT: {
		void *const address = value.type == Director::OBJECT ? (void *)value.u.obj : value.type == Director::ARRAY ? (void *)value.u.farr : (void *)value.u.parr;
		for (void *known : seen) {
			if (known == address)
				return;
		}
		seen.push_back(address);
		break;
	}
	default:
		return;
	}
	if (value.type == Director::ARRAY) {
		for (const Director::Datum &item : value.u.farr->arr)
			translate(item, language, seen);
	} else if (value.type == Director::PARRAY) {
		for (const Director::PCell &cell : value.u.parr->arr)
			translate(cell.v, language, seen);
	} else if (value.u.obj->getObjType() == Director::kScriptObj && !value.u.obj->isDisposed()) {
		Director::AbstractObject *object = value.u.obj;
		for (uint i = 1; i <= object->getPropCount(); i++) {
			const Common::String name = object->getPropAt(i);
			const Director::Datum property = object->getProp(name);
			if (property.type == Director::STRING) {
				Common::String text = *property.u.s;
				if (translate(text, language))
					object->setProp(name, Director::Datum(text));
			} else {
				translate(property, language, seen);
			}
		}
	}
}

static void runLingo(const Common::String &code) {
	Director::ScriptContext *context = Director::g_lingo->_compiler->compileAnonymous(Common::U32String(code));
	if (!context || !context->_eventHandlers.contains(Director::kEventGeneric))
		return;
	Director::LC::call(context->_eventHandlers[Director::kEventGeneric], 0, false);
	Director::g_lingo->execute();
}

static void change(char language) {
	g_waiting = 0;
	Director::Datum symbol = Common::String(language);
	symbol.type = Director::SYMBOL;
	globals()["gSprache"] = symbol;
	if (g_running == 2) {
		runLingo("setFlagge(gHME)"); // like a click on the flag, but the sentence goes on
		g_notes.setEnglish(language == 'e');
		debug("Language: %c", language);
		return;
	}
	Common::Array<void *> seen;
	for (auto &global : globals())
		translate(global._value, language, seen);
	// The disc with the secret writing has one field per letter; the scene makes a new one
	if (globals().contains("gScheibe"))
		globals()["gScheibe"] = Director::Datum(0);
	g_notes.setEnglish(language == 'e');
	debug("Language: %c", language);
}

static bool mustWait(const Common::String &movie) {
	if (g_running == 2)
		return !movie.equalsIgnoreCase("Hme.Dxr") || !globals().contains("gHME") || globals()["gHME"].type != Director::OBJECT;
	return movie.equalsIgnoreCase("Sz28e3.Dxr")   // the secret writing
	    || movie.equalsIgnoreCase("Sz22g2.Dxr");  // the lists in the computer
}

char language() {
	if (g_waiting)
		return g_waiting;
	return Director::g_lingo && globals().contains("gSprache") && globals()["gSprache"].asString().equalsIgnoreCase("e") ? 'e' : 'd';
}

void setLanguage(char language) {
	if (!Director::g_lingo || !Director::g_director || !Director::g_director->getCurrentMovie() || language == Game::language())
		return;
	if (g_waiting)
		g_waiting = 0; // back to the language that is still in use
	else if (g_running == 2 || mustWait(Director::g_director->getCurrentMovie()->getMacName()))
		g_waiting = language;
	else
		change(language);
}

// TKKG 8: who leaves the wall with the three slots while a coin hangs on the mouse loses it,
// and without all three the game can not go on. The coins go back into the box.
static void returnCoins(Director::Movie *movie) {
	static Common::String last;
	const Common::String &name = movie->getMacName();
	if (name.equalsIgnoreCase(last))
		return;
	const bool left = last.hasPrefixIgnoreCase("Sz35");
	last = name;
	if (!left || !globals().contains("gKisteObj"))
		return;
	const int coins[][2] = { { 21, 1 }, { 7, 2 }, { 14, 3 } }; // clue, coin
	for (const auto &coin : coins)
		runLingo(Common::String::format("if (checkClou(gLevelObj, %d) = 1) and (checkClou(gLevelObj, 22) = 0) and (checkitem(gKisteObj, #Coin%d) = 0) then addItem(gKisteObj, #Coin%d)", coin[0], coin[1], coin[1]));
}

void updateOptions(Director::Movie *movie) {
	if (g_running == 8)
		returnCoins(movie);
	static bool moreQuestions = false;
	if (g_waiting && !mustWait(movie->getMacName()))
		change(g_waiting);
	if (g_running != 1) {
		// The language was chosen in the options: goes on as if the player had clicked the flag
		if (g_running >= 7) { // these want a capital letter as text and have a language before the choice
			if (Host::g_options.language && movie->getMacName().equalsIgnoreCase("Intro_t.Dxr") && globals().contains("gLevelObj") && movie->getScore()->getCurrentFrameNum() < 15)
				runLingo(Common::String::format("setSprache(\"%c\")", toupper(Host::g_options.language)));
			return;
		}
		if (Host::g_options.language && movie->getMacName().equalsIgnoreCase("Intro_t.Dxr") && (globals().contains("gLevel") || globals().contains("gLevelObj"))
				&& (!globals().contains("gSprache") || globals()["gSprache"].type != Director::SYMBOL))
			runLingo(Common::String::format("setSprache(#%c)", Host::g_options.language));
		return;
	}
	const bool wanted = Host::g_options.moreQuestions;
	if (wanted == moreQuestions && globals().contains("gMehrFragenAn"))
		return;
	moreQuestions = wanted;
	globals()["gMehrFragenAn"] = Director::Datum(wanted ? 1 : 0);
	globals()["gMehrFragen"] = Director::Datum(0);
}

}
