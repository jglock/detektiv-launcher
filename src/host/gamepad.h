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

#ifndef DETEKTIV_HOST_GAMEPAD_H
#define DETEKTIV_HOST_GAMEPAD_H

#include "common/scummsys.h"

union SDL_Event;
struct SDL_Gamepad;

namespace Host {

/**
 * Game controllers, all connected ones at once. Sticks and the directional pad
 * move the mouse pointer, buttons click. The launcher takes them as keys.
 */
class Gamepad {
public:
	enum Action {
		kNothing,
		kClick,       ///< left mouse button
		kRightClick,  ///< right mouse button
		kKeyboard,    ///< open or close the keyboard on the screen
		kNotebook,    ///< open or close the notebook
		kHints,       ///< open or close the hints
		kOptions,     ///< open the options
		kFullscreen
	};

	/** With a test, only a controller that does not really exist takes part. */
	explicit Gamepad(bool test = false);
	~Gamepad();

	bool connected() const { return _count > 0; }
	/** Follows controllers that come and go, returns true if the event was about that. */
	bool connection(const SDL_Event &event);

	/** What a button does in the game; down tells if it was pressed or released. */
	Action action(const SDL_Event &event, bool &down);
	/** Turns controller input into the press of a key, for the launcher. */
	bool toKey(SDL_Event &event);
	/** True while a direction that toKey() has reported is still held. */
	bool held(uint32 arrow) const;
	/** Speed of the pointer in game pixels per second; without the left side while that is needed elsewhere. */
	void speed(float &x, float &y, bool rightStickOnly) const;

	/** Moves the controller of a test: both sticks from -1 to 1, and SDL's number of a button. */
	void steer(float leftX, float leftY, float rightX, float rightY);
	void press(int button, bool down);

private:
	static const int kMaxCount = 8;

	void remove(int index);
	/** Several buttons may do the same; only the first press and the last release count. */
	Action hold(uint32 source, bool pressed, Action action, bool &down);

	SDL_Gamepad *_pads[kMaxCount];
	int _count = 0;
	uint32 _clicking = 0;     ///< buttons that hold the left mouse button at the moment
	bool _tilted[2] = { false, false };
	uint32 _testId = 0;
	void *_testPad = nullptr;
};

/** True in the gaming mode of the Steam Deck and similar devices, where one program fills the screen. */
bool inGamingMode();

}

#endif
