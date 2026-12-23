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

#ifndef TKKG_COMPAT_GUI_FILEBROWSER_DIALOG_H
#define TKKG_COMPAT_GUI_FILEBROWSER_DIALOG_H

#include "common/str.h"

namespace GUI {

enum {
	kFBModeLoad = 0,
	kFBModeSave
};

// Same interface as ScummVM's save file browser. TKKG 1 never opens it.
class FileBrowserDialog {
public:
	FileBrowserDialog(const char *title, const char *fileExtension, int mode, const char *fileMask = nullptr, const char *initialFilename = nullptr);

	/** Returns a value above 0 if a file was chosen. */
	int runModal();
	Common::String getResult() const { return _result; }

private:
	Common::String _title;
	Common::String _result;
};

}

#endif
