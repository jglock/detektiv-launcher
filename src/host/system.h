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

#ifndef TKKG_HOST_SYSTEM_H
#define TKKG_HOST_SYSTEM_H

#include "common/system.h"
#include "common/events.h"
#include "common/queue.h"
#include "graphics/paletteman.h"
#include "graphics/surface.h"

#include "host/window.h"

namespace Audio {
class MixerImpl;
}

namespace Host {

/** Collects events and keeps track of mouse and keyboard. */
class EventManager : public Common::EventManager {
public:
	bool pollEvent(Common::Event &event) override;
	void pushEvent(const Common::Event &event) override;
	void purgeMouseEvents() override;
	void purgeKeyboardEvents() override;
	Common::Point getMousePos() const override { return _mousePos; }
	int getButtonState() const override { return _buttonState; }
	int getModifierState() const override { return _modifierState; }
	int shouldQuit() const override { return _shouldQuit; }
	int shouldReturnToLauncher() const override { return false; }
	void resetReturnToLauncher() override {}
	void resetQuit() override { _shouldQuit = false; }
	Common::Keymapper *getKeymapper() override { return nullptr; }
	Common::Keymap *getGlobalKeymap() override { return nullptr; }

	void warpMouse(int x, int y) { _mousePos = Common::Point(x, y); }

private:
	void track(const Common::Event &event);
	void purge(bool mouse);

	Common::Queue<Common::Event> _queue;
	Common::Point _mousePos;
	int _buttonState = 0;
	int _modifierState = 0;
	bool _shouldQuit = false;
};

/**
 * Everything the game needs from the computer. Window and sound output are
 * optional: without them the picture stays in memory and the mixer runs along
 * with the clock, so the game cannot tell the difference.
 */
class System : public OSystem, private PaletteManager {
public:
	/** With a virtual clock, time passes as fast as the game runs. */
	System(bool window, bool virtualClock);
	~System() override;

	void initBackend() override;

	/** Opens a CD image; its path then works like a folder with the files on it. */
	bool mountDisc(const Common::String &path, bool &complete);
	void unmountDisc();

	/** Runs timers and mixer up to the current time. */
	void catchUp();
	/** Lets time pass inside loops that only wait, if the clock is virtual. */
	void idle(uint32 ms);
	/** Waits in real time, whatever clock the game uses. */
	static void realSleep(uint32 ms);
	void setLogFile(const Common::String &path);
	/** Saves the game picture without the mouse cursor. */
	bool saveScreenshot(const Common::Path &path) const;
	/** The window, or nullptr without one. */
	Window *getWindow() const { return _window; }
	/** Shows the picture if it changed and fetches input from the window. */
	void refresh(bool now = false);

	// Picture
	Graphics::PixelFormat getScreenFormat() const override { return _screen.format; }
	Common::List<Graphics::PixelFormat> getSupportedFormats() const override;
	void initSize(uint width, uint height, const Graphics::PixelFormat *format) override;
	int16 getHeight() override { return _screen.h; }
	int16 getWidth() override { return _screen.w; }
	PaletteManager *getPaletteManager() override { return this; }
	void copyRectToScreen(const void *buf, int pitch, int x, int y, int w, int h) override;
	Graphics::Surface *lockScreen() override { return &_screen; }
	void unlockScreen() override { touch(); }
	void fillScreen(uint32 col) override;
	void fillScreen(const Common::Rect &r, uint32 col) override;
	void updateScreen() override { refresh(); }
	void setShakePos(int x, int y) override {}

	// Overlay: only ScummVM's own menus use it
	void showOverlay(bool inGUI) override {}
	void hideOverlay() override {}
	bool isOverlayVisible() const override { return false; }
	Graphics::PixelFormat getOverlayFormat() const override { return Graphics::PixelFormat(4, 8, 8, 8, 8, 24, 16, 8, 0); }
	void clearOverlay() override {}
	void grabOverlay(Graphics::Surface &surface) override {}
	void copyRectToOverlay(const void *buf, int pitch, int x, int y, int w, int h) override {}
	int16 getOverlayHeight() const override { return _screen.h; }
	int16 getOverlayWidth() const override { return _screen.w; }

	// Mouse
	bool hasFeature(Feature f) override;
	void setFeatureState(Feature f, bool enable) override;
	bool getFeatureState(Feature f) override;
	void setCursorPalette(const byte *colors, uint start, uint num) override;
	bool showMouse(bool visible) override;
	void setMouseCursor(const void *buf, uint w, uint h, int hotspotX, int hotspotY, uint32 keycolor, const Graphics::PixelFormat *format, const byte *mask, frac_t scaleX, frac_t scaleY) override;
	void warpMouse(int x, int y) override;

	// Time
	uint32 getMillis(bool skipRecord = false) override;
	void delayMillis(uint msecs) override;
	void getTimeAndDate(TimeDate &td, bool skipRecord = false) const override;

	// Everything else
	Common::MutexInternal *createMutex() override;
	Audio::Mixer *getMixer() override;
	void quit() override;
	void fatalError() override;
	void messageBox(LogMessageType::Type type, const char *message) override;
	void displayMessageOnOSD(const Common::U32String &msg) override;
	void displayActivityIconOnOSD(const Graphics::Surface *icon) override {}
	void logMessage(LogMessageType::Type type, const char *message) override;
	void addSysArchivesToSearchSet(Common::SearchSet &s, int priority) override;

private:
	void setPalette(const byte *colors, uint start, uint num) override;
	void grabPalette(byte *colors, uint start, uint num) const override;

	void touch();
	void updateCursor();
	/** Stops the game while the options are open. */
	void showOptions();
	void showHints();
	/** Lets go of the mouse button before the game waits; it would never see that. */
	void releaseButton();

	Graphics::Surface _screen;
	byte _palette[256 * 3];
	uint32 _windowPalette[256];

	MouseCursor _cursor;
	Graphics::Surface _cursorPixels;    ///< as the game set it
	uint32 _cursorKey = 0;
	byte *_cursorMask = nullptr;
	byte _cursorPalette[256 * 3];
	bool _cursorPaletteUsed = false;

	Window *_window = nullptr;
	Sound *_sound = nullptr;

	const bool _virtualClock;
	uint32 _clock = 1000;       ///< virtual clock
	uint32 _clockQueries = 0;
	uint64 _startTime;          ///< real clock at program start
	uint32 _caughtUp = 0;       ///< time up to which the mixer ran
	uint64 _pendingFrames = 0;
	bool _catchingUp = false;

	Audio::MixerImpl *_mixer = nullptr;
	void *_log = nullptr;
};

}

#endif
