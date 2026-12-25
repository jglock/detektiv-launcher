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
#define SDL_MAIN_HANDLED

#include <SDL3/SDL.h>

#include "host/hintbox.h"

#include "game/hints.h"
#include "game/notes.h"
#include "host/fonts.h"

#include "common/debug.h"
#include "common/textconsole.h"
#include "common/util.h"

namespace Host {

static const int kBoxWidth = 540, kMargin = 28, kTextTop = 62, kLineHeight = 24, kButtonHeight = 36;

static const char *const kTitles[3][2] = {
	{ "Tipp", "Hint" }, { "Hinweis", "Nudge" }, { "Das ist zu tun", "What to do" }
};
static const char *const kAsk[2] = {
	"Möchtest du einen Hinweis? Er zeigt dir nur die richtige Richtung und verrät noch nicht die Lösung.",
	"Would you like a hint? It only points you in the right direction and does not give the solution away yet."
};
// The first button is the one that Enter presses at first
static const char *const kLabels[3][2][2] = {
	{ { "Ja, gib mir einen Hinweis", "Yes, give me a hint" }, { "Nein, weiterspielen", "No, keep playing" } },
	{ { "Danke, weiterspielen", "Thanks, keep playing" }, { "Zeig mir die Lösung", "Show me the solution" } },
	{ { "Weiterspielen", "Keep playing" }, { nullptr, nullptr } }
};

void HintBox::open(int width, int height) {
	if (!_title) {
		_title.reset(loadFont(true, 22));
		_strong.reset(loadFont(true, 16));
		_normal.reset(loadFont(false, 18));
		if (!_title || !_strong || !_normal)
			error("Cannot load the fonts of the hints");
	}
	_width = width;
	_height = height;
	_hint = &Game::currentHint();
	_step = (Step)_seen.getValOrDefault(_hint->id, kQuestion);
	_keyboard = false;
	debug("Hint: %s %d", _hint->id, _step);
	layOut();
}

void HintBox::layOut() {
	const int language = Game::g_notes.english();
	_lines.clear();
	const char *const text = _step == kQuestion ? kAsk[language] : _step == kNudge ? _hint->nudge[language] : _hint->solution[language];
	_normal->wordWrapText(Common::U32String(text), kBoxWidth - 2 * kMargin, _lines);

	const int height = kTextTop + _lines.size() * kLineHeight + 18 + kButtonHeight + 22;
	_place = Common::Rect(kBoxWidth, height);
	_place.moveTo((_width - kBoxWidth) / 2, (_height - height) / 2);
	_count = kLabels[_step][1][language] ? 2 : 1;
	const int width = (kBoxWidth - 2 * kMargin - 16) / 2, top = _place.bottom - 22 - kButtonHeight;
	for (int i = 0; i < 2; i++) {
		_buttons[i] = Common::Rect(width, kButtonHeight);
		_buttons[i].moveTo(_place.left + kMargin + i * (width + 16), top);
	}
	_focus = 0;
}

void HintBox::choose(int button) {
	if (_step == kSolution || button == (_step == kNudge ? 0 : 1)) {
		close();
		return;
	}
	_step = (Step)(_step + 1);
	_seen[_hint->id] = _step;
	debug("Hint: %s %d", _hint->id, _step);
	layOut();
}

void HintBox::key(uint32 code) {
	switch (code) {
	case SDLK_LEFT:
	case SDLK_RIGHT:
	case SDLK_UP:
	case SDLK_DOWN:
		_keyboard = true;
		_focus = (_focus + 1) % _count;
		break;
	case SDLK_RETURN:
	case SDLK_KP_ENTER:
	case SDLK_SPACE:
		_keyboard = true;
		choose(_focus);
		break;
	case SDLK_ESCAPE:
	case SDLK_F1:
		close();
		break;
	default:
		break;
	}
}

void HintBox::click(const Common::Point &point) {
	_keyboard = false;
	for (int i = 0; i < _count; i++) {
		if (_buttons[i].contains(point)) {
			choose(i);
			return;
		}
	}
}

bool HintBox::onButton(const Common::Point &point) const {
	for (int i = 0; _hint && i < _count; i++) {
		if (_buttons[i].contains(point))
			return true;
	}
	return false;
}

bool HintBox::hover(const Common::Point &point) {
	for (int i = 0; i < _count; i++) {
		if (_buttons[i].contains(point) && _focus != i) {
			_focus = i;
			return true;
		}
	}
	return false;
}

void HintBox::draw(Graphics::Surface &frame) {
	if (!_hint)
		return;
	const Graphics::PixelFormat &format = frame.format;
	const int language = Game::g_notes.english();
	const uint32 paper = format.RGBToColor(250, 246, 228), ink = format.RGBToColor(38, 38, 48);
	const uint32 red = format.RGBToColor(186, 24, 26), white = format.RGBToColor(244, 244, 246), grey = format.RGBToColor(96, 96, 110);
	const Common::Rect &p = _place;
	frame.fillRect(Common::Rect(p.left - 2, p.top - 2, p.right + 2, p.bottom + 2), ink);
	frame.fillRect(p, paper);
	_title->drawString(&frame, Common::U32String(kTitles[_step][language]), p.left + kMargin, p.top + 18, kBoxWidth - 2 * kMargin, ink);
	for (uint i = 0; i < _lines.size(); i++)
		_normal->drawString(&frame, _lines[i], p.left + kMargin, p.top + kTextTop + i * kLineHeight, kBoxWidth - 2 * kMargin, ink);
	for (int i = 0; i < _count; i++) {
		const Common::Rect &b = _buttons[i];
		if (_keyboard && _focus == i)
			frame.fillRect(Common::Rect(b.left - 3, b.top - 3, b.right + 3, b.bottom + 3), ink);
		frame.fillRect(b, i == 0 ? red : grey);
		_strong->drawString(&frame, Common::U32String(kLabels[_step][i][language]), b.left, b.top + (b.height() - _strong->getFontHeight()) / 2,
		                    b.width(), white, Graphics::kTextAlignCenter);
	}
}

}
