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
#define FORBIDDEN_SYMBOL_ALLOW_ALL
#define SDL_MAIN_HANDLED

#include <SDL3/SDL.h>

#include "host/gamepad.h"

#include "common/debug.h"
#include "common/util.h"
#include "common/textconsole.h"

namespace Host {

// Sticks rarely rest exactly in the middle
static const float kDeadZone = 0.15f;
// Pointer speed in game pixels per second. The left stick crosses the picture
// quickly, the right one and the directional pad are for small things.
static const float kFast = 620, kSlow = 170, kPadSpeed = 110;
// A trigger counts as pressed from here on and as released below the second value
static const int kTriggerDown = 20000, kTriggerUp = 10000;

Gamepad::Gamepad(bool test) {
	if (test) {
		// The tests run without a window in front
		SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
	}
	if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD)) {
		// The game works without
		warning("SDL: %s", SDL_GetError());
		return;
	}
	if (test) {
		SDL_VirtualJoystickDesc desc;
		SDL_INIT_INTERFACE(&desc);
		desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
		desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
		desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
		desc.name = "Test";
		_testId = SDL_AttachVirtualJoystick(&desc);
		SDL_Joystick *joystick = SDL_OpenJoystick(_testId);
		_testPad = joystick;
		if (!joystick) {
			warning("SDL: %s", SDL_GetError());
			return;
		}
		SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
		SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MIN);
		SDL_UpdateJoysticks();
	}
}

Gamepad::~Gamepad() {
	while (_count)
		remove(_count - 1);
	if (_testPad)
		SDL_CloseJoystick((SDL_Joystick *)_testPad);
	if (_testId)
		SDL_DetachVirtualJoystick(_testId);
	if (SDL_WasInit(SDL_INIT_GAMEPAD))
		SDL_QuitSubSystem(SDL_INIT_GAMEPAD);
}

void Gamepad::remove(int index) {
	SDL_CloseGamepad(_pads[index]);
	_pads[index] = _pads[--_count];
}

bool Gamepad::connection(const SDL_Event &event) {
	if (event.type == SDL_EVENT_GAMEPAD_ADDED) {
		const SDL_JoystickID id = event.gdevice.which;
		if ((_testId && id != _testId) || _count == kMaxCount)
			return true;
		for (int i = 0; i < _count; i++) {
			if (SDL_GetGamepadID(_pads[i]) == id)
				return true;
		}
		SDL_Gamepad *pad = SDL_OpenGamepad(id);
		if (pad) {
			_pads[_count++] = pad;
			debug("Controller: %s", SDL_GetGamepadName(pad));
		} else {
			warning("SDL: %s", SDL_GetError());
		}
		return true;
	}
	if (event.type == SDL_EVENT_GAMEPAD_REMOVED) {
		// SDL has already sent the release of everything that was pressed
		for (int i = 0; i < _count; i++) {
			if (SDL_GetGamepadID(_pads[i]) == event.gdevice.which) {
				remove(i);
				break;
			}
		}
		return true;
	}
	return false;
}

Gamepad::Action Gamepad::hold(uint32 source, bool pressed, Action action, bool &down) {
	const uint32 before = _clicking;
	_clicking = pressed ? _clicking | source : _clicking & ~source;
	down = pressed;
	return (before == 0) != (_clicking == 0) ? action : kNothing;
}

Gamepad::Action Gamepad::action(const SDL_Event &event, bool &down) {
	if (event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION && event.gaxis.axis == SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) {
		const uint32 source = 1;
		if (event.gaxis.value > kTriggerDown && !(_clicking & source))
			return hold(source, true, kClick, down);
		if (event.gaxis.value < kTriggerUp && (_clicking & source))
			return hold(source, false, kClick, down);
		return kNothing;
	}
	if (event.type != SDL_EVENT_GAMEPAD_BUTTON_DOWN && event.type != SDL_EVENT_GAMEPAD_BUTTON_UP)
		return kNothing;
	down = event.gbutton.down;
	switch (event.gbutton.button) {
	case SDL_GAMEPAD_BUTTON_SOUTH:
		return hold(2, down, kClick, down);
	case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER:
		return hold(4, down, kClick, down);
	case SDL_GAMEPAD_BUTTON_EAST:
		return kRightClick;
	case SDL_GAMEPAD_BUTTON_NORTH:
		return kKeyboard;
	case SDL_GAMEPAD_BUTTON_WEST:
		return kNotebook;
	case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER:
		return kHints;
	case SDL_GAMEPAD_BUTTON_BACK:
		return kOptions;
	case SDL_GAMEPAD_BUTTON_START:
		return kFullscreen;
	default:
		return kNothing;
	}
}

