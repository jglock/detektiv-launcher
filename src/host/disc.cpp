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

#include "host/disc.h"

#include "backends/fs/abstract-fs.h"
#include "common/debug.h"
#include "common/endian.h"
#include "common/formats/cue.h"
#include "common/stream.h"
#include "common/textconsole.h"

namespace Host {

static const uint32 kSectorData = 2048;
static const uint32 kFirstDescriptor = 16;
static const uint32 kMaxDirectorySize = 4 * 1024 * 1024;

// --- Reading sectors --------------------------------------------------------

/**
 * A file on an image, which may keep headers and checksums between the data.
 * As with a file on the hard disk, a seek may go past the end: TKKG 8 and 9 do that.
 */
class RawSectorStream final : public Common::SeekableReadStream {
public:
	RawSectorStream(Common::SeekableReadStream *file, uint32 sectorSize, uint32 dataOffset, uint32 sector, uint32 size) :
		_file(file), _sectorSize(sectorSize), _dataOffset(dataOffset), _sector(sector), _size(size) {}
	~RawSectorStream() override { delete _file; }

	bool eos() const override { return _eos; }
	bool err() const override { return _err; }
	void clearErr() override { _eos = _err = false; }
	int64 pos() const override { return _pos; }
	int64 size() const override { return _size; }

	bool seek(int64 offset, int whence) override {
		if (whence == SEEK_CUR)
			offset += _pos;
		else if (whence == SEEK_END)
			offset += _size;
		if (offset < 0)
			return false;
		_pos = offset;
		_eos = false;
		return true;
	}

	uint32 read(void *dst, uint32 count) override {
		if (count > _size - _pos) {
			count = _pos < _size ? (uint32)(_size - _pos) : 0;
			_eos = true;
		}
		if (!count)
			return 0;
		if (_sectorSize == kSectorData) { // nothing between the data, read it in one piece
			const uint32 got = _file->seek((int64)_sector * kSectorData + _dataOffset + _pos) ? _file->read(dst, count) : 0;
			_err |= got != count;
			_pos += got;
			return got;
		}
		uint32 done = 0;
		while (done < count) {
			const uint32 number = (uint32)(_pos / kSectorData);
			if (number != _loaded) {
				if (!_file->seek((int64)(_sector + number) * _sectorSize + _dataOffset) ||
						_file->read(_buffer, kSectorData) != kSectorData) {
					_loaded = kNothing;
					_err = true;
					break;
				}
				_loaded = number;
			}
			const uint32 start = (uint32)(_pos % kSectorData);
			const uint32 part = MIN(count - done, kSectorData - start);
			memcpy((byte *)dst + done, _buffer + start, part);
			done += part;
			_pos += part;
		}
		return done;
	}

private:
	static const uint32 kNothing = 0xFFFFFFFF;

	Common::SeekableReadStream *_file;
	uint32 _sectorSize, _dataOffset, _sector, _size;
	int64 _pos = 0;
	uint32 _loaded = kNothing;
	bool _eos = false;
	bool _err = false;
	byte _buffer[kSectorData];
};

bool DiscImage::readSectors(Common::SeekableReadStream &stream, uint32 sector, uint32 count, byte *dst) const {
	for (uint32 i = 0; i < count; i++, dst += kSectorData) {
		if (!stream.seek((int64)(sector + i) * _sectorSize + _dataOffset) || stream.read(dst, kSectorData) != kSectorData)
			return false;
	}
	return true;
}

// --- Disc image -------------------------------------------------------------

DiscImage *DiscImage::open(const Common::String &path) {
	const Common::FSNode node(Common::Path(path, Common::Path::kNativeSeparator));
	if (!node.exists() || node.isDirectory())
		return nullptr;

	Common::Array<Common::FSNode> files;
	if (path.hasSuffixIgnoreCase(".cue")) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(node.createReadStream());
		if (!stream || stream->size() > 1024 * 1024)
			return nullptr;
		Common::CueSheet sheet(stream.get());
		for (const Common::CueSheet::CueFile &file : sheet.files()) {
			// Some sheets name the file with the folder it was in when it was made
			const char *name = file.name.c_str();
			for (const char *c = name; *c; c++) {
				if (*c == '/' || *c == '\\')
					name = c + 1;
			}
			files.push_back(node.getParent().getChild(name));
		}
	} else {
		files.push_back(node);
	}

	for (const Common::FSNode &file : files) {
		if (!file.exists() || file.isDirectory())
			continue;
		DiscImage *image = new DiscImage(path, file);
		if (image->load())
			return image;
		delete image;
	}
	return nullptr;
}

