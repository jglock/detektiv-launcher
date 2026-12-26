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
	if (g_running >= 5) { // does what a click on the flag does
		runLingo(Common::String::format(g_running == 5 ? "spracheSetzen(gHMObj, #%c)" : "spracheSetzen(gHMObj, \"%c\")", g_running == 5 ? language : toupper(language)));
		g_notes.setEnglish(language == 'e');
		debug("Language: %c", language);
		return;
	}
	Director::Datum symbol = Common::String(language);
	symbol.type = Director::SYMBOL;
	globals()["gSprache"] = symbol;
	if (g_running >= 2) {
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

// Whether the map of TKKG 5 to 9 knows all the pictures that belong to a language
static bool mapReady() {
	if (!globals().contains("gHMObj") || globals()["gHMObj"].type != Director::OBJECT)
		return false;
	const Director::Datum scene = globals()["gHMObj"].u.obj->getProp("ancestor");
	if (scene.type != Director::OBJECT || !scene.u.obj->hasProp("mHotspotsListe"))
		return false;
	const Director::Datum places = scene.u.obj->getProp("mHotspotsListe");
	if (places.type != Director::PARRAY)
		return false;
	int found = 0;
	for (const char *name : { "deutsch", "englisch", "dialog", "ja", "nein" }) {
		for (const Director::PCell &cell : places.u.parr->arr)
			found += cell.p.asString().equalsIgnoreCase(name);
	}
	return found >= 5;
}

static bool mustWait(const Common::String &movie) {
	if (g_running >= 5)
		return !movie.equalsIgnoreCase("Hme.Dxr") || !mapReady();
	if (g_running >= 2)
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
	else if (g_running >= 2 || mustWait(Director::g_director->getCurrentMovie()->getMacName()))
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

// Several questions during one visit, TKKG 2 to 9. The scripts (patches.cpp) say in
// gMehrFragen how far it is: 1 = question asked, 2 = answer goes on, 3 = the scene waits again.

/** Runs the code while the lists of TKKG 5 to 9 stay as they are. */
static void rehearse(const Common::String &code) {
	Director::Datum *kept[] = { &globals()["gLevelObj"], &globals()["gTrackerObj"], &globals()["gKisteObj"] };
	const char *const lists[] = { "mClousliste", "mTrackListe", "mGegenstandListe" };
	Director::Datum before[ARRAYSIZE(lists)];
	Director::Datum objects[ARRAYSIZE(lists)];
	for (uint i = 0; i < ARRAYSIZE(lists); i++) {
		objects[i] = *kept[i];
		if (objects[i].type == Director::OBJECT && objects[i].u.obj->hasProp(lists[i]))
			before[i] = objects[i].u.obj->getProp(lists[i]).clone();
	}
	const Director::Datum person = globals()["gAktPerson"];
	runLingo(code);
	globals()["gAktPerson"] = person;
	for (uint i = 0; i < ARRAYSIZE(lists); i++) {
		if (before[i].type == Director::ARRAY || before[i].type == Director::PARRAY)
			objects[i].u.obj->setProp(lists[i], before[i]);
	}
}

static void askAgain() {
	if (g_running == 2) {
		// Whom the story has sent away is no longer in mHotList
		runLingo("set aktion to getaProp(the mHotList of gAktPersObj, gMehrFigur)\r"
			"if not voidp(aktion) then\r"
			"if voidp(getaProp(the mAktHotList of gAktPersObj, gMehrFigur)) then addProp(the mAktHotList of gAktPersObj, gMehrFigur, aktion)\r"
			"sendSprite(gMehrFigur, #isHot)\r"
			"end if");
		return;
	}
	if (g_running <= 4) {
		runLingo("set stelle to getPos(the mHotList of gAktPersObj, gMehrFigur)\r"
			"if stelle > 0 then\r"
			"if getPos(the mAktHotList of gAktPersObj, gMehrFigur) = 0 then addProp(the mAktHotList of gAktPersObj, getPropAt(the mHotList of gAktPersObj, stelle), gMehrFigur)\r"
			"sendSprite(gMehrFigur, #isHot)\r"
			"end if");
		return;
	}
	// The scene chooses the two questions when it opens. It does so once more, but
	// only up to the questions: new() of the questions leaves with "abort" (patches.cpp).
	globals()["gMehrProbe"] = Director::Datum(1);
	globals()["gMehrNeu"] = Director::Datum(0);
	rehearse("prepareSzene(new(script (\"szene\" & getNummer(gSzeneObj) & \"_obj\")))");
	globals()["gMehrProbe"] = Director::Datum(0);
	if (globals()["gMehrNeu"].type == Director::OBJECT)
		// Berta may have closed the door of the villa again, then the player can ring once more
		runLingo("set the mFragenObj of gSzeneObj to gMehrNeu\r"
			"set orte to the mHotspotsListe of gSzeneObj\r"
			"if not voidp(getaProp(orte, gMehrFigur)) then\r"
			"setHot(gSzeneObj, gMehrFigur)\r"
			"else if not voidp(getaProp(orte, #Tur)) then\r"
			"setHot(gSzeneObj, #Tur)\r"
			"setHotspot(gHotspotTrackerObj, gMehrFigur, 1)\r"
			"end if");
	// TKKG 6: Schönbier would only answer Gaby's next question during the next visit
	const Director::Datum scene = globals()["gSzeneObj"];
	if (g_running == 6 && scene.type == Director::OBJECT && scene.u.obj->hasProp("mFrageA1Gestellt"))
		scene.u.obj->setProp("mFrageA1Gestellt", Director::Datum(0));
	debug("Another question: %s", globals()["gMehrFigur"].asString().c_str());
}

static void followQuestions(Director::Movie *movie) {
	static Common::String last;
	const Common::String &name = movie->getMacName();
	if (!name.equalsIgnoreCase(last)) {
		last = name;
		globals()["gMehrFragen"] = Director::Datum(0);
	}
	const int stage = globals()["gMehrFragen"].asInt();
	if (stage == 1 && movie->getScore()->getCurrentFrameNum() != (uint)globals()["gMehrBild"].asInt()) {
		globals()["gMehrFragen"] = Director::Datum(2);
	} else if (stage == 3) {
		globals()["gMehrFragen"] = Director::Datum(0);
		askAgain();
	}
}

void updateOptions(Director::Movie *movie) {
	if (g_running == 8)
		returnCoins(movie);
	static bool moreQuestions = false;
	if (g_waiting && !mustWait(movie->getMacName()))
		change(g_waiting);
	const bool wanted = Host::g_options.moreQuestions;
	if (g_running != 1) {
		if (wanted != moreQuestions || !globals().contains("gMehrFragenAn")) {
			moreQuestions = wanted;
			globals()["gMehrFragenAn"] = Director::Datum(wanted ? 1 : 0);
			globals()["gMehrFragen"] = Director::Datum(0);
		}
		if (wanted)
			followQuestions(movie);
		// The language was chosen in the options: goes on as if the player had clicked the flag
		if (g_running >= 6) { // these want a capital letter as text and have a language before the choice
			if (Host::g_options.language && movie->getMacName().equalsIgnoreCase("Intro_t.Dxr") && globals().contains("gLevelObj") && movie->getScore()->getCurrentFrameNum() < 15)
				runLingo(Common::String::format("setSprache(\"%c\")", toupper(Host::g_options.language)));
			return;
		}
		if (Host::g_options.language && movie->getMacName().equalsIgnoreCase("Intro_t.Dxr") && (globals().contains("gLevel") || globals().contains("gLevelObj"))
				&& (!globals().contains("gSprache") || globals()["gSprache"].type != Director::SYMBOL))
			runLingo(Common::String::format("setSprache(#%c)", Host::g_options.language));
		return;
	}
	if (wanted == moreQuestions && globals().contains("gMehrFragenAn"))
		return;
	moreQuestions = wanted;
	globals()["gMehrFragenAn"] = Director::Datum(wanted ? 1 : 0);
	globals()["gMehrFragen"] = Director::Datum(0);
}

}
