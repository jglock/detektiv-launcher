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

#ifndef TKKG_HOST_DISC_H
#define TKKG_HOST_DISC_H

#ifdef WIN32
#include "backends/fs/windows/windows-fs-factory.h"
#else
#include "backends/fs/posix/posix-fs-factory.h"
#endif

#include "common/array.h"
#include "common/fs.h"
#include "common/hashmap.h"
#include "common/ptr.h"

namespace Host {

/**
 * The files on a CD image (ISO 9660 with Joliet names).
 *
 * Reads plain images with 2048 bytes per sector (.iso) and raw ones that keep
 * the whole sector (.bin with .cue, .img, .mdf). The layout is found by looking
 * at the data, not at the file name.
 */
class DiscImage {
public:
	struct Entry {
		Common::String name;
		uint32 sector = 0;
		uint32 size = 0;
		bool directory = false;
	};
	typedef Common::Array<Entry> Directory;

	/** Opens an image; returns null if the file is none. */
	static DiscImage *open(const Common::String &path);

	/** The path the image was opened with. */
	const Common::String &getPath() const { return _path; }
	const Entry &getRoot() const { return _root; }
	const Directory &list(const Entry &directory);
	/** Finds a file or folder by its path on the disc, ignoring case. */
	bool find(const Common::String &path, Entry &result);
	Common::SeekableReadStream *read(const Entry &entry) const;
	/** False if the image ends before the last file does, as after a broken copy. */
	bool isComplete();

private:
	DiscImage(const Common::String &path, const Common::FSNode &file) : _path(path), _file(file) {}
	bool load();
	bool isComplete(const Entry &directory, int64 fileSize, int depth);
	bool readSectors(Common::SeekableReadStream &stream, uint32 sector, uint32 count, byte *dst) const;

	Common::String _path;
	Common::FSNode _file;      ///< the file with the sectors, for a .cue the one it names
	uint32 _sectorSize = 0;    ///< bytes per sector in the file
	uint32 _dataOffset = 0;    ///< where the 2048 bytes of data start in it
	bool _joliet = false;
	Entry _root;
	Common::HashMap<uint32, Directory> _directories;
};

/** The normal files of the computer, plus one CD image that looks like a folder. */
class FileSystem final : public FilesystemFactory {
public:
	AbstractFSNode *makeRootFileNode() const override { return files().makeRootFileNode(); }
	AbstractFSNode *makeCurrentDirectoryFileNode() const override { return files().makeCurrentDirectoryFileNode(); }
	AbstractFSNode *makeFileNodePath(const Common::String &path) const override;

	/** From now on the path of the image is a folder with the files on it. */
	void mount(DiscImage *image) { _image = Common::SharedPtr<DiscImage>(image); }

private:
	const FilesystemFactory &files() const { return _files; }

#ifdef WIN32
	WindowsFilesystemFactory _files;
#else
	POSIXFilesystemFactory _files;
#endif
	Common::SharedPtr<DiscImage> _image;
};

}

#endif
