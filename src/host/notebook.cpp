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
#include "host/notebook.h"

#include "game/notes.h"
#include "host/fonts.h"

#include "common/textconsole.h"
#include "common/util.h"

namespace Host {

static const int kWidth = 560, kHeight = 440, kLineHeight = 22, kMargin = 28, kTextTop = 62;
static const uint32 kMessageTime = 5000;

void Notebook::loadFonts() {
	if (_title)
		return;
	_title.reset(loadFont(true, 22));
	_strong.reset(loadFont(true, 16));
	_normal.reset(loadFont(false, 16));
	if (!_title || !_strong || !_normal)
		error("Cannot load the fonts of the notebook");
}

void Notebook::layOut() {
	const int language = Game::g_notes.english();
	const char *topic = nullptr;
	_lines.clear();
	for (const Game::Note *note : Game::g_notes.known()) {
		const Line empty = { Common::U32String(), false, false };
		if (!topic || strcmp(topic, note->topic[language])) {
			topic = note->topic[language];
			if (!_lines.empty())
				_lines.push_back(empty);
			const Line heading = { Common::U32String(topic), true, false };
			_lines.push_back(heading);
		}
		Common::Array<Common::U32String> wrapped;
		_normal->wordWrapText(Common::U32String(note->text[language]), kWidth - 2 * kMargin - 36, wrapped);
		Line line = { Common::U32String(), false, true };
		for (const Common::U32String &part : wrapped) {
			line.text = part;
			_lines.push_back(line);
			line.bullet = false;
		}
	}
}

void Notebook::open(int width, int height) {
	loadFonts();
	_place = Common::Rect(kWidth, kHeight);
	_place.moveTo((width - kWidth) / 2, (height - kHeight) / 2);
	_button = Common::Rect(_place.right - kMargin - 110, _place.top + 16, _place.right - kMargin, _place.top + 46);
	_visible = true;
	_top = 0;
	_messageEnd = 0;
	_seen = Game::g_notes.news();
	layOut();
}

void Notebook::scroll(int lines) {
	_top = CLIP<int>(_top + lines, 0, MAX<int>(0, (int)_lines.size() - kVisible));
}

bool Notebook::update(uint32 now) {
	if (_seen != Game::g_notes.news()) {
		_seen = Game::g_notes.news();
		if (_visible)
			layOut();
		else
			_messageEnd = now + kMessageTime;
		return true;
	}
	if (_messageEnd && (int32)(now - _messageEnd) >= 0) {
		_messageEnd = 0;
		return true;
	}
	return false;
}

bool Notebook::click(const Common::Point &point, int width, int height) {
	if (_visible) {
		if (_button.contains(point) || !_place.contains(point))
			close();
		return true;
	}
	if (!_messageEnd || !_message.contains(point))
		return false;
	open(width, height);
	return true;
}

void Notebook::draw(Graphics::Surface &frame, uint32 now) {
	const Graphics::PixelFormat &format = frame.format;
	const bool english = Game::g_notes.english();
	const uint32 paper = format.RGBToColor(250, 246, 228), ink = format.RGBToColor(38, 38, 48);
	const uint32 red = format.RGBToColor(186, 24, 26), white = format.RGBToColor(244, 244, 246);
	if (!_visible) {
		if (!_messageEnd)
			return;
		loadFonts();
		const Common::U32String text(english ? "New note (Tab key or X)" : "Neue Notiz (Tabulatortaste oder X)");
		const int width = _strong->getStringWidth(text) + 24;
		_message = Common::Rect(frame.w - width - 8, 8, frame.w - 8, 38);
		frame.fillRect(_message, red);
		_strong->drawString(&frame, text, _message.left, _message.top + (30 - _strong->getFontHeight()) / 2, width, white, Graphics::kTextAlignCenter);
		return;
	}

	frame.fillRect(Common::Rect(_place.left - 2, _place.top - 2, _place.right + 2, _place.bottom + 2), ink);
	frame.fillRect(_place, paper);
	_title->drawString(&frame, Common::U32String(english ? "Notebook" : "Notizblock"), _place.left + kMargin, _place.top + 18, 300, ink);
	frame.fillRect(_button, red);
	_strong->drawString(&frame, Common::U32String(english ? "Close" : "Schließen"), _button.left,
	                    _button.top + (_button.height() - _strong->getFontHeight()) / 2, _button.width(), white, Graphics::kTextAlignCenter);

	const int left = _place.left + kMargin, right = _place.right - kMargin, top = _place.top + kTextTop;
	for (int i = 1; i <= kVisible; i++)
		frame.fillRect(Common::Rect(left, top + i * kLineHeight, right - 12, top + i * kLineHeight + 1), format.RGBToColor(206, 214, 226));
	if (_lines.empty())
		_normal->drawString(&frame, Common::U32String(english ? "Nothing yet. Ask people questions." : "Noch nichts notiert. Stell den Leuten Fragen."), left, top + 2, right - left, ink);
	for (int i = 0; i < kVisible && _top + i < (int)_lines.size(); i++) {
		const Line &line = _lines[_top + i];
		const int y = top + i * kLineHeight;
		if (line.bullet)
			frame.fillRect(Common::Rect(left + 6, y + 9, left + 11, y + 14), red);
		(line.heading ? *_strong : *_normal).drawString(&frame, line.text, left + (line.heading ? 0 : 20), y + 2,
		                                                right - left - 12, line.heading ? red : ink);
	}
	const int count = _lines.size();
	if (count > kVisible) {
		const int height = kVisible * kLineHeight, start = top + height * _top / count;
		frame.fillRect(Common::Rect(right - 6, top, right, top + height), format.RGBToColor(222, 216, 194));
		frame.fillRect(Common::Rect(right - 6, start, right, start + height * kVisible / count), format.RGBToColor(140, 132, 110));
	}
	_normal->drawString(&frame, Common::U32String(english ? "Scroll with the wheel or the arrow keys" : "Blättern mit Mausrad oder Pfeiltasten"),
	                    left, _place.bottom - 34, right - left, format.RGBToColor(120, 114, 100));
}

}
