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

#ifndef DETEKTIV_HOST_KEYBOARD_H
#define DETEKTIV_HOST_KEYBOARD_H

#include "common/keyboard.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "graphics/font.h"
#include "graphics/surface.h"

namespace Host {

/**
 * A keyboard drawn into the game picture, for players without a real one. It
 * has the characters the game accepts, so no umlauts.
 */
class ScreenKeyboard {
public:
	bool visible() const { return _visible; }
	/** Opens in the half of the picture where the pointer is not, to keep the text in sight. */
	void open(const Common::Point &pointer, int width, int height);
	void close() { _visible = false; }

	void draw(Graphics::Surface &frame);

	/** Goes to a neighbouring key; it continues on the other side at the edges. */
	void step(int x, int y);
	/** Chooses the key at a point; returns false if the point is not on the keyboard. */
	bool choose(const Common::Point &point);
	/** Presses the chosen key. True if that is a key for the game, others work at once. */
	bool press(Common::KeyState &key);

	/** For tests: how far the key for a character is away; the shift key if that has to come first. */
	Common::Point distance(char wanted) const;
	bool needsShift(char wanted) const;

private:
	static const int kColumns = 11, kRows = 4;

	Common::Rect cell(int column, int row) const;
	int current() const;

	bool _visible = false;
	bool _capital = true;
	int _column = 0, _row = 1;
	Common::Rect _place;
	Common::ScopedPtr<Graphics::Font> _font;
};

}

#endif
