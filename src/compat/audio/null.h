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

#ifndef TKKG_COMPAT_AUDIO_NULL_H
#define TKKG_COMPAT_AUDIO_NULL_H

// ScummVM lists the PC speaker as a music device in its menus. There are no
// such menus here, but pcspk.cpp still declares the entries.

#include "common/array.h"
#include "common/str.h"

#define REGISTER_PLUGIN_STATIC(ID, TYPE, PLUGINCLASS)

enum MusicType {
	MT_PCSPK,
	MT_PCJR
};

class NullMusicPlugin;

struct MusicDevice {
	MusicDevice(const NullMusicPlugin *plugin, const Common::String &name, MusicType type) {}
};

typedef Common::Array<MusicDevice> MusicDevices;

class NullMusicPlugin {
public:
	virtual ~NullMusicPlugin() {}
	virtual const char *getName() const = 0;
	virtual const char *getId() const = 0;
	virtual MusicDevices getDevices() const = 0;
};

#endif
