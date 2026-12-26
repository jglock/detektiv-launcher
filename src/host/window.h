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

#ifndef TKKG_HOST_WINDOW_H
#define TKKG_HOST_WINDOW_H

#include "host/borders.h"
#include "host/gamepad.h"
#include "host/hintbox.h"
#include "host/keyboard.h"
#include "host/notebook.h"

#include "audio/mixer.h"
#include "common/events.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/mutex.h"
#include "common/str-array.h"
#include "common/ustr.h"
#include "graphics/surface.h"

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
struct SDL_AudioStream;
union SDL_Event;

namespace Audio {
class MixerImpl;
}

namespace Host {

/** The mouse cursor. It is drawn into the picture, so it scales along with the game. */
struct MouseCursor {
	Graphics::Surface pixels;   ///< 32 bit, already in window colors
	byte *mask = nullptr;       ///< one CursorMaskValue per pixel
	int hotspotX = 0;
	int hotspotY = 0;
	bool visible = false;
};

/** Window with picture, mouse and keyboard, built on SDL3. */
class Window {
public:
	Window() {}
	~Window();

	/** Opens the window; returns false if that is not possible. */
	bool open(bool fullscreen);

	static Graphics::PixelFormat pixelFormat();

	/** Sets the size of the game picture. */
	void setGameSize(int width, int height);
	/** Marks the picture as changed. */
	void touch() { _dirty = true; }
	/** Shows the picture if it changed; not more often than a screen can show it. */
	void present(const Graphics::Surface &screen, const uint32 *palette, const MouseCursor &cursor, bool now = false);
	/** Saves what the window shows as a PNG file. */
	bool saveScreenshot(const Common::Path &path);

	// The options are drawn over the game by the launcher
	bool optionsWanted() const { return _optionsWanted; }
	void showOptions();

	// The hints are drawn over the game, which waits as long as they are open
	bool hintsWanted() const { return _hintsWanted; }
	bool hintsVisible() const { return _hintBox.visible(); }
	void openHints();
	/** To be called when the game goes on. */
	void hintsClosed();
	/** Makes the running game follow g_options. */
	void applyOptions();
	/** A short tone that lets the player hear the volume while the game is silent. */
	void playTone();
	SDL_Window *handle() const { return _window; }
	SDL_Renderer *renderer() const { return _renderer; }
	Gamepad *gamepad() const { return _gamepad.get(); }
	/** Draws the darkened game picture. Afterwards the renderer works with the pixels of the window. */
	void drawBehind();
	/** Saves what was drawn but not shown yet. */
	bool savePixels(const Common::Path &path);

	/** Fetches input from SDL. */
	void pump(Common::EventManager &events);
	/** Moves the real mouse to a point of the game picture. */
	void warpMouse(int x, int y);
	/** Sends test input through the window as if it came from mouse and keyboard. */
	void inject(const Common::Event &event);
	/** For tests: a button of the simulated controller, with SDL's number. */
	void pressTestPad(int button, bool down) { _gamepad->press(button, down); }
	/** False while the simulated controller of a test still moves the pointer to its target. */
	bool arrived() const { return !_testMoving && !_testKey && !_testClosing; }

	/** Shows a message with buttons and returns the number of the pressed one. */
	int showMessage(const Common::U32String &text, const Common::U32StringArray &buttons);

private:
	void handle(SDL_Event &event, Common::EventManager &events);
	/** Draws the picture and what is beside it. Afterwards the renderer works with the pixels of the game. */
	void drawPicture();
	/** Makes the window as wide as the picture with its borders, or as the picture alone. */
	void fitToBorders();
	/** Gives the window the size from the options if it was changed. */
	void fitToSize();
	/** Input beside the picture; returns true if the game should not see it. */
	bool clickBeside(const SDL_Event &event);
	/** Shows on which button the mouse is, on the borders or in the hints. */
	void setHot(Borders::Button button, bool hand);
	void toggleHints();
	void toggleFullscreen();
	/** Takes the input of controllers. */
	void handleGamepad(const SDL_Event &event, Common::EventManager &events);
	/** Moves the pointer as far as the sticks want since the last call. */
	void movePointer(Common::EventManager &events);
	void steerTestPad();
	/** Input for the keyboard on the screen; returns true if nothing else should see the event. */
	bool typeGamepad(const SDL_Event &event, Common::EventManager &events);
	/** A click with mouse or controller; returns true if it was on the keyboard. */
	bool typeClick(bool down, Common::EventManager &events);
	void typeKey(bool down, Common::EventManager &events, bool backspace = false);
	void repeatStep();
	void toggleKeyboard();
	void typeTestPad();
	void toggleNotebook();
	/** Input while the notebook is open; returns true if the game should not see the event. */
	bool readNotebook(const SDL_Event &event);
	Common::Point toGame(float x, float y) const;

	SDL_Window *_window = nullptr;
	SDL_Renderer *_renderer = nullptr;
	SDL_Texture *_texture = nullptr;
	Graphics::Surface _frame;
	int _width = 0;
	int _height = 0;
	bool _dirty = true;
	uint64 _lastPresent = 0;
	Common::Point _mouse;
	bool _mouseInside = false;
	Common::ScopedPtr<Gamepad> _gamepad;
	float _pointerX = 0, _pointerY = 0; ///< exact place of the pointer while a controller moves it
	uint32 _pointerTime = 0;
	ScreenKeyboard _keyboard;
	Notebook _notebook;
	Borders _borders;
	Borders::Button _hot = Borders::kNoButton; ///< button on the borders that is under the mouse
	bool _hand = false;         ///< the mouse is on something to click
	uint32 _besideButtons = 0;  ///< mouse buttons that were pressed beside the picture
	int _shownSize = 0;         ///< size from the options that the window got
	int _shownBorders = 0;      ///< option that the size of the window fits
	uint _readNews = 0;         ///< Game::Notes::news() when the notebook was last open
	HintBox _hintBox;
	bool _hintsWanted = false;
	Audio::SoundHandle _tone;
	bool _optionsWanted = false;
	bool _notebookClicked = false; ///< the press of the mouse button was for the notebook
	Common::KeyState _typed;    ///< key of the screen keyboard that is down
	bool _typing = false;
	bool _typeClicked = false;  ///< the press of the mouse button was on the keyboard
	uint32 _typeButtons = 0;    ///< buttons of the controller pressed for the keyboard
	uint32 _stepKey = 0, _stepTime = 0; ///< held direction and when it steps again
	bool _testMoving = false;
	char _testKey = 0;          ///< character the simulated controller still has to type
	bool _testClosing = false;
	int _testButton = -1;       ///< button it holds until the next call
	Common::Point _testTarget;
};

/** Sound output. The mixer runs in SDL's audio thread. */
class Sound {
public:
	Sound() {}
	~Sound();

	bool open(Audio::MixerImpl *mixer, uint rate);

private:
	SDL_AudioStream *_stream = nullptr;
};

/** Sleeps to the millisecond; the plain Windows call may take 15 ms longer. */
void preciseSleep(uint32 ms);
/** Folder for saves and settings if the player names none. */
Common::String defaultDataPath();
/** Folder of the program. */
Common::String programPath();
/** Error message before or after the game, with or without a window. */
void showError(const Common::String &text);

/** A mutex that works between threads. */
Common::MutexInternal *createThreadMutex();

}

#endif
