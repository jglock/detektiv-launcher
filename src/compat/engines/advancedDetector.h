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

#ifndef TKKG_COMPAT_ENGINES_ADVANCEDDETECTOR_H
#define TKKG_COMPAT_ENGINES_ADVANCEDDETECTOR_H

// The game description the Director engine reads, reduced from ScummVM's
// advanced detector. There is no detection by scanning folders here.

#include "common/scummsys.h"
#include "common/algorithm.h"
#include "common/array.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/gui_options.h"
#include "common/language.h"
#include "common/platform.h"

#include "engines/engine.h"

struct ADGameFileDescription {
	const char *fileName;
	uint16 fileType;
	const char *md5;
	uint32 fileSize;
};

#define AD_LISTEND {nullptr, 0, nullptr, 0}

// Same values as in ScummVM: the engine keeps its own flags in the lower 16 bits
enum ADGameFlags : uint {
	ADGF_NO_FLAGS    = 0u,
	ADGF_MACRESFORK  = (1u << 24),
	ADGF_DEMO        = (1u << 30)
};

struct ADGameDescription {
	const char *gameId;
	const char *extra;
	ADGameFileDescription filesDescriptions[14];
	Common::Language language;
	Common::Platform platform;
	uint32 flags;
	const char *guiOptions;
};

#define AD_GAME_DESCRIPTION_HELPERS(field)

#endif
