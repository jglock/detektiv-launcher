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

#ifndef TKKG_COMPAT_GUI_DEBUGGER_H
#define TKKG_COMPAT_GUI_DEBUGGER_H

// Replacement for ScummVM's debugger console. Commands are not available;
// the hooks of the Director debugger stay in place and cost next to nothing.

#include "common/func.h"
#include "common/str.h"

#include "engines/engine.h"

namespace GUI {

class Debugger {
public:
	Debugger() {}
	virtual ~Debugger() {}

	int debugPrintf(MSVC_PRINTF const char *format, ...) GCC_PRINTF(2, 3);
	virtual void onFrame() {}
	virtual void attach(const char *entry = nullptr);
	bool isActive() const { return false; }

protected:
	typedef Common::Functor1<const char *, bool> defaultCommand;
	typedef Common::Functor2<int, const char **, bool> Debuglet;

	#define WRAP_METHOD(cls, method) \
		new Common::Functor2Mem<int, const char **, bool, cls>(this, &cls::method)
	#define WRAP_DEFAULTCOMMAND(cls, command) \
		new Common::Functor1Mem<const char *, bool, cls>(this, &cls::command)

	void registerCmd(const Common::String &name, Debuglet *debuglet) { delete debuglet; }
	void registerDefaultCmd(defaultCommand *command) { delete command; }
	void setPrompt(const Common::String &prompt) {}
	void resetPrompt() {}
	void detach() {}
	bool cmdExit(int argc, const char **argv) { return false; }
	bool cmdHelp(int argc, const char **argv) { return true; }
};

}

#endif
