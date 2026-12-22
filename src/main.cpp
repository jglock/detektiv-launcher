/* TKKG Launcher - standalone engine for the TKKG adventure games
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
#include "game/games.h"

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
	"TKKG Launcher\n\n"
	"--game FOLDER\tfolder with the files of the game CD\n"
	"--data FOLDER\tfolder for saves\n"
	"--fullscreen\tstart in full screen mode\n"
	"--log FILE\twrite the log to a file\n"
	"--engine-data FOLDER\tfolder with fonts and other engine data\n\n"
	"For tests:\n"
	"--test-script FILE\tplay the game by script\n"
	"--pictures FOLDER\tfolder for the pictures the script takes\n"
	"--seed N\tfixed random numbers\n"
	"--fast\tvirtual clock, as fast as possible, no sound\n"
	"--dump-scripts\twrite the scripts of the game to the folder dumps\n"
	"--headless\tno window and no sound";

static bool parseArguments(const Common::StringArray &args) {
	for (uint i = 1; i < args.size(); i++) {
		const Common::String &arg = args[i];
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
		const Common::String &value = args[++i];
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
		} else if (arg == "--pictures") {
			g_options.picturePath = value;
		} else if (arg == "--seed") {
			g_options.seed = (uint32)strtoul(value.c_str(), nullptr, 10);
			g_options.hasSeed = true;
		} else {
			return false;
		}
	}
	return !g_options.gamePath.empty();
}

static void registerSettings() {
	ConfMan.registerDefault("mute", false);
	ConfMan.registerDefault("music_volume", 192);
	ConfMan.registerDefault("sfx_volume", 192);
	ConfMan.registerDefault("speech_volume", 192);
	ConfMan.registerDefault("true_color", false);
	ConfMan.registerDefault("gamma_correction", false);
	ConfMan.registerDefault("dump_scripts", false);
	ConfMan.registerDefault("path", Common::Path());
	ConfMan.registerDefault("savepath", Common::Path(".", Common::Path::kNativeSeparator));
}

static int play() {
	const Director::DirectorGameDescription *game = Game::identify(g_options.gamePath);
	if (!game) {
		Host::showError(Common::String::format("No supported TKKG game found in %s", g_options.gamePath.c_str()));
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
		Host::showError(Common::String::format("The game stopped: %s", result.getDesc().c_str()));
		return 1;
	}
	return 0;
}

static int run(const Common::StringArray &args) {
	if (!parseArguments(args)) {
		Host::showError(kUsage);
		return 2;
	}
	if (g_options.dataPath.empty())
		g_options.dataPath = Host::defaultDataPath();
	if (g_options.enginePath.empty())
		g_options.enginePath = Host::programPath() + "engine-data";

	Host::System *system = new Host::System(!g_options.headless, g_options.fast);
	g_system = system;
	if (!g_options.logFile.empty())
		system->setLogFile(g_options.logFile);
	system->initBackend();

	const int result = play();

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
