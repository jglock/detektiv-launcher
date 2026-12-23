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

#ifndef TKKG_COMPAT_ENGINES_ENGINE_H
#define TKKG_COMPAT_ENGINES_ENGINE_H

// Slim replacement for ScummVM's Engine base class: only what the Director
// engine and the macgui library use.

#include "common/array.h"
#include "common/error.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/queue.h"
#include "common/scummsys.h"
#include "common/str.h"

class OSystem;

namespace Audio {
class Mixer;
}

namespace Common {
class EventManager;
class SaveFileManager;
}

namespace GUI {
class Debugger;
}

class Engine;

class PauseToken {
public:
	PauseToken() : _engine(nullptr) {}
	PauseToken(const PauseToken &other);
	~PauseToken() { clear(); }
	PauseToken &operator=(const PauseToken &other);

	void clear();
	bool isActive() const { return _engine != nullptr; }

private:
	explicit PauseToken(Engine *engine) : _engine(engine) {}

	Engine *_engine;
	friend class Engine;
};

class Engine {
public:
	enum EngineFeature {
		kSupportsReturnToLauncher
	};

	OSystem *_system;
	Audio::Mixer *_mixer;

	explicit Engine(OSystem *syst);
	virtual ~Engine();

	virtual Common::Error run() = 0;
	virtual void errorString(const char *buf_input, char *buf_output, int buf_output_size);
	virtual bool hasFeature(EngineFeature f) const { return false; }
	virtual void syncSoundSettings();

	void setDebugger(GUI::Debugger *debugger) { _debugger = debugger; }
	GUI::Debugger *getDebugger() const { return _debugger; }

	Common::EventManager *getEventManager() const { return _eventMan; }
	Common::SaveFileManager *getSaveFileManager() const { return _saveFileMan; }

	PauseToken pauseEngine();
	bool isPaused() const { return _pauseLevel != 0; }

	static void quitGame();
	static bool shouldQuit();

protected:
	virtual void pauseEngineIntern(bool pause);

	Common::EventManager *_eventMan;
	Common::SaveFileManager *_saveFileMan;
	const Common::String _targetName;

private:
	GUI::Debugger *_debugger;
	int _pauseLevel;

	friend class PauseToken;
};

extern Engine *g_engine;

#endif
