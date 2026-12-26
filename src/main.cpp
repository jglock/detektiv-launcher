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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host/arguments.h"
#include "host/options.h"
#include "host/system.h"
#include "host/window.h"
#include "host/windowsize.h"
#include "game/games.h"
#include "launcher/launcher.h"
#include "launcher/update.h"

#include "audio/mixer.h"
#include "common/archive.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/fs.h"
#include "common/str-array.h"
#include "common/textconsole.h"
#include "graphics/cursorman.h"
#include "graphics/fontman.h"

#include "director/director.h"
#include "director/detection.h"

namespace Host {
Options g_options;
}

using Host::g_options;

static const char *const kUsage =
	"Detektiv Launcher\n\n"
	"Without --game the launcher opens.\n\n"
	"--game PATH\tCD image (.iso, .cue, .bin) or folder with the files of the CD\n"
	"--data FOLDER\tfolder for saves and settings\n"
	"--fullscreen\tstart in full screen mode\n"
	"--smooth\tsoft instead of sharp pixels\n"
	"--borders dark|picture\tfill the sides of a wide screen, with buttons\n"
	"--window-size auto|largest|HEIGHT\theight of the picture in pixels\n"
	"--test-screen WxH[@SCALE]\tpretend to have this screen, for tests\n"
	"--more-questions\tseveral questions during one visit\n"
	"--notebook\ta notebook with what the answers reveal\n"
	"--language d|e\tGerman or English, without the page with the flags\n"
	"--volume N\tloudness from 0 to 100\n"
	"--log FILE\twrite the log to a file\n"
	"--engine-data FOLDER\tfolder with fonts and other engine data\n\n"
	"For tests:\n"
	"--test-script FILE\tplay the game by script\n"
	"--pictures FOLDER\tfolder for the pictures the script takes\n"
	"--launcher-input LIST\tkeys (Down), controller buttons (Pad a), clicks (320,240) and files (=PATH) for the launcher, separated by |; Wait waits for the update check or download\n"
	"--launcher-picture FILE\tsave a picture of the launcher and quit\n"
	"--update-url URL\tlook there for updates instead of GitHub\n"
	"--seed N\tfixed random numbers\n"
	"--fast\tvirtual clock, as fast as possible, no sound\n"
	"--dump-scripts\twrite the scripts of the game to the folder dumps\n"
	"--test-pad\tthe script plays with a simulated controller, needs a window\n"
	"--headless\tno window and no sound";

static bool parseArguments(const Common::StringArray &args) {
	bool hasSize = false;
	for (uint i = 1; i < args.size(); i++) {
		const Common::String &arg = args[i];
		if (arg == "--smooth") {
			g_options.smooth = true;
			continue;
		}
		if (arg == "--more-questions") {
			g_options.moreQuestions = true;
			continue;
		}
		if (arg == "--notebook") {
			g_options.notebook = true;
			continue;
		}
		if (arg == "--test-pad") {
			g_options.testPad = true;
			continue;
		}
		if (arg == "--dump-scripts") {
			ConfMan.setBool("dump_scripts", true, Common::ConfigManager::kTransientDomain);
			continue;
		}
		if (arg == "--fast" || arg == "--headless" || arg == "--fullscreen") {
			(arg == "--fast" ? g_options.fast : arg == "--headless" ? g_options.headless : g_options.fullscreen) = true;
			continue;
		}
		if (i + 1 >= args.size())
			return false;
		Common::String value = args[++i];
#ifdef WIN32
		if (arg != "--seed" && arg != "--update-url") {
			for (uint c = 0; c < value.size(); c++) {
				if (value[c] == '/')
					value.setChar('\\', c); // Windows takes both, the engine only this one
			}
		}
#endif
		if (arg == "--game") {
			g_options.gamePath = value;
		} else if (arg == "--data") {
			g_options.dataPath = value;
		} else if (arg == "--engine-data") {
			g_options.enginePath = value;
		} else if (arg == "--log") {
			g_options.logFile = value;
		} else if (arg == "--test-script") {
			g_options.testScript = value;
		} else if (arg == "--launcher-input") {
			g_options.launcherInput = value;
		} else if (arg == "--launcher-picture") {
			g_options.launcherPicture = value;
		} else if (arg == "--update-url") {
			g_options.updateUrl = value;
		} else if (arg == "--pictures") {
			g_options.picturePath = value;
		} else if (arg == "--language" && (value == "d" || value == "e")) {
			g_options.language = value[0];
		} else if (arg == "--borders" && (value == "dark" || value == "picture")) {
			g_options.borders = value == "dark" ? Host::kBordersDark : Host::kBordersPicture;
		} else if (arg == "--window-size" && (value == "auto" || value == "largest" || atoi(value.c_str()) >= 240)) {
			g_options.windowSize = value == "auto" ? Host::kSizeAutomatic : value == "largest" ? Host::kSizeLargest : atoi(value.c_str());
			hasSize = true;
		} else if (arg == "--test-screen") {
			g_options.testScreen = value;
		} else if (arg == "--volume") {
			g_options.volume = CLIP(atoi(value.c_str()), 0, 100);
		} else if (arg == "--seed") {
			g_options.seed = (uint32)strtoul(value.c_str(), nullptr, 10);
			g_options.hasSeed = true;
		} else {
			return false;
		}
	}
	// The pictures of the tests should not depend on the screen
	if (!hasSize && !g_options.testScript.empty() && g_options.testScreen.empty())
		g_options.windowSize = 480;
	return true;
}

