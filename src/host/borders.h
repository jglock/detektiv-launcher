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

#ifndef DETEKTIV_HOST_BORDERS_H
#define DETEKTIV_HOST_BORDERS_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"
#include "graphics/surface.h"

struct SDL_Renderer;
struct SDL_Texture;

namespace Host {

/**
 * What is beside the 4:3 picture of the game on a wide screen: dark areas or
 * the blurred picture, with buttons on them. All places are in pixels of the
 * game, so the left side has negative ones.
 */
class Borders {
public:
	enum Button {
		kNotebook,
		kHints,
		kOptions,
		kFullscreen,
		kButtonCount,
		kNoButton = kButtonCount
	};

	/** Everything the look depends on. */
	struct State {
		int width = 0;            ///< of one side in pixels of the screen
		int height = 0;
		bool blurred = false;
		bool english = false;
		bool gamepad = false;     ///< name the buttons of the controller
		bool notebook = false;    ///< there is a notebook
		bool hints = false;       ///< there are hints
		bool fullscreen = false;  ///< the window can change to full screen and back
		uint news = 0;            ///< number of notes nobody has read yet

		bool operator==(const State &other) const;
	};

	~Borders() { close(); }
	/** Frees the textures; has to happen before the renderer goes. */
	void close();

	/** Draws both sides at the edges of the window. The renderer has to work with the pixels of the window. */
	void draw(SDL_Renderer *renderer, const State &state, Button hot, const Graphics::Surface &frame, int windowWidth, int top);
	/** The button at a point; only right after the borders were drawn. */
	Button at(float x, float y) const;
	/** Without borders nothing is there. */
	void clear() { _places.clear(); _painted = false; }

private:
	struct Place {
		Button button;
		float x, y;     ///< middle in pixels of the game, beginning at the outer edge of the left or the inner edge of the right side
		bool right;
	};

	void layOut(const State &state);
	void paint(SDL_Renderer *renderer, const State &state);
	void paintButton(Graphics::Surface &side, const Place &place, const State &state);
	void blur(SDL_Renderer *renderer, const Graphics::Surface &frame);

	State _state;
	bool _painted = false;
	float _side = 0;    ///< width of one side in pixels of the game
	float _half = 0;    ///< half the size of a button
	Common::Array<Place> _places;
	SDL_Texture *_sides[2] = { nullptr, nullptr };
	SDL_Texture *_blurred[2] = { nullptr, nullptr };
	SDL_Texture *_glow = nullptr; ///< lies over the button under the mouse, so that nothing has to be painted again
};

}

#endif