bool DiscImage::load() {
	static const struct {
		uint32 sectorSize, dataOffset;
	} layouts[] = {
		{ 2048, 0 }, { 2352, 16 }, { 2352, 24 }, { 2336, 8 }, { 2448, 16 }, { 2448, 24 }
	};

	Common::ScopedPtr<Common::SeekableReadStream> stream(_file.createReadStream());
	if (!stream)
		return false;

	byte sector[kSectorData];
	bool found = false;
	for (const auto &layout : layouts) {
		_sectorSize = layout.sectorSize;
		_dataOffset = layout.dataOffset;
		if (readSectors(*stream, kFirstDescriptor, 1, sector) && !memcmp(sector + 1, "CD001", 5)) {
			found = true;
			break;
		}
	}
	if (!found)
		return false;

	bool hasRoot = false;
	for (uint32 i = 0; i < 32; i++) {
		if (!readSectors(*stream, kFirstDescriptor + i, 1, sector) || memcmp(sector + 1, "CD001", 5) || sector[0] == 255)
			break;
		// Joliet keeps the long names: a second descriptor that announces UCS-2
		const bool joliet = sector[0] == 2 && sector[88] == '%' && sector[89] == '/' &&
			(sector[90] == '@' || sector[90] == 'C' || sector[90] == 'E');
		if ((sector[0] == 1 && !hasRoot) || (joliet && !_joliet)) {
			_joliet = joliet;
			_root.directory = true;
			_root.sector = READ_LE_UINT32(sector + 156 + 2);
			_root.size = READ_LE_UINT32(sector + 156 + 10);
			hasRoot = true;
		}
	}
	debug("Disc image: %u bytes per sector, %s names", _sectorSize, _joliet ? "Joliet" : "ISO 9660");
	return hasRoot;
}

const DiscImage::Directory &DiscImage::list(const Entry &directory) {
	if (_directories.contains(directory.sector))
		return _directories[directory.sector];

	Directory &result = _directories[directory.sector];
	Common::ScopedPtr<Common::SeekableReadStream> stream(_file.createReadStream());
	const uint32 sectors = (directory.size + kSectorData - 1) / kSectorData;
	if (!stream || directory.size > kMaxDirectorySize)
		return result;

	byte sector[kSectorData];
	bool continued = false;
	for (uint32 i = 0; i < sectors; i++) {
		if (!readSectors(*stream, directory.sector + i, 1, sector)) {
			warning("Disc image: cannot read sector %u", directory.sector + i);
			break;
		}
		// Records never cross sectors, a length of zero ends the sector
		for (uint32 pos = 0; pos + 33 < kSectorData && sector[pos]; pos += sector[pos]) {
			const byte *record = sector + pos;
			const uint32 nameSize = record[32];
			if (record[0] < 33 + nameSize || pos + record[0] > kSectorData)
				break;
			if (nameSize == 1 && record[33] <= 1)
				continue; // the folder itself and the one above

			const byte flags = record[25];
			if (continued && !result.empty()) {
				result.back().size += READ_LE_UINT32(record + 10); // next part of a very large file
				continued = (flags & 0x80) != 0;
				continue;
			}
			continued = (flags & 0x80) != 0;

			Common::U32String name;
			for (uint32 c = 0; c < nameSize; c += _joliet ? 2 : 1)
				name += _joliet && c + 1 < nameSize ? (Common::u32char_type_t)READ_BE_UINT16(record + 33 + c) : (Common::u32char_type_t)record[33 + c];
			const size_t version = name.findFirstOf((Common::u32char_type_t)';');
			if (version != Common::U32String::npos)
				name = name.substr(0, version);
			if (!name.empty() && name[name.size() - 1] == '.')
				name.deleteLastChar(); // ISO 9660 writes the dot even without an extension

			Entry entry;
			entry.name = name.encode();
			entry.sector = READ_LE_UINT32(record + 2) + record[1];
			entry.size = READ_LE_UINT32(record + 10);
			entry.directory = (flags & 2) != 0;
			if (!entry.name.empty())
				result.push_back(entry);
		}
	}
	return result;
}

bool DiscImage::find(const Common::String &path, Entry &result) {
	Entry current = _root;
	Common::String part;
	for (uint i = 0; i <= path.size(); i++) {
		if (i < path.size() && path[i] != '\\' && path[i] != '/') {
			part += path[i];
			continue;
		}
		if (part.empty())
			continue;
		if (!current.directory)
			return false;
		bool found = false;
		for (const Entry &entry : list(current)) {
			if (entry.name.equalsIgnoreCase(part)) {
				current = Entry(entry);
				found = true;
				break;
			}
		}
		if (!found)
			return false;
		part.clear();
	}
	result = current;
	return true;
}

