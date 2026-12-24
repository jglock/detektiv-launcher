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
#include "host/keyboard.h"

#include "host/fonts.h"

#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"

namespace Host {

// Keys that are no characters
enum {
	kBackspace = 8,
	kEnter = 13,
	kShift = 1,
	kDone = 2
};

static const char kKeys[4][12] = {
	"1234567890\x08",
	"QWERTZUIOP\x0D",
	"ASDFGHJKL-\x01",
	"YXCVBNM   \x02"
};

static const int kKeyWidth = 44, kLastWidth = 92, kKeyHeight = 36, kBorder = 8;

int ScreenKeyboard::current() const {
	return kKeys[_row][_column];
}

void ScreenKeyboard::open(const Common::Point &pointer, int width, int height) {
	const int w = (kColumns - 1) * kKeyWidth + kLastWidth + 2 * kBorder;
	const int h = kRows * kKeyHeight + 2 * kBorder;
	_place = Common::Rect(w, h);
	_place.moveTo((width - w) / 2, pointer.y < height / 2 ? height - h - kBorder : kBorder);
	_visible = true;
	_capital = true;
	_column = 0;
	_row = 1;
	if (!_font)
		_font.reset(loadFont(true, 18));
	if (!_font)
		error("Cannot load the font of the keyboard");
}

Common::Rect ScreenKeyboard::cell(int column, int row) const {
	int first = column, last = column;
	if (kKeys[row][column] == ' ') { // one wide key
		while (kKeys[row][first - 1] == ' ')
			first--;
		while (kKeys[row][last + 1] == ' ')
			last++;
	}
	const int left = _place.left + kBorder, top = _place.top + kBorder + row * kKeyHeight;
	const int right = left + last * kKeyWidth + (last == kColumns - 1 ? kLastWidth : kKeyWidth);
	return Common::Rect(left + first * kKeyWidth + 2, top + 2, right - 2, top + kKeyHeight - 2);
}

void ScreenKeyboard::draw(Graphics::Surface &frame) {
	const Graphics::PixelFormat &format = frame.format;
	const uint32 text = format.RGBToColor(244, 244, 246);
	frame.fillRect(_place, format.RGBToColor(34, 34, 40));
	for (int row = 0; row < kRows; row++) {
		for (int column = 0; column < kColumns; column++) {
			const int key = kKeys[row][column];
			if (key == ' ' && kKeys[row][column - 1] == ' ')
				continue;
			const Common::Rect rect = cell(column, row);
			const bool chosen = rect == cell(_column, _row);
			const bool active = key == kShift && _capital;
			frame.fillRect(rect, chosen ? format.RGBToColor(186, 24, 26) : active ? format.RGBToColor(110, 110, 126) : format.RGBToColor(74, 74, 86));
			Common::String label;
			switch (key) {
			case kBackspace: label = "Löschen"; break;
			case kEnter: label = "Eingabe"; break;
			case kShift: label = "Groß"; break;
			case kDone: label = "Fertig"; break;
			case ' ': label = "Leertaste"; break;
			default: label = Common::String((char)(_capital ? key : tolower(key))); break;
			}
			_font->drawString(&frame, label.decode(), rect.left, rect.top + (rect.height() - _font->getFontHeight()) / 2,
			                  rect.width(), text, Graphics::kTextAlignCenter);
		}
	}
}

void ScreenKeyboard::step(int x, int y) {
	const Common::Rect before = cell(_column, _row);
	do {
		_column = (_column + x + kColumns) % kColumns;
		_row = (_row + y + kRows) % kRows;
	} while (cell(_column, _row) == before);
}

bool ScreenKeyboard::choose(const Common::Point &point) {
	if (!_visible || !_place.contains(point))
		return false;
	_column = CLIP((point.x - _place.left - kBorder) / kKeyWidth, 0, kColumns - 1);
	_row = CLIP((point.y - _place.top - kBorder) / kKeyHeight, 0, kRows - 1);
	return true;
}

bool ScreenKeyboard::press(Common::KeyState &key) {
	const int chosen = current();
	switch (chosen) {
	case kShift:
		_capital = !_capital;
		return false;
	case kDone:
		close();
		return false;
	case kBackspace:
		key = Common::KeyState(Common::KEYCODE_BACKSPACE, Common::ASCII_BACKSPACE);
		return true;
	case kEnter:
		key = Common::KeyState(Common::KEYCODE_RETURN, Common::ASCII_RETURN);
		return true;
	default:
		break;
	}
	const int small = tolower(chosen);
	const bool letter = small != chosen;
	key = Common::KeyState((Common::KeyCode)small, _capital ? chosen : small, letter && _capital ? Common::KBD_SHIFT : 0);
	if (letter)
		_capital = false; // names go on with small letters
	return true;
}

bool ScreenKeyboard::needsShift(char wanted) const {
	return toupper(wanted) != tolower(wanted) && (wanted == toupper(wanted)) != _capital;
}

Common::Point ScreenKeyboard::distance(char wanted) const {
	const int key = needsShift(wanted) ? (int)kShift : toupper(wanted);
	for (int row = 0; row < kRows; row++) {
		for (int column = 0; column < kColumns; column++) {
			if (kKeys[row][column] == key)
				return Common::Point(column - _column, row - _row);
		}
	}
	return Common::Point();
}

}
