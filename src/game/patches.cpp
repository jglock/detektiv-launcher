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

// Optional comforts, done by replacing single handlers of the game.
//
// Several questions during one visit, TKKG 1: after a question the game switches off
// the person until the next visit. Some answers lead back to the scene (label
// "0"), others end on a frame that only lets the player leave, and at Sauerlich's
// house the door closes. With the option every answer leads back to the scene and
// the person can be clicked again. Which questions come next, the story events and
// the counters of the visits stay in the hands of the game.
//
// The option can change during the game. Scripts that stay loaded therefore ask
// gMehrFragenAn and do what the original does while it is 0. The doors are
// loaded with every visit.
//
// gMehrFragen: 1 = question asked, 2 = answer finished

#include "game/games.h"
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
	"  global gAktPersObj, gMehrFragen, gMehrFragenAn\r" \
	"  if gMehrFragenAn = 1 then\r" \
	"    set gMehrFragen to 1\r" \
	"  end if\r" \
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
		"  global gT, gMehrFragen, gMehrFragenAn\r"
		"  checkRoll(gT)\r"
		"  if (gMehrFragenAn = 1) and (gMehrFragen = 2) then\r"
		"    set gMehrFragen to 0\r"
		"    go(\"0\")\r"
		"  else\r"
		"    go(the frame)\r"
		"  end if\r"
		"end\r" },
	// Waiting in a scene with a person to ask
	{ "Cursor.Cxt", Director::kScoreScript, 52,
		"on exitFrame\r"
		"  global gT, gAktPersObj, GAktSzObj, gMehrFragen, gMehrFragenAn\r"
		"  checkRoll(gT)\r"
		"  checkQRoll(gAktPersObj)\r"
		"  if gMehrFragenAn = 1 then\r"
		"    set gMehrFragen to 0\r"
		"    set figur to the mFigurKanal of GAktSzObj\r"
		"    if (the puppet of sprite 40 = 0) and (the cursor of sprite figur = 0) then\r"
		"      cur(gT, figur, \"Finger\")\r"
		"    end if\r"
		"  end if\r"
		"  go(the frame)\r"
		"end\r" },
	// Sports and More: the jackets stay clickable after a question
	{ "HME.Dxr", Director::kParentScript, 90,
		"property mJackenKanal\r"
		"on figurKlick me\r"
		"  global gT, gAktPersObj, gMehrFragenAn\r"
		"  if gMehrFragenAn <> 1 then\r"
		"    curAus(gT, mJackenKanal)\r"
		"  end if\r"
		"  setQ(gAktPersObj)\r"
		"end\r" }
};

const Patch kDoors[] = {
	{ "Sz19g1.Dxr", Director::kScoreScript, 94, DOOR(18) },
	{ "Sz19k1.Dxr", Director::kScoreScript, 84, DOOR(22) },
	{ "Sz19t1.Dxr", Director::kScoreScript, 85, DOOR(19) },
	{ "Sz19w1.Dxr", Director::kScoreScript, 84, DOOR(21) },
	{ "Sz19k2.Dxr", Director::kScoreScript, 82, DOOR(22) },
	{ "Sz19t2.Dxr", Director::kScoreScript, 91, DOOR(19) },
	{ "Sz19w2.Dxr", Director::kScoreScript, 6, DOOR(19) },
	{ "Sz19w2.Dxr", Director::kScoreScript, 87, DOOR(19) }
};

// TKKG 2 to 4: the click on a person, the beginning of a conversation and the frames that
// wait for the player. live.cpp does the rest.
#define CLICK "property mHotAus\r" \
	"on mouseUp me\r" \
	"  global gaktPersObj, gMehrFigur\r" \
	"  set gMehrFigur to 5 * (the spriteNum of me = 5)\r" \
	"  doHotspot(gaktPersObj, the spriteNum of me, mHotAus)\r" \
	"end\r"
#define TALK "on prepareFrame me\r" \
	"  global gHME, gMehrFigur, gMehrFragen, gMehrFragenAn\r" \
	"  makePassiv(gHME)\r" \
	"  preLoad(marker(1) - 1)\r" \
	"  if (gMehrFragenAn = 1) and (gMehrFigur > 0) then\r" \
	"    set gMehrFragen to 2\r" \
	"  end if\r" \
	"end\r"
#define WAIT "on exitFrame me\r" \
	"  global gHME, gMehrFragen\r" \
	"  checkRoll(gHME)\r" \
	"  if gMehrFragen = 2 then\r" \
	"    set gMehrFragen to 3\r" \
	"  end if\r" \
	"  go(the frame)\r" \
	"end\r"