Common::SeekableReadStream *DiscImage::read(const Entry &entry) const {
	// Every stream has its own file, since sounds are read in the audio thread
	Common::SeekableReadStream *file = _file.createReadStream();
	if (!file)
		return nullptr;
	const int64 start = (int64)entry.sector * _sectorSize + _dataOffset;
	const int64 lastSector = entry.size ? (entry.size - 1) / kSectorData : 0;
	if (start + lastSector * _sectorSize + (entry.size ? (entry.size - 1) % kSectorData + 1 : 0) > file->size()) {
		warning("Disc image: %s is cut off", entry.name.c_str());
		delete file;
		return nullptr;
	}
	return new RawSectorStream(file, _sectorSize, _dataOffset, entry.sector, entry.size);
}

bool DiscImage::isComplete() {
	Common::ScopedPtr<Common::SeekableReadStream> stream(_file.createReadStream());
	return stream && isComplete(_root, stream->size(), 0);
}

bool DiscImage::isComplete(const Entry &directory, int64 fileSize, int depth) {
	if ((int64)(directory.sector + (directory.size + kSectorData - 1) / kSectorData) * _sectorSize > fileSize)
		return false;
	for (const Entry &entry : list(directory)) {
		if (entry.directory) {
			if (depth < 8 && !isComplete(entry, fileSize, depth + 1)) // ISO 9660 allows eight levels
				return false;
		} else if (entry.size) {
			const int64 last = (int64)(entry.sector + (entry.size - 1) / kSectorData) * _sectorSize + _dataOffset;
			if (last + (entry.size - 1) % kSectorData >= fileSize)
				return false;
		}
	}
	return true;
}

// --- Files and folders on the image -----------------------------------------

static const char kSeparator = Common::Path::kNativeSeparator;

class DiscNode final : public AbstractFSNode {
public:
	DiscNode(const Common::SharedPtr<DiscImage> &image, const Common::String &path) : _image(image) {
		// Keep the path in one form: single separators, none at either end
		for (uint i = 0; i < path.size(); i++) {
			const char c = path[i] == '/' || path[i] == '\\' ? kSeparator : path[i];
			if (c != kSeparator || (!_path.empty() && _path.lastChar() != kSeparator))
				_path += c;
		}
		if (!_path.empty() && _path.lastChar() == kSeparator)
			_path.deleteLastChar();
		_exists = _image->find(_path, _entry);
	}

	bool exists() const override { return _exists; }
	bool isDirectory() const override { return _exists && _entry.directory; }
	bool isReadable() const override { return _exists; }
	bool isWritable() const override { return false; }
	Common::U32String getDisplayName() const override { return getName().decode(); }
	Common::String getName() const override {
		return _path.empty() ? lastPathComponent(_image->getPath(), kSeparator) : lastPathComponent(_path, kSeparator);
	}
	Common::String getPath() const override {
		return _path.empty() ? _image->getPath() : _image->getPath() + kSeparator + _path;
	}

	bool getChildren(AbstractFSList &list, ListMode mode, bool hidden) const override {
		if (!isDirectory())
			return false;
		for (const DiscImage::Entry &entry : _image->list(_entry)) {
			if (mode == Common::FSNode::kListAll || entry.directory == (mode == Common::FSNode::kListDirectoriesOnly))
				list.push_back(getChild(entry.name));
		}
		return true;
	}

	Common::SeekableReadStream *createReadStream() override {
		return _exists && !_entry.directory ? _image->read(_entry) : nullptr;
	}
	Common::SeekableWriteStream *createWriteStream(bool atomic) override { return nullptr; }
	bool createDirectory() override { return false; }

protected:
	AbstractFSNode *getChild(const Common::String &name) const override {
		return new DiscNode(_image, _path + kSeparator + name);
	}
	AbstractFSNode *getParent() const override {
		uint end = _path.size();
		while (end > 0 && _path[end - 1] != kSeparator)
			end--;
		return new DiscNode(_image, _path.substr(0, end));
	}

private:
	Common::SharedPtr<DiscImage> _image;
	Common::String _path;
	DiscImage::Entry _entry;
	bool _exists;
};

AbstractFSNode *FileSystem::makeFileNodePath(const Common::String &path) const {
	if (_image) {
		const Common::String &root = _image->getPath();
		if (path.hasPrefixIgnoreCase(root) &&
				(path.size() == root.size() || path[root.size()] == '\\' || path[root.size()] == '/'))
			return new DiscNode(_image, path.substr(root.size()));
	}
	return files().makeFileNodePath(path);
}

}
