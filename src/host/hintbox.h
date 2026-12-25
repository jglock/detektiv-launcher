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

#ifndef DETEKTIV_HOST_HINTBOX_H
#define DETEKTIV_HOST_HINTBOX_H

#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/ustr.h"
#include "graphics/font.h"
#include "graphics/surface.h"

namespace Game {
struct Hint;
}

namespace Host {

/**
 * Help for a player of TKKG 1 who is stuck, drawn over the game picture. It
 * asks first, then it gives a nudge, and only on request the whole solution.
 */
class HintBox {
public:
	bool visible() const { return _hint != nullptr; }
	/** Opens for what the player has to do next. What he has already seen of it comes back at once. */
	void open(int width, int height);
	void close() { _hint = nullptr; }
	void draw(Graphics::Surface &frame);

	/** A key of SDL. */
	void key(uint32 code);
	void click(const Common::Point &point);
	bool onButton(const Common::Point &point) const;
	/** Returns true if another button is under the pointer now. */
	bool hover(const Common::Point &point);

private:
	enum Step { kQuestion, kNudge, kSolution };

	void layOut();
	/** Does what a button says. */
	void choose(int button);

	const Game::Hint *_hint = nullptr;
	Step _step = kQuestion;
	int _width = 0, _height = 0;
	int _focus = 0;
	bool _keyboard = false;    ///< show the focus only to players who use keys
	int _count = 0;            ///< buttons
	Common::Rect _place, _buttons[2];
	Common::Array<Common::U32String> _lines;
	Common::HashMap<Common::String, int> _seen; ///< the step a player has reached for every hint
	Common::ScopedPtr<Graphics::Font> _title, _strong, _normal;
};

}

#endif
