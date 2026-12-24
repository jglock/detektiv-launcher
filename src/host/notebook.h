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
#ifndef DETEKTIV_HOST_NOTEBOOK_H
#define DETEKTIV_HOST_NOTEBOOK_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/ustr.h"
#include "graphics/font.h"
#include "graphics/surface.h"

namespace Host {

/** The notebook of TKKG 1, drawn over the game picture. What is in it comes from Game::Notes. */
class Notebook {
public:
	bool visible() const { return _visible; }
	void open(int width, int height);
	void close() { _visible = false; }

	/** Draws the open notebook, or for a moment the message that there is a new note. */
	void draw(Graphics::Surface &frame, uint32 now);
	/** Looks for new notes; returns true if the picture has to be drawn again. */
	bool update(uint32 now);

	void scroll(int lines);
	void page(int step) { scroll(step * (kVisible - 1)); }
	/** A click; returns true if it was on the message or anywhere while the notebook is open. */
	bool click(const Common::Point &point, int width, int height);

private:
	struct Line {
		Common::U32String text;
		bool heading;
		bool bullet;
	};
	static const int kVisible = 15;

	void loadFonts();
	void layOut();

	bool _visible = false;
	uint _seen = 0;           ///< Game::Notes::news() when the player last looked or was told
	uint32 _messageEnd = 0;   ///< 0 while there is no message
	int _top = 0;
	Common::Rect _place, _button, _message;
	Common::Array<Line> _lines;
	Common::ScopedPtr<Graphics::Font> _title, _strong, _normal;
};

}

#endif
