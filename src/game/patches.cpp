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

// Optional comforts for TKKG 1, done by replacing single handlers of the game.
//
// Several questions during one visit: after a question the game switches off
// the person until the next visit. Some answers lead back to the scene (label
// "0"), others end on a frame that only lets the player leave, and at Sauerlich's
// house the door closes. With the option every answer leads back to the scene and
// the person can be clicked again. Which questions come next, the story events and
// the counters of the visits stay in the hands of the game.
//
// gMehrFragen: 1 = question asked, 2 = answer finished

#include "host/hooks.h"
#include "host/options.h"

#include "common/array.h"
#include "common/hashmap.h"
#include "director/types.h"

namespace {

struct Patch {
	const char *movie;
	Director::ScriptType type;
	int id;
	const char *code;
};

// A click on one of the question marks
#define ASK "on mouseUp\r" \
	"  global gAktPersObj, gMehrFragen\r" \
	"  set gMehrFragen to 1\r" \
	"  askQ(gAktPersObj)\r" \
	"end\r"

// The end of an answer at the door: back to the frame of the open door that waits for a click
#define DOOR(frame) "on exitFrame\r" \
	"  global gT, gMehrFragen\r" \
	"  set gMehrFragen to 0\r" \
	"  makeAktiv(gT)\r" \
	"  go(label(\"0\") + " #frame ")\r" \
	"end\r"

const Patch kMoreQuestions[] = {
	{ "Cursor.Cxt", Director::kCastScript, 30, ASK },
	{ "Cursor.Cxt", Director::kCastScript, 31, ASK },
	{ "Cursor.Cxt", Director::kCastScript, 32, ASK },
	{ "Cursor.Cxt", Director::kCastScript, 33, ASK },
	// A place opens
	{ "Cursor.Cxt", Director::kScoreScript, 56,
		"on exitFrame\r"
		"  global GAktSzObj, gMehrFragen\r"
		"  set gMehrFragen to 0\r"
		"  setSzene(GAktSzObj)\r"
		"end\r" },
	// Somebody finished talking
	{ "Cursor.Cxt", Director::kScoreScript, 55,
		"on exitFrame\r"
		"  global gT, gMehrFragen\r"
		"  makeAktiv(gT)\r"
		"  if gMehrFragen = 1 then\r"
		"    set gMehrFragen to 2\r"
		"  end if\r"
		"end\r" },
	// Waiting without questions, also the dead end after some answers
	{ "Cursor.Cxt", Director::kScoreScript, 51,
		"on exitFrame\r"
		"  global gT, gMehrFragen\r"
		"  checkRoll(gT)\r"
		"  if gMehrFragen = 2 then\r"
		"    set gMehrFragen to 0\r"
		"    go(\"0\")\r"
		"  else\r"
		"    go(the frame)\r"
		"  end if\r"
		"end\r" },
	// Waiting in a scene with a person to ask
	{ "Cursor.Cxt", Director::kScoreScript, 52,
		"on exitFrame\r"
		"  global gT, gAktPersObj, GAktSzObj, gMehrFragen\r"
		"  checkRoll(gT)\r"
		"  checkQRoll(gAktPersObj)\r"
		"  if gMehrFragen = 2 then\r"
		"    set gMehrFragen to 0\r"
		"  end if\r"
		"  set figur to the mFigurKanal of GAktSzObj\r"
		"  if (the puppet of sprite 40 = 0) and (the cursor of sprite figur = 0) then\r"
		"    cur(gT, figur, \"Finger\")\r"
		"  end if\r"
		"  go(the frame)\r"
		"end\r" },
	// Sports and More: the jackets stay clickable after a question
	{ "HME.Dxr", Director::kParentScript, 90,
		"on figurKlick me\r"
		"  global gAktPersObj\r"
		"  setQ(gAktPersObj)\r"
		"end\r" },
	{ "Sz19g1.Dxr", Director::kScoreScript, 94, DOOR(18) },
	{ "Sz19k1.Dxr", Director::kScoreScript, 84, DOOR(22) },
	{ "Sz19t1.Dxr", Director::kScoreScript, 85, DOOR(19) },
	{ "Sz19w1.Dxr", Director::kScoreScript, 84, DOOR(21) },
	{ "Sz19k2.Dxr", Director::kScoreScript, 82, DOOR(22) },
	{ "Sz19t2.Dxr", Director::kScoreScript, 91, DOOR(19) },
	{ "Sz19w2.Dxr", Director::kScoreScript, 6, DOOR(19) },
	{ "Sz19w2.Dxr", Director::kScoreScript, 87, DOOR(19) }
};

}

namespace Host {

const char *scriptPatch(const Common::String &movie, int type, int id) {
	if (!g_options.moreQuestions)
		return nullptr;
	for (const Patch &patch : kMoreQuestions) {
		if (patch.type == type && patch.id == id && movie.equalsIgnoreCase(patch.movie))
			return patch.code;
	}
	return nullptr;
}

}