bool Gamepad::toKey(SDL_Event &event) {
	SDL_Keycode key = SDLK_UNKNOWN;
	if (event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN) {
		switch (event.gbutton.button) {
		case SDL_GAMEPAD_BUTTON_DPAD_UP: key = SDLK_UP; break;
		case SDL_GAMEPAD_BUTTON_DPAD_DOWN: key = SDLK_DOWN; break;
		case SDL_GAMEPAD_BUTTON_DPAD_LEFT: key = SDLK_LEFT; break;
		case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: key = SDLK_RIGHT; break;
		case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: key = SDLK_PAGEUP; break;
		case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: key = SDLK_PAGEDOWN; break;
		case SDL_GAMEPAD_BUTTON_EAST: key = SDLK_ESCAPE; break;
		default: break;
		}
	} else if (event.type == SDL_EVENT_GAMEPAD_BUTTON_UP && event.gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) {
		// Only when it is released, otherwise the game would start with a pressed button
		key = SDLK_RETURN;
	} else if (event.type == SDL_EVENT_GAMEPAD_AXIS_MOTION
	           && (event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTX || event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY)) {
		// One step whenever the stick is tilted, the next one after it came back
		const bool vertical = event.gaxis.axis == SDL_GAMEPAD_AXIS_LEFTY;
		const int value = event.gaxis.value;
		bool &tilted = _tilted[vertical];
		if (!tilted && (value > 20000 || value < -20000)) {
			tilted = true;
			key = vertical ? (value > 0 ? SDLK_DOWN : SDLK_UP) : (value > 0 ? SDLK_RIGHT : SDLK_LEFT);
		} else if (value < 10000 && value > -10000) {
			tilted = false;
		}
	}
	if (key == SDLK_UNKNOWN)
		return false;
	SDL_zero(event);
	event.type = SDL_EVENT_KEY_DOWN;
	event.key.key = key;
	event.key.down = true;
	return true;
}

/** Adds what a stick says: small tilts are much slower, so that small things can be hit. */
static void addStick(SDL_Gamepad *pad, SDL_GamepadAxis axisX, SDL_GamepadAxis axisY, float fastest, float &x, float &y) {
	const float tiltX = SDL_GetGamepadAxis(pad, axisX) / 32767.0f;
	const float tiltY = SDL_GetGamepadAxis(pad, axisY) / 32767.0f;
	const float tilt = SDL_sqrtf(tiltX * tiltX + tiltY * tiltY);
	if (tilt <= kDeadZone)
		return;
	const float strength = (MIN(tilt, 1.0f) - kDeadZone) / (1 - kDeadZone);
	const float factor = strength * strength * fastest / tilt;
	x += tiltX * factor;
	y += tiltY * factor;
}

bool Gamepad::held(uint32 arrow) const {
	const bool vertical = arrow == SDLK_UP || arrow == SDLK_DOWN, forward = arrow == SDLK_DOWN || arrow == SDLK_RIGHT;
	const SDL_GamepadButton button = arrow == SDLK_UP ? SDL_GAMEPAD_BUTTON_DPAD_UP : arrow == SDLK_DOWN ? SDL_GAMEPAD_BUTTON_DPAD_DOWN
		: arrow == SDLK_LEFT ? SDL_GAMEPAD_BUTTON_DPAD_LEFT : SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
	for (int i = 0; i < _count; i++) {
		const int tilt = SDL_GetGamepadAxis(_pads[i], vertical ? SDL_GAMEPAD_AXIS_LEFTY : SDL_GAMEPAD_AXIS_LEFTX);
		if (SDL_GetGamepadButton(_pads[i], button) || (forward ? tilt > 20000 : tilt < -20000))
			return true;
	}
	return false;
}

void Gamepad::speed(float &x, float &y, bool rightStickOnly) const {
	x = y = 0;
	for (int i = 0; i < _count; i++) {
		SDL_Gamepad *pad = _pads[i];
		addStick(pad, SDL_GAMEPAD_AXIS_RIGHTX, SDL_GAMEPAD_AXIS_RIGHTY, kSlow, x, y);
		if (rightStickOnly)
			continue;
		addStick(pad, SDL_GAMEPAD_AXIS_LEFTX, SDL_GAMEPAD_AXIS_LEFTY, kFast, x, y);
		x += kPadSpeed * (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_LEFT));
		y += kPadSpeed * (SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_DOWN) - SDL_GetGamepadButton(pad, SDL_GAMEPAD_BUTTON_DPAD_UP));
	}
}

void Gamepad::steer(float leftX, float leftY, float rightX, float rightY) {
	SDL_Joystick *joystick = (SDL_Joystick *)_testPad;
	SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTX, (Sint16)(leftX * 32767));
	SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_LEFTY, (Sint16)(leftY * 32767));
	SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHTX, (Sint16)(rightX * 32767));
	SDL_SetJoystickVirtualAxis(joystick, SDL_GAMEPAD_AXIS_RIGHTY, (Sint16)(rightY * 32767));
}

void Gamepad::press(int button, bool down) {
	SDL_SetJoystickVirtualButton((SDL_Joystick *)_testPad, button, down);
	// Press and release may follow each other before the game asks for input again
	SDL_UpdateJoysticks();
}

bool inGamingMode() {
	const char *gamepadUI = SDL_getenv("SteamGamepadUI"), *desktop = SDL_getenv("XDG_CURRENT_DESKTOP");
	return (gamepadUI && *gamepadUI == '1') || (desktop && !SDL_strcasecmp(desktop, "gamescope"));
}

}
