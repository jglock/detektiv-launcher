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
	},
	{
		{
			"tkkg3", "",
			{ { "TKKG3_95.EX_", 0, "c5dcc31f2d26e29c18f87e0524eac70f", 1513532 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 602
	},
	{
		{
			"tkkg4", "",
			{ { "TKKG4_95.EX_", 0, "8d61eba98b5da877fe293e97cf0fcadd", 1513570 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 602
	},
	{
		{
			"tkkg5", "",
			{ { "TKKG5_32.ex_", 0, "4e86d530315553774f70ad9ad61e0c52", 1597094 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 650
	},
	{
		{
			"tkkg6", "",
			{ { "Tkkg6_32.exe", 0, "52239d8b9852067433fbce14928fe650", 1594089 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 650
	},
	{
		{
			"tkkg7", "",
			{ { "InData/TKKG 7.exe", 0, "96593e22c401be8551764b51f6f68c62", 1892382 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 702
	},
	{
		{
			"tkkg8", "",
			{ { "InData/TKKG 8.exe", 0, "3284e5212dee57129a32ba86367ce816", 2324424 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 800
	},
	{
		{
			"tkkg9", "",
			{ { "InData/TKKG 9.exe", 0, "3284e5212dee57129a32ba86367ce816", 2329244 }, AD_LISTEND },
			Common::EN_ANY, Common::kPlatformWindows, ADGF_NO_FLAGS, ""
		},
		GID_GENERIC, 800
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
	if (const char *slash = strchr(name, '/')) { // since part 7 the program lies in a folder
		Common::FSList folders;
		dir.getChildren(folders, Common::FSNode::kListDirectoriesOnly);
		for (const Common::FSNode &folder : folders) {
			if (folder.getName().equalsIgnoreCase(Common::String(name, slash)))
				return findFile(folder, slash + 1);
		}
		return Common::FSNode();
	}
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
	static const char *const titles[kGameCount] = {
		"TKKG 1: Katjas Geheimnis", "TKKG 2: Tödliche Schokolade", "TKKG 3: Der Schatz der Mayas",
		"TKKG 4: Das Rätsel der Villa Drachenkralle", "TKKG 5: Verrat an TKKG", "TKKG 6: Der Fälscherbande auf der Spur",
		"TKKG 7: Wer stoppt den Feuerteufel?", "TKKG 8: Das geheimnisvolle Testament", "TKKG 9: Voodoozauber"
	};
	return titles[number - 1];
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
		for (const char *name : { "TKKG%d_95.EX_", "TKKG%d_31.EX_", "TKKG%d_32.EX_", "TKKG%d_32.EXE", "InData/TKKG %d.exe" }) {
			if (findFile(dir, Common::String::format(name, i).c_str()).exists())
				g_running = i;
		}
	}
	if (const Director::DirectorGameDescription *game = identify(path)) {
		g_running = atoi(game->desc.gameId + 4);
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
	case kNoGame:         return "Auf dieser CD ist keiner der Teile 1 bis 9 von TKKG.";
	case kUnknownVersion: return "Diese Fassung des Spiels wird noch nicht unterstützt.";
	}
	return "";
}

}
