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


#ifndef DETEKTIV_LAUNCHER_UPDATE_H
#define DETEKTIV_LAUNCHER_UPDATE_H

#include "common/str.h"
#include "common/str-array.h"

#include <string>

namespace Launcher {

extern const char kUpdateReleases[];
static const int64 kMaxUpdateSize = 300 * 1000 * 1000;
static const size_t kMaxUpdateAnswer = 4 * 1000 * 1000;

/**
 * Looks for a newer release on GitHub and installs it.
 *
 * The download and the unpacked files go to a temporary folder beside the
 * program. Then the new program is started from there. It waits until this one
 * has ended and replaces the files one by one, each in a single step and the
 * program last. Whenever that is interrupted, a complete program remains, and
 * nothing but the files of the package is ever written.
 */
class Update {
public:
	enum State {
		kIdle,        ///< not looked yet
		kChecking,
		kCurrent,     ///< no newer release
		kCheckFailed, ///< no connection or no useful answer
		kAvailable,
		kLoading,
		kLoaded       ///< the package waits for install()
	};

	/** The event is pushed whenever state or progress change. */
	explicit Update(uint32 event);
	~Update();

	/** False if another launcher such as RecompLauncher takes care of updates. */
	static bool allowed();
	static Common::String version();

	State state() const { return _state; }
	bool busy() const { return _busy; }
	int progress() const;
	const Common::String &newVersion() const { return _newVersion; }

	/** What is new in the version of notesVersion(), as Markdown; empty if unknown. */
	const Common::String &notes() const { return _notes; }
	const Common::String &notesVersion() const { return _notesVersion; }

	/** Removes what an earlier update left behind and looks for a release if wanted. */
	void check(bool look);
	void load();
	/** Takes over the results of the worker thread. Returns an error message for the player or an empty string. */
	Common::String poll();
	/** Unpacks the package and starts the new program, which waits for this one to end. */
	Common::String install();

private:
	struct Job;
	void start(int kind);
	void readRelease(const std::string &answer);

	Job *_job;
	State _state = kIdle;
	bool _busy = false;
	Common::String _newVersion, _url, _digest, _notes, _notesVersion;
	int64 _size = 0;
};

/**
 * The second half of an update, run by the new program in the temporary folder:
 * --install-update PROGRAM PROCESS [arguments for the program afterwards]
 */
int installUpdate(const Common::StringArray &args);

}

#endif
