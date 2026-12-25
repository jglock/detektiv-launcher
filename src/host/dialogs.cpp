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

// Message boxes. Without a window they go to the log and answer with the default button.

#include "gui/debugger.h"
#include "gui/filebrowser-dialog.h"
#include "gui/message.h"

#include "host/options.h"
#include "host/system.h"

#include "common/debug.h"
#include "common/textconsole.h"

namespace GUI {

MessageDialog::MessageDialog(const Common::U32String &message, const Common::U32String &defaultButton, const Common::U32String &altButton) :
	_message(message) {
	_buttons.push_back(defaultButton);
	if (!altButton.empty())
		_buttons.push_back(altButton);
}

MessageDialog::MessageDialog(const Common::String &message, const Common::String &defaultButton, const Common::String &altButton) :
	MessageDialog(Common::U32String(message), Common::U32String(defaultButton), Common::U32String(altButton)) {
}

MessageDialog::MessageDialog(const Common::U32String &message, const Common::U32String &defaultButton, const Common::U32StringArray &altButtons) :
	_message(message) {
	_buttons.push_back(defaultButton);
	for (const auto &button : altButtons)
		_buttons.push_back(button);
}

// The few texts that come from the engine and not from the game
static Common::U32String translate(const Common::U32String &text) {
	static const char *const texts[][2] = {
		{ "The game prevents quitting at this moment. Are you sure you want to quit anyway?",
		  "Das Spiel möchte jetzt nicht beendet werden. Trotzdem beenden?" },
		{ "Yes", "Ja" },
		{ "No", "Nein" },
		{ "Cancel", "Abbrechen" }
	};
	const char *damaged = "This file of the game is damaged, please copy it again from the CD:";
	if (text.encode().hasPrefix(damaged))
		return Common::U32String("Diese Datei des Spiels ist beschädigt, bitte kopiere sie noch einmal von der CD:", Common::kUtf8) + text.substr(strlen(damaged));
	for (const auto &entry : texts) {
		if (text == Common::U32String(entry[0]))
			return Common::U32String(entry[1], Common::kUtf8);
	}
	return text;
}

int MessageDialog::runModal() {
	debug("Message box: %s", _message.encode().c_str());
	Host::Window *window = static_cast<Host::System *>(g_system)->getWindow();
	if (!window || !Host::g_options.testScript.empty())
		return kMessageOK;

	Common::U32StringArray buttons;
	for (const auto &button : _buttons)
		buttons.push_back(translate(button));
	return window->showMessage(translate(_message), buttons);
}

FileBrowserDialog::FileBrowserDialog(const char *title, const char *fileExtension, int mode, const char *fileMask, const char *initialFilename) :
	_title(title) {
}

int FileBrowserDialog::runModal() {
	warning("File dialog '%s' is not available", _title.c_str());
	return 0;
}

int Debugger::debugPrintf(const char *format, ...) {
	va_list args;
	va_start(args, format);
	const Common::String text = Common::String::vformat(format, args);
	va_end(args);
	debugN("%s", text.c_str());
	return text.size();
}

void Debugger::attach(const char *entry) {
	warning("Debugger requested%s%s", entry ? ": " : "", entry ? entry : "");
}

}
