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

// The supported games, and the parts of the Director engine that ask about
// them. Replaces detection.cpp and metaengine.cpp of the ScummVM engine.

#include "game/games.h"

#include "common/file.h"
#include "common/fs.h"
#include "common/md5.h"
#include "common/textconsole.h"

#include "director/director.h"
#include "director/detection.h"
#include "director/detection_paths.h"

namespace Director {

static const DirectorGameDescription supportedGames[] = {
	{
		{
			"tkkg1", "",
			{ { "TKKG1_95.EX_", 0, "a6284109fe843164812af767fb9f41c8", 1411299 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 501
	}
};

DirectorGameGID DirectorEngine::getGameGID() const { return _gameDescription->gameGID; }
const char *DirectorEngine::getGameId() const { return _gameDescription->desc.gameId; }
Common::Platform DirectorEngine::getPlatform() const { return _gameDescription->desc.platform; }
uint32 DirectorEngine::getGameFlags() const { return _gameDescription->desc.flags; }
bool DirectorEngine::isDemo() const { return (_gameDescription->desc.flags & ADGF_DEMO) != 0; }
uint16 DirectorEngine::getDescriptionVersion() const { return _gameDescription->version; }
Common::Language DirectorEngine::getLanguage() const { return _gameDescription->desc.language; }
const char *DirectorEngine::getExtra() { return _gameDescription->desc.extra; }
bool DirectorEngine::hasFeature(EngineFeature f) const { return false; }

}

namespace Game {

const Director::DirectorGameDescription *identify(const Common::String &path) {
	const Common::FSNode dir(Common::Path(path, Common::Path::kNativeSeparator));
	if (!dir.isDirectory())
		return nullptr;

	for (const Director::DirectorGameDescription &game : Director::supportedGames) {
		const ADGameFileDescription &wanted = game.desc.filesDescriptions[0];
		const Common::FSNode program = dir.getChild(wanted.fileName);
		Common::File file;
		if (!program.exists() || !file.open(program) || file.size() != wanted.fileSize)
			continue;
		// Like ScummVM's "t:" sums: the last 5000 bytes identify a projector
		file.seek(-5000, SEEK_END);
		if (Common::computeStreamMD5AsString(file, 5000) == wanted.md5)
			return &game;
	}
	return nullptr;
}

}