static void registerSettings() {
	ConfMan.registerDefault("mute", false);
	const int volume = g_options.volume * Audio::Mixer::kMaxMixerVolume / 100;
	ConfMan.registerDefault("music_volume", volume);
	ConfMan.registerDefault("sfx_volume", volume);
	ConfMan.registerDefault("speech_volume", volume);
	ConfMan.registerDefault("true_color", false);
	ConfMan.registerDefault("gamma_correction", false);
	ConfMan.registerDefault("dump_scripts", false);
	ConfMan.registerDefault("path", Common::Path());
	ConfMan.registerDefault("savepath", Common::Path(".", Common::Path::kNativeSeparator));
}

static int play() {
	const Director::DirectorGameDescription *game = Game::identify(g_options.gamePath);
	if (!game) {
		Host::showError("Kein unterstütztes TKKG-Spiel gefunden.");
		return 2;
	}

	registerSettings();
	ConfMan.addGameDomain(game->desc.gameId);
	ConfMan.setActiveDomain(game->desc.gameId);
	ConfMan.setPath("path", Common::Path(g_options.gamePath, Common::Path::kNativeSeparator), Common::ConfigManager::kTransientDomain);
	ConfMan.setPath("savepath", Common::Path(g_options.dataPath, Common::Path::kNativeSeparator), Common::ConfigManager::kTransientDomain);
	if (g_options.hasSeed)
		ConfMan.setInt("random_seed", g_options.seed, Common::ConfigManager::kTransientDomain);

	Common::Error result;
	{
		Engine *engine = new Director::DirectorEngine(g_system, game);
		result = engine->run();
		delete engine;
	}
	SearchMan.clear();

	if (result.getCode() != Common::kNoError && result.getCode() != Common::kUserCanceled) {
		Host::showError(Common::String::format("Das Spiel wurde wegen eines Fehlers beendet: %s", result.getDesc().c_str()));
		return 1;
	}
	return 0;
}

// A folder "spielstaende" beside the program keeps everything together there
static Common::String defaultData() {
	const Common::String beside = Host::programPath() + "spielstaende";
	if (Common::FSNode(Common::Path(beside, Common::Path::kNativeSeparator)).isDirectory())
		return beside;
	return Host::defaultDataPath();
}

static int run(const Common::StringArray &args) {
	if (args.size() > 1 && args[1] == "--install-update") {
		// The rest belongs to the program that starts afterwards; it says here if this is a test
		Common::StringArray rest;
		rest.push_back(args[0]);
		for (uint i = 4; i < args.size(); i++)
			rest.push_back(args[i]);
		parseArguments(rest);
		return Launcher::installUpdate(args);
	}
	if (!parseArguments(args)) {
		Host::showError(kUsage);
		return 2;
	}
	if (g_options.enginePath.empty())
		g_options.enginePath = Host::programPath() + "engine-data";
	if (g_options.gamePath.empty() && (g_options.headless || (!g_options.testScript.empty() && g_options.launcherInput.empty()))) {
		Host::showError(kUsage);
		return 2;
	}

#ifdef _WIN32
	// A test run without a window must end on an error, not wait at a message box
	if (g_options.headless) {
		_set_error_mode(_OUT_TO_STDERR);
		_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
	}
#endif

	Host::System *system = new Host::System(!g_options.headless, g_options.fast);
	g_system = system;
	if (g_options.dataPath.empty())
		g_options.dataPath = defaultData();
	if (g_options.logFile.empty() && !g_options.headless) {
		const Common::FSNode data(Common::Path(g_options.dataPath, Common::Path::kNativeSeparator));
		if (data.exists() || data.createDirectory())
			g_options.logFile = data.getChild("detektiv-launcher.log").getPath().toString(Common::Path::kNativeSeparator);
	}
	if (!g_options.logFile.empty())
		system->setLogFile(g_options.logFile);

	int result = 0;
	const bool started = !g_options.gamePath.empty() && g_options.launcherPicture.empty() && g_options.launcherInput.empty();
	if (started || Launcher::run()) {
		const Game::Status status = Game::open(g_options.gamePath);
		system->initBackend();
		if (status == Game::kPlayable) {
			result = play();
		} else {
			Host::showError(Common::String::format("%s\n\n%s", Game::describe(status), g_options.gamePath.c_str()));
			result = 2;
		}
	}

	Graphics::CursorManager::destroy();
	Graphics::FontManager::destroy();
	Common::SearchManager::destroy();
	Common::ConfigManager::destroy();
	g_system->destroy();
	g_system = nullptr;
	return result;
}

int main(int argc, char **argv) {
	return run(Host::programArguments(argc, argv));
}
