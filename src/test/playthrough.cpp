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

#define FORBIDDEN_SYMBOL_EXCEPTION_getenv

#include "test/playthrough.h"

#include "game/hints.h"
#include "game/live.h"
#include "host/hooks.h"
#include "host/options.h"
#include "host/system.h"

#include "common/debug.h"
#include "common/events.h"
#include "common/file.h"
#include "common/fs.h"
#include "common/tokenizer.h"

#include "graphics/macgui/macwindowmanager.h"
#include "graphics/macgui/macwidget.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/castmember/castmember.h"
#include "director/channel.h"
#include "director/cursor.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-code.h"
#include "director/lingo/lingo-codegen.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-the.h"
#include "director/movie.h"
#include "director/frame.h"
#include "director/score.h"
#include "director/sound.h"
#include "director/sprite.h"
#include "director/window.h"

static bool g_wantsPicture = false;

namespace Director {

// The story state as one line
static Common::String tkkgState(Movie *movie) {
	Common::String state = "movie=" + movie->getMacName();
	const char *const globals[] = { "gSprache", "gPhase", "gPerson", "gPlace", "gAktPerson" };
	for (const char *name : globals) {
		if (g_lingo->_globalvars.contains(name))
			state += Common::String::format(" %s=%s", name, g_lingo->_globalvars.getVal(name).asString().c_str());
	}
	if (g_lingo->_globalvars.contains("gLevel")) {
		Datum level = g_lingo->_globalvars.getVal("gLevel");
		const char *const props[] = { "mLevel", "mLevel1", "mLevel2", "mLevel3", "mKiste", "mKisteTop" };
		if (level.type == OBJECT) {
			for (const char *name : props) {
				if (level.u.obj->hasProp(name))
					state += Common::String::format(" %s=%s", name, level.u.obj->getProp(name).asString().c_str());
			}
		}
	}
	if (g_lingo->_globalvars.contains("gKiste")) { // parts 3 and later keep the inventory on its own
		Datum box = g_lingo->_globalvars.getVal("gKiste");
		if (box.type == OBJECT && box.u.obj->hasProp("mKiste"))
			state += Common::String::format(" mKiste=%s", box.u.obj->getProp("mKiste").asString().c_str());
	}
	const char *const objects[][2] = { { "gLevelObj", "mLevel" }, { "gLevelObj", "mClousliste" }, { "gKisteObj", "mGegenstandListe" } }; // parts 5 and later
	for (const auto &o : objects) {
		if (g_lingo->_globalvars.contains(o[0])) {
			Datum object = g_lingo->_globalvars.getVal(o[0]);
			if (object.type == OBJECT && object.u.obj->hasProp(o[1]))
				state += Common::String::format(" %s=%s", o[1], object.u.obj->getProp(o[1]).asString().c_str());
		}
	}
	return state;
}

// Plays the script given with --test-script as if the input came from the user.
// Commands name sprite channels and wait until the game allows the action:
//   film NAME            wait until the movie name contains NAME
//   ab N                 wait until frame N or later
//   marke NAME           wait until the current label is NAME
//   zeit MS              wait
//   klick N [CURSOR]     wait until channel N is clickable (and shows CURSOR), then click it
//   klicke N             the same without asking for a cursor
//   halte N MS           like klick, but keeps the button pressed
//   zeige N              move the mouse onto channel N
//   versuche N MS LINES  wait until channel N is clickable, but skip the next LINES lines if it is not after MS;
//                        with -N the channel needs no cursor
//   zieh N X Y           drag channel N until its position is X, Y
//   xy X Y | maus X Y    click / move to a position
//   tippe TEXT | taste CODE
//   knopf N              press a button of the simulated controller
//   optionen NAME LIST   what to do in the options once they are open, like --launcher-input; saves a picture NAME unless it is -
//   status SUBSTR        wait until the story state contains SUBSTR
//   lingo CODE           run a line of Lingo, for example to look at a scene out of order
//   kanaele | bild NAME | frist MS | ende
// With TKKG_INTERACTIVE set the game stands still at the end of the script until lines are appended.
static Common::String tkkgCursorName(Channel *ch) {
	if (ch->_cursor.isEmpty())
		return "";
	if (ch->_cursor._cursorType != Graphics::kMacCursorCustom)
		return ch->_cursor._cursorResId.asString();
	const Datum &res = ch->_cursor._cursorResId;
	CastMemberID id;
	if (res.type == ARRAY && !res.u.farr->arr.empty())
		id = res.u.farr->arr[0].asMemberID();
	else if (res.type != ARRAY)
		id = CastMemberID(res.asInt() & 0xffff, res.asInt() >> 16);
	CastMemberInfo *info = id.member ? g_director->getCurrentMovie()->getCastMemberInfo(id) : nullptr;
	return info ? info->name : "#" + id.asString();
}

static Common::String tkkgLabel(Score *score) {
	Common::String res;
	if (score->_labels) {
		for (auto &l : *score->_labels) {
			if (l->number <= score->getCurrentFrameNum())
				res = l->name;
		}
	}
	return res;
}

// Finds a visible point where a click reaches the channel, as close to its center as possible
static bool tkkgFindPoint(Score *score, int channel, Common::Point &best) {
	if (channel <= 0 || channel >= (int)score->_channels.size())
		return false;
	Common::Rect r = score->_channels[channel]->getBbox();
	r.clip(Common::Rect(0, 0, 640, 480));
	if (r.isEmpty())
		return false;
	int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
	int sx = MAX(1, r.width() / 24), sy = MAX(1, r.height() / 24);
	int bestDist = -1;
	for (int y = cy - (cy - r.top) / sy * sy; y < r.bottom; y += sy) {
		for (int x = cx - (cx - r.left) / sx * sx; x < r.right; x += sx) {
			int dist = (x - cx) * (x - cx) + (y - cy) * (y - cy);
			if (bestDist >= 0 && dist >= bestDist)
				continue;
			if (score->getMouseSpriteIDFromPos(Common::Point(x, y)) == channel) {
				bestDist = dist;
				best = Common::Point(x, y);
			}
		}
	}
	return bestDist >= 0;
}

static void tkkgPrintChannels(Movie *movie) {
	Score *score = movie->getScore();
	Common::Point m = g_system->getEventManager()->getMousePos();
	Common::String sounds; // the sound channels that play something
	for (int i = 1; i <= 8; i++)
		if (movie->getWindow()->getSoundManager()->isChannelActive(i))
			sounds += (char)('0' + i);
	debug("TKKGLAGE t=%u film=%s bild=%d marke=%s maus=%d,%d ton=%s", g_system->getMillis(true), movie->getMacName().c_str(),
		score->getCurrentFrameNum(), tkkgLabel(score).c_str(), m.x, m.y, sounds.c_str());
	for (uint i = 1; i < score->_channels.size(); i++) {
		Channel *ch = score->_channels[i];
		if (ch->_sprite->_castId.member == 0)
			continue;
		Common::Rect r = ch->getBbox();
		CastMemberInfo *info = movie->getCastMemberInfo(ch->_sprite->_castId);
		Common::Point p;
		bool hit = tkkgFindPoint(score, i, p);
		Common::String cur = tkkgCursorName(ch);
		Common::String scripts;
		for (const auto &behavior : ch->_sprite->_behaviors)
			scripts += Common::String::format("%s%d", scripts.empty() ? " verhalten=" : ",", behavior.memberID.member);
		if (!scripts.empty())
			scripts += Common::String::format(" spanne=%d-%d", ch->_startFrame, ch->_endFrame);
		debug("TKKGKANAL %d '%s' (%d,%d)-(%d,%d) cursor=%s%s%s%s", i, info ? info->name.c_str() : "", r.left, r.top, r.right, r.bottom,
			cur.c_str(), ch->_visible ? "" : " unsichtbar", hit ? Common::String::format(" klick=%d,%d", p.x, p.y).c_str() : "", scripts.c_str());
		if (ch->_sprite->_cast && ch->_sprite->_cast->_type == kCastText) {
			Graphics::MacWidget *w = ch->_widget;
			debug("TKKGTEXT %d text='%s' editable=%d widget=%d wEditable=%d aktiv=%d", i, ch->_sprite->_cast->getField(kTheText).asString().c_str(),
				ch->_sprite->_cast->getField(kTheEditable).asInt(), w != nullptr, w && w->isEditable(), w && g_director->_wm->getActiveWidget() == w);
		}
	}
}

// All labels and scripts of the film with their settings, one line for each change
static void tkkgPrintScore(Movie *movie) {
	Score *score = movie->getScore();
	Frame *now = score->_currentFrame;
	Common::HashMap<int, Common::String> before;
	for (uint f = 0; f < score->_scoreCache.size(); f++) {
		if (!score->_scoreCache[f])
			continue;
		if (score->_labels)
			for (Label *label : *score->_labels)
				if (label->number == f + 1)
					debug("TKKGPLAN %s %d == %s", movie->getMacName().c_str(), f + 1, label->name.c_str());
		// a copy, the frame in use keeps what the scripts have changed
		score->_currentFrame = new Frame(*score->_scoreCache[f]);
		score->loadFrameSpriteDetails(true);
		for (uint i = 0; i < score->_currentFrame->_sprites.size(); i++) {
			Sprite *sprite = score->_currentFrame->_sprites[i];
			const Common::Array<BehaviorElement> &list = i ? sprite->_behaviors : score->_currentFrame->_mainChannels.behaviors;
			Common::String text;
			for (const auto &behavior : list)
				text += Common::String::format(" %d/%d%s", behavior.memberID.castLib, behavior.memberID.member, behavior.initializerParams.c_str());
			if (i && sprite->_castId.member) {
				CastMemberInfo *info = movie->getCastMemberInfo(sprite->_castId);
				text = Common::String::format(" '%s'", info ? info->name.c_str() : "") + text;
			}
			if (text != before[i] && !text.empty())
				debug("TKKGPLAN %s %d k%d%s", movie->getMacName().c_str(), f + 1, i, text.c_str());
			before[i] = text;
		}
		delete score->_currentFrame;
	}
	score->_currentFrame = now;
}

// With a window the input takes the same way as that of a real player
static void send(const Common::Event &event) {
	if (Host::Window *window = static_cast<Host::System *>(g_system)->getWindow())
		window->inject(event);
	else
		g_system->getEventManager()->pushEvent(event);
}

static bool arrived() {
	Host::Window *window = static_cast<Host::System *>(g_system)->getWindow();
	return !window || window->arrived();
}

static void feedTkkgInput() {
	static const bool interactive = getenv("TKKG_INTERACTIVE") != nullptr;
	static Common::StringArray lines;
	static bool loaded = false;
	static uint pos = 0;
	static int stage = 0;
	static uint32 since = 0, wake = 0, limit = 120000;
	static uint32 hold = 0, stable = 0;
	static Common::Point at, dragTo;
	static bool drag = false;
	static Common::String text;
	static bool busy = false;

	if (Host::g_options.testScript.empty() || busy || !g_director || !g_director->getCurrentWindow() || !g_director->getCurrentMovie())
		return;
	Movie *movie = g_director->getCurrentMovie();
	Score *score = movie->getScore();
	if (!score || score->_channels.empty())
		return;
	busy = true;

	while (!loaded || (interactive && pos >= lines.size())) {
		bool first = !loaded;
		loaded = true;
		if (!first)
			Host::System::realSleep(30);
		Common::File f;
		if (f.open(Common::FSNode(Common::Path(Host::g_options.testScript, Common::Path::kNativeSeparator)))) {
			Common::StringArray all;
			bool marker = false;
			while (!f.eos()) {
				Common::String line = f.readLine();
				line.trim();
				if (!line.empty())
					marker = line == ".";
				if (!line.empty() && line[0] != '#' && line != ".")
					all.push_back(line);
			}
			// A line counts only once the final marker is there, so half-written files do no harm
			if (!interactive || marker)
				lines = all;
		}
	}
	if (pos >= lines.size()) {
		busy = false;
		return;
	}

	static int button = 0;
	Host::Window *window = static_cast<Host::System *>(g_system)->getWindow();
	uint32 now = g_system->getMillis(true);
	Common::Event ev;
	ev.mouse = at;
	bool done = false;

	if (stage == 0) {
		since = now;
		stage = 1;
		stable = 0;
		debug("TKKGBEFEHL t=%u %u: %s [%s:%d]", now, pos + 1, lines[pos].c_str(), movie->getMacName().c_str(), score->getCurrentFrameNum());
	}

	if (!arrived()) {
		wake = now + 60; // a controller needs a moment to move the pointer
	} else if (stage == 2) { // press
		if (now >= wake) {
			ev.type = Common::EVENT_LBUTTONDOWN;
			send(ev);
			wake = now + hold;
			stage = 3;
		}
	} else if (stage == 3) { // release
		if (now >= wake && drag) {
			drag = false;
			at = ev.mouse = dragTo;
			ev.type = Common::EVENT_MOUSEMOVE;
			send(ev);
			wake = now + 200;
		} else if (now >= wake) {
			ev.type = Common::EVENT_LBUTTONUP;
			send(ev);
			wake = now + 100;
			stage = 4;
		}
	} else if (stage == 5 || stage == 6) { // type like a person: every key stays down for a moment
		if (text.empty()) {
			stage = 4;
		} else if (now >= wake) {
			ev.type = stage == 5 ? Common::EVENT_KEYDOWN : Common::EVENT_KEYUP;
			ev.kbd = Common::KeyState((Common::KeyCode)tolower(text[0]), text[0]);
			send(ev);
			if (stage == 6)
				text.deleteChar(0);
			stage = stage == 5 ? 6 : 5;
			wake = now + 100;
		}
	} else if (stage == 7) { // release the button
		if (now >= wake) {
			window->pressTestPad(button, false);
			wake = now + 100;
			stage = 4;
		}
	} else if (stage == 4) { // let the game react
		done = now >= wake;
	} else {
		Common::StringTokenizer tok(lines[pos], " ");
		Common::String cmd = tok.nextToken();
		Common::String arg = tok.nextToken();
		Common::String arg2 = tok.nextToken();
		int n = atoi(arg.c_str());
		if (cmd == "film") {
			Common::String name = movie->getMacName();
			name.toLowercase();
			arg.toLowercase();
			done = name.contains(arg);
		} else if (cmd == "ab") {
			done = (int)score->getCurrentFrameNum() >= n;
		} else if (cmd == "marke") {
			done = tkkgLabel(score).equalsIgnoreCase(arg);
		} else if (cmd == "zeit") {
			done = now - since >= (uint32)n;
		} else if (cmd == "status") {
			done = tkkgState(movie).contains(arg);
		} else if (cmd == "frist") {
			limit = n;
			done = true;
		} else if (cmd == "klick" || cmd == "klicke" || cmd == "halte" || cmd == "zeige" || cmd == "zieh") {
			Common::Point p;
			bool ok = n > 0 && n < (int)score->_channels.size();
			if (ok && (cmd == "klick" || cmd == "halte")) {
				Common::String cur = tkkgCursorName(score->_channels[n]);
				ok = !cur.empty() && (cmd == "halte" || arg2.empty() || cur == arg2);
			}
			ok = ok && tkkgFindPoint(score, n, p);
			// The game may still be changing scenes: only act on something that stays clickable
			if (!ok)
				stable = 0;
			else if (!stable)
				stable = now;
			if (ok && (cmd == "zeige" || now - stable >= 400)) {
				debug("TKKGPUNKT %d %d", p.x, p.y);
				at = ev.mouse = p;
				ev.type = Common::EVENT_MOUSEMOVE;
				send(ev);
				hold = cmd == "halte" ? atoi(arg2.c_str()) : 120;
				if (cmd == "zieh") { // drag the sprite until its position is x, y
					drag = true;
					dragTo = p + Common::Point(atoi(arg2.c_str()), atoi(tok.nextToken().c_str())) - score->_channels[n]->getPosition();
				}
				wake = now + 60;
				stage = cmd == "zeige" ? 4 : 2;
			}
		} else if (cmd == "versuche") {
			Common::Point p;
			const int channel = ABS(n);
			const bool ok = channel > 0 && channel < (int)score->_channels.size() && (n < 0 || !tkkgCursorName(score->_channels[n]).empty()) && tkkgFindPoint(score, channel, p);
			stable = !ok ? 0 : stable ? stable : now;
			done = ok && now - stable >= 400;
			if (!done && now - since >= (uint32)atoi(arg2.c_str())) {
				debug("TKKGAUSGELASSEN %u: %s [%s:%d]", pos + 1, lines[pos].c_str(), movie->getMacName().c_str(), score->getCurrentFrameNum());
				pos += atoi(tok.nextToken().c_str());
				done = true;
			}
		} else if (cmd == "xy" || cmd == "maus") {
			at = ev.mouse = Common::Point(n, atoi(arg2.c_str()));
			ev.type = Common::EVENT_MOUSEMOVE;
			send(ev);
			hold = 120;
			wake = now + 60;
			stage = cmd == "maus" ? 4 : 2;
		} else if (cmd == "knopf") {
			button = n;
			window->pressTestPad(button, true);
			wake = now + 100;
			stage = 7;
		} else if (cmd == "optionen") {
			Host::g_options.launcherInput.clear();
			for (Common::String part = arg2; !part.empty(); part = tok.nextToken())
				Host::g_options.launcherInput += (Host::g_options.launcherInput.empty() ? "" : " ") + part;
			Host::g_options.launcherPicture.clear();
			if (arg != "-")
				Host::g_options.launcherPicture = Common::Path(Host::g_options.picturePath, Common::Path::kNativeSeparator).appendComponent(arg + ".png").toString(Common::Path::kNativeSeparator);
			done = true;
		} else if (cmd == "tippe" || cmd == "taste") {
			text = cmd == "tippe" ? arg : Common::String(arg == "F1" ? (char)1 : arg == "Rechts" ? (char)2 : (char)n);
			wake = now;
			stage = 5;
		} else if (cmd == "kanaele") {
			tkkgPrintChannels(movie);
			debug("TKKGLAGE %s", tkkgState(movie).c_str());
			done = true;
		} else if (cmd == "plan") {
			tkkgPrintScore(movie);
			done = true;
		} else if (cmd == "bild") {
			if (!Host::g_options.picturePath.empty()) {
				g_wantsPicture = true;
				g_director->draw();
				g_wantsPicture = false;
				const Common::Path file = Common::Path(Host::g_options.picturePath, Common::Path::kNativeSeparator).appendComponent(arg + ".png");
				if (!static_cast<Host::System *>(g_system)->saveScreenshot(file))
					debug("TKKGFEHLER bild %s nicht geschrieben", arg.c_str());
				if (window) {
					static_cast<Host::System *>(g_system)->refresh(true);
					window->saveScreenshot(Common::Path(Host::g_options.picturePath, Common::Path::kNativeSeparator).appendComponent(arg + "-fenster.png"));
				}
			}
			done = true;
		} else if (cmd == "lingo") {
			const Common::String code = lines[pos].substr(6);
			ScriptContext *context = g_lingo->_compiler->compileAnonymous(Common::U32String(code));
			if (context && context->_eventHandlers.contains(kEventGeneric)) {
				LC::call(context->_eventHandlers[kEventGeneric], 0, false);
				g_lingo->execute();
			} else {
				debug("TKKGFEHLER lingo %s", code.c_str());
			}
			done = true;
		} else if (cmd == "bis") { // wait until a Lingo expression is true
			ScriptContext *context = g_lingo->_compiler->compileAnonymous(Common::U32String("set gTkkgBis to (" + lines[pos].substr(4) + ")"));
			if (context && context->_eventHandlers.contains(kEventGeneric)) {
				LC::call(context->_eventHandlers[kEventGeneric], 0, false);
				g_lingo->execute();
				done = g_lingo->_globalvars.contains("gTkkgBis") && g_lingo->_globalvars["gTkkgBis"].asInt() != 0;
			}
		} else if (cmd == "ende") {
			ev.type = Common::EVENT_QUIT;
			send(ev);
			done = true;
		} else {
			debug("TKKGFEHLER unbekannter Befehl %s", cmd.c_str());
			done = true;
		}

		if (!done && stage == 1 && now - since > limit) {
			debug("TKKGFEHLER t=%u Zeile %u: %s", now, pos + 1, lines[pos].c_str());
			tkkgPrintChannels(movie);
			debug("TKKGLAGE %s", tkkgState(movie).c_str());
			if (interactive) {
				pos = lines.size() - 1; // drop the rest, wait for new orders
				done = true;
			} else {
				ev.type = Common::EVENT_QUIT;
				send(ev);
				pos = lines.size();
				stage = 0;
			}
		}
	}
	if (done) {
		pos++;
		stage = 0;
		if (interactive && pos >= lines.size())
			debug("TKKGBEREIT t=%u film=%s bild=%d marke=%s", now, movie->getMacName().c_str(), score->getCurrentFrameNum(), tkkgLabel(score).c_str());
	}
	busy = false;
}

} // End of namespace Director

namespace Test {

void feedInput() {
	Director::feedTkkgInput();
}

}

namespace Host {

void onFrame(Director::Movie *movie, int frame) {
	followPlayer(movie);
	Game::updateOptions(movie);
	if (g_options.testScript.empty())
		return;
	static Common::String lastHint;
	const Common::String hint = Game::hasHints() ? Game::currentHint().id : "";
	if (hint != lastHint)
		debug("TKKGTIPP t=%u %s", g_system->getMillis(true), hint.c_str());
	lastHint = hint;

	static Common::String last;
	const Common::String state = Director::tkkgState(movie);
	if (state != last) {
		last = state;
		debug("TKKGSTATE t=%u frame=%d %s", g_system->getMillis(true), frame, state.c_str());
	}
}

void onRandom(int max, int result) {
	if (!g_options.testScript.empty())
		debug("TKKGRANDOM t=%u random(%d)=%d", g_system->getMillis(true), max, result);
}

void onIdle() {
	static_cast<System *>(g_system)->idle(10);
}

bool wantsPicture() {
	return g_wantsPicture || !g_options.headless;
}

bool mayQuitAnytime() {
	// Steam has already asked, and nobody could press the buttons of our question there
	return !g_options.testScript.empty() || inGamingMode();
}

}
