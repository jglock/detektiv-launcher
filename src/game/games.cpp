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

// The supported games, and the parts of the Director engine that ask about
// them. Replaces detection.cpp and metaengine.cpp of the ScummVM engine.

#include "game/games.h"
#include "host/system.h"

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
	},
	{
		{
			"tkkg2", "",
			{ { "TKKG2_95.EX_", 0, "913a935918698c299c30b96b6b696ba2", 1705034 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 602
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

int g_running = 0;

// Linux shows the names of some CDs in small letters and tells them apart
static Common::FSNode findFile(const Common::FSNode &dir, const char *name) {
	const Common::FSNode file = dir.getChild(name);
	Common::FSList files;
	if (file.exists() || !dir.getChildren(files, Common::FSNode::kListFilesOnly))
		return file;
	for (const Common::FSNode &other : files) {
		if (other.getName().equalsIgnoreCase(name))
			return other;
	}
	return file;
}

const Director::DirectorGameDescription *identify(const Common::String &path) {
	const Common::FSNode dir(Common::Path(path, Common::Path::kNativeSeparator));
	if (!dir.isDirectory())
		return nullptr;

	for (const Director::DirectorGameDescription &game : Director::supportedGames) {
		const ADGameFileDescription &wanted = game.desc.filesDescriptions[0];
		const Common::FSNode program = findFile(dir, wanted.fileName);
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

const char *title(int number) {
	return number == 2 ? "TKKG 2: Tödliche Schokolade" : "TKKG 1: Katjas Geheimnis";
}

Status open(const Common::String &path) {
	g_running = 0;
	if (path.empty())
		return kNothingChosen;
	Host::System *system = static_cast<Host::System *>(g_system);
	system->unmountDisc();
	const Common::FSNode node(Common::Path(path, Common::Path::kNativeSeparator));
	if (!node.exists())
		return kNotFound;
	bool complete = true;
	if (!node.isDirectory() && !system->mountDisc(path, complete))
		return kNoDiscImage;
	if (!complete)
		return kIncomplete;
	const Common::FSNode dir(Common::Path(path, Common::Path::kNativeSeparator));
	for (int i = 1; i <= kGameCount && !g_running; i++) {
		if (findFile(dir, Common::String::format("TKKG%d_95.EX_", i).c_str()).exists() || findFile(dir, Common::String::format("TKKG%d_31.EX_", i).c_str()).exists())
			g_running = i;
	}
	if (const Director::DirectorGameDescription *game = identify(path)) {
		g_running = Common::String(game->desc.gameId) == "tkkg2" ? 2 : 1;
		return kPlayable;
	}
	return g_running ? kUnknownVersion : kNoGame;
}

const char *describe(Status status) {
	switch (status) {
	case kPlayable:       return "Bereit zum Spielen";
	case kNothingChosen:  return "Bitte wähle das Abbild deiner Spiel-CD aus.";
	case kNotFound:       return "Die Datei oder der Ordner ist nicht mehr da.";
	case kNoDiscImage:    return "Diese Datei ist kein lesbares CD-Abbild.";
	case kIncomplete:     return "Dieses CD-Abbild ist unvollständig.";
	case kNoGame:         return "Auf dieser CD ist weder TKKG 1 noch TKKG 2.";
	case kUnknownVersion: return "Diese Fassung des Spiels wird noch nicht unterstützt.";
	}
	return "";
}

}
