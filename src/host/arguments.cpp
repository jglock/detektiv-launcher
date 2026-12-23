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

#ifdef WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#undef ARRAYSIZE
#endif

#include "host/arguments.h"

namespace Host {

Common::StringArray programArguments(int argc, char **argv) {
	Common::StringArray args;
#ifdef WIN32
	// The arguments of main() lose characters outside the system code page
	int count = 0;
	wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
	for (int i = 0; i < count; i++) {
		const int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, nullptr, 0, nullptr, nullptr);
		char *text = new char[size];
		WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, text, size, nullptr, nullptr);
		args.push_back(text);
		delete[] text;
	}
	LocalFree(wide);
#else
	for (int i = 0; i < argc; i++)
		args.push_back(argv[i]);
#endif
	return args;
}

}
