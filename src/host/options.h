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

#ifndef TKKG_HOST_OPTIONS_H
#define TKKG_HOST_OPTIONS_H

#include "common/str.h"

namespace Host {

enum {
	kNoBorders,
	kBordersDark,
	kBordersPicture   ///< the blurred picture of the game
};

struct Options {
	Common::String gamePath;     ///< CD image or folder with the game files
	Common::String dataPath;     ///< folder for saves and logs
	Common::String enginePath;   ///< folder with engine data such as fonts
	Common::String logFile;      ///< log file, empty for the console only
	Common::String testScript;   ///< test script that plays the game
	Common::String launcherInput;   ///< test input for the launcher, see launcher.cpp
	Common::String launcherPicture; ///< save a picture of the launcher and quit
	Common::String updateUrl;    ///< other address for the update check, for tests
	Common::String picturePath;  ///< folder for the pictures a test script takes
	uint32 seed = 0;             ///< fixed random seed, if hasSeed is set
	bool hasSeed = false;
	bool headless = false;       ///< no window and no sound
	bool fullscreen = false;
	int windowSize = 0;          ///< height of the picture in pixels, or a value of windowsize.h
	Common::String testScreen;   ///< for tests: size and scale of the screen, such as 1366x768@1.25
	bool smooth = false;         ///< soft instead of sharp pixels
	int borders = kNoBorders;    ///< what is beside the picture on a wide screen
	bool moreQuestions = false;  ///< several questions during one visit
	bool notebook = false;       ///< what the answers reveal can be read in a notebook
	char language = 0;           ///< 'd' or 'e', or 0 to choose with the flags in the game
	int volume = 75;             ///< loudness in percent
	bool testPad = false;        ///< the test script plays with a simulated controller
	bool fast = false;           ///< virtual clock: time passes as fast as the game runs
};

extern Options g_options;

}

#endif
