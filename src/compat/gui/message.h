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

#ifndef TKKG_COMPAT_GUI_MESSAGE_H
#define TKKG_COMPAT_GUI_MESSAGE_H

#include "common/str.h"
#include "common/str-array.h"
#include "common/ustr.h"

namespace GUI {

enum {
	kMessageOK = 0,
	kMessageAlt = 1
};

// Same interface as ScummVM's message box. The host decides how to show it.
class MessageDialog {
public:
	MessageDialog(const Common::U32String &message, const Common::U32String &defaultButton = Common::U32String("OK"),
		const Common::U32String &altButton = Common::U32String());
	MessageDialog(const Common::String &message, const Common::String &defaultButton = "OK",
		const Common::String &altButton = Common::String());
	MessageDialog(const Common::U32String &message, const Common::U32String &defaultButton,
		const Common::U32StringArray &altButtons);
	virtual ~MessageDialog() {}

	/** Returns kMessageOK for the default button, kMessageAlt + n for the others. */
	virtual int runModal();

private:
	Common::U32String _message;
	Common::U32StringArray _buttons;
};

}

#endif