const Patch kQuestions2[] = {
	{ "Cursor.Cxt", Director::kScoreScript, 42, CLICK },
	{ "Cursor.Cxt", Director::kScoreScript, 46, TALK },
	{ "Cursor.Cxt", Director::kScoreScript, 40, WAIT },
	// The questions open, sometimes without a click. At the kiosk a click on channel 10 leads to them.
	{ "Cursor.Cxt", Director::kParentScript, 61,
		"property mQKanal1, mQKanal2, mQBitmap1, mQBitmap2, mAbfangKanal, mQ1Loc, mQ2Loc, mQ2, mAktQ, mQPrefix\r"
		"on personKlick me\r"
		"  global gTrenn, gSprache, gPhase, gPerson, gPlace, gMehrFigur\r"
		"  set gMehrFigur to 5 + 5 * (gPlace = \"15\")\r"
		"  if the number of chars in string(mQ2) = 1 then\r"
		"    set mQPrefix to the pathName & \"Sz\" & gPlace & \"_TON\" & gTrenn & gSprache & gPlace & gPerson & gPhase & \"q\"\r"
		"    pup([mAbfangKanal, mQKanal1, mQKanal2], 1)\r"
		"    set the loc of sprite mQKanal1 to mQ1Loc\r"
		"    set the loc of sprite mQKanal2 to mQ2Loc\r"
		"    spriteBox(mAbfangKanal, 0, 0, 640, 480)\r"
		"    set the ink of sprite mAbfangKanal to 0\r"
		"    set the cursor of sprite mAbfangKanal to -1\r"
		"    set the member of sprite mQKanal1 to member mQBitmap1\r"
		"    set the member of sprite mQKanal2 to member mQBitmap2\r"
		"    cur([mQKanal1, mQKanal2], \"Note\")\r"
		"  else\r"
		"    set mAktQ to mQ2\r"
		"    go(string(mAktQ))\r"
		"  end if\r"
		"end\r" }
};

const Patch kQuestions3[] = { // and TKKG 4
	{ "Cursor.Cxt", Director::kScoreScript, 52, CLICK },
	{ "Cursor.Cxt", Director::kScoreScript, 56, TALK },
	{ "Cursor.Cxt", Director::kScoreScript, 50, WAIT }
};

// TKKG 5 to 9 have an object for the two questions of a visit
const Patch kQuestions5[] = {
	{ "Global.Cxt", Director::kScoreScript, 13,
		"property mSymbol\r"
		"on mouseUp\r"
		"  global gSzeneObj, gMehrKlick\r"
		"  set gMehrKlick to mSymbol\r"
		"  mymouseup(gSzeneObj, mSymbol)\r"
		"end\r" },
	// Every frame that waits for the player asks this object about the bar at the bottom
	{ "Global.Cxt", Director::kParentScript, 147,
		"property mErsterKanal, mKisteAktiv, mKisteKanal, mPersonKanal, mLeisteKanal, mKisteOffen, mAktiveElementeListe, mPerson\r"
		"global gAktPerson, gSzeneObj, gKisteObj, gMehrFragen\r"
		"on new me, ersterKanal, kiste, aktiveElemente, person\r"
		"  set mErsterKanal to ersterKanal\r"
		"  set mPersonKanal to mErsterKanal\r"
		"  set mKisteKanal to mErsterKanal + 1\r"
		"  set mKisteAktiv to kiste\r"
		"  set mKisteOffen to 0\r"
		"  set mAktiveElementeListe to aktiveElemente\r"
		"  set mPerson to person\r"
		"  return me\r"
		"end\r"
		"on myMouseEnter me\r"
		"  wartet(me)\r"
		"  einblenden(me)\r"
		"end\r"
		"on myMouseLeave me\r"
		"  wartet(me)\r"
		"  if rollOver(mPersonKanal) = 0 then\r"
		"    ausblenden(me)\r"
		"  end if\r"
		"end\r"
		"on einblenden me\r"
		"  if mKisteOffen then\r"
		"    set the member of sprite mPersonKanal to member \"KS_leiste\"\r"
		"    set the loc of sprite mPersonKanal to point(320, 240)\r"
		"    set the ink of sprite mPersonKanal to 8\r"
		"    set the cursor of sprite mPersonKanal to -1\r"
		"  else\r"
		"    if mPerson then\r"
		"      set zurueckPerson to member (\"Icon_\" & gAktPerson)\r"
		"    else\r"
		"      set zurueckPerson to member \"dummy\"\r"
		"    end if\r"
		"    set the member of sprite mPersonKanal to zurueckPerson\r"
		"    set the loc of sprite mPersonKanal to point(320, 476)\r"
		"    set the ink of sprite mPersonKanal to 8\r"
		"    set the cursor of sprite mPersonKanal to [member \"Finger\", member \"FingerM\"]\r"
		"  end if\r"
		"  if mKisteAktiv then\r"
		"    set the member of sprite mKisteKanal to member \"KS_kiste\"\r"
		"    set the loc of sprite mKisteKanal to point(320, 240)\r"
		"    set the ink of sprite mKisteKanal to 8\r"
		"    if the mHotspotsAktiv of gSzeneObj then\r"
		"      set the cursor of sprite mKisteKanal to [member \"Finger\", member \"FingerM\"]\r"
		"    else\r"
		"      set the cursor of sprite mKisteKanal to 0\r"
		"    end if\r"
		"  end if\r"
		"end\r"
		"on ausblenden me\r"
		"  puppetSprite(mPersonKanal, 0)\r"
		"  puppetSprite(mKisteKanal, 0)\r"
		"  schliesseKiste(gKisteObj, me)\r"
		"  set mKisteOffen to 0\r"
		"end\r"
		"on istAktiv me, symb\r"
		"  if getOne(mAktiveElementeListe, symb) > 0 then\r"
		"    return 1\r"
		"  else\r"
		"    return 0\r"
		"  end if\r"
		"end\r"
		"on wartet me\r"
		"  if gMehrFragen = 2 then\r"
		"    set gMehrFragen to 3\r"
		"  end if\r"
		"end\r" },
	{ "Global.Cxt", Director::kParentScript, 143,
		"property mSoundfile1, mSoundfile2, mKanal1, mKanal2, mPlayDone1, mPlayDone2, mNoteCursor\r"
		"on new me, dateiname1, dateiname2, kanal1, kanal2\r"
		"  global gMehrProbe, gMehrNeu\r"
		"  set mKanal1 to kanal1\r"
		"  set mKanal2 to kanal2\r"
		"  set mSoundfile1 to tondatei(dateiname1)\r"
		"  set mSoundfile2 to tondatei(dateiname2)\r"
		"  set mPlayDone1 to 0\r"
		"  set mPlayDone2 to 0\r"
		"  set mNoteCursor to [member \"Note\", member \"NoteM\"]\r"
		"  hideQ(me)\r"
		"  if gMehrProbe = 1 then\r"
		"    set gMehrNeu to me\r"
		"    abort\r"
		"  end if\r"
		"  return me\r"
		"end\r"
		"on showQ me\r"
		"  global gSzeneObj, gMehrFigur, gMehrKlick\r"
		"  set gMehrFigur to gMehrKlick\r"
		"  set the visible of sprite mKanal1 to 1\r"
		"  set the visible of sprite mKanal2 to 1\r"
		"  hotspotsAus(gSzeneObj)\r"
		"end\r"
		"on askQ me, Fragenummer, Soundkanal\r"
		"  global gSzeneObj, gMehrFragen, gMehrFragenAn, gMehrBild\r"
		"  if gMehrFragenAn = 1 then\r"
		"    set gMehrFragen to 1\r"
		"    set gMehrBild to the frame\r"
		"  end if\r"
		"  sound stop Soundkanal\r"
		"  set the cursor of sprite mKanal1 to 0\r"
		"  set the cursor of sprite mKanal2 to 0\r"
		"  hotspotsEin(gSzeneObj)\r"
		"  hideQ(me)\r"
		"end\r" }
};

// The language was chosen in the options: goes on as if the player had clicked the flag
#define FLAG(language) { "intro_t.Dxr", Director::kScoreScript, 9, \
	"on exitFrame\r" \
	"  setSprache(#" language ")\r" \
	"end\r" }

const Patch kGerman[] = { FLAG("d") };
const Patch kEnglish[] = { FLAG("e") };

template<uint count>
const char *find(const Patch (&patches)[count], const Common::String &movie, int type, int id) {
	for (const Patch &patch : patches) {
		if (patch.type == type && patch.id == id && movie.equalsIgnoreCase(patch.movie))
			return patch.code;
	}
	return nullptr;
}

}

namespace Host {

const char *scriptPatch(const Common::String &movie, int type, int id) {
	// The games have movies with the same names but other scripts
	if (Game::g_running == 2)
		return find(kQuestions2, movie, type, id);
	if (Game::g_running == 3 || Game::g_running == 4)
		return find(kQuestions3, movie, type, id);
	if (Game::g_running != 1)
		return find(kQuestions5, movie, type, id);
	const char *code = find(kMoreQuestions, movie, type, id);
	if (!code && g_options.moreQuestions)
		code = find(kDoors, movie, type, id);
	if (!code && g_options.language)
		code = g_options.language == 'e' ? find(kEnglish, movie, type, id) : find(kGerman, movie, type, id);
	return code;
}

}
