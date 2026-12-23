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
#define SDL_MAIN_HANDLED

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <shellapi.h>
#include <winhttp.h>
#undef ARRAYSIZE

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "launcher/update.h"
#include "version.h"

#include "host/options.h"
#include "host/window.h"

#include "common/archive.h"
#include "common/compression/unzip.h"
#include "common/formats/json.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/textconsole.h"

using Host::g_options;

namespace Launcher {

static const char kReleases[] = "https://api.github.com/repos/jglock/tkkg-launcher/releases/latest";
static const char kDownloads[] = "https://github.com/";
static const wchar_t kExe[] = L"TKKG-Launcher.exe";
static const wchar_t kLibrary[] = L"SDL3.dll";
static const wchar_t kTemporary[] = L"tkkg-update-temp";
static const wchar_t kInUse[] = L"\\in-arbeit";
static const wchar_t kPackage[] = L"\\paket.zip";
static const wchar_t kUnpacked[] = L"\\neu";
static const int64 kMaxPackage = 300 * 1000 * 1000;
static const size_t kMaxAnswer = 4 * 1000 * 1000;

// The worker thread uses only std and Windows, since the classes of ScummVM are
// not made for threads.

static std::wstring wide(const std::string &text) {
	const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0);
	std::wstring result(size, L'\0');
	if (size)
		MultiByteToWideChar(CP_UTF8, 0, text.data(), (int)text.size(), &result[0], size);
	return result;
}

static std::string narrow(const std::wstring &text) {
	const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), nullptr, 0, nullptr, nullptr);
	std::string result(size, '\0');
	if (size)
		WideCharToMultiByte(CP_UTF8, 0, text.data(), (int)text.size(), &result[0], size, nullptr, nullptr);
	return result;
}

static std::wstring ownProgram() {
	std::vector<wchar_t> path(32768);
	const DWORD size = GetModuleFileNameW(nullptr, path.data(), (DWORD)path.size());
	return std::wstring(path.data(), size);
}

static std::wstring folderOf(const std::wstring &path) {
	return path.substr(0, path.find_last_of(L"\\/"));
}

static std::wstring nameOf(const std::wstring &path) {
	return path.substr(path.find_last_of(L"\\/") + 1);
}

static bool same(const std::wstring &a, const std::wstring &b) {
	return CompareStringOrdinal(a.c_str(), -1, b.c_str(), -1, TRUE) == CSTR_EQUAL;
}

static bool createFolder(const std::wstring &path) {
	return CreateDirectoryW(path.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
}

/** Files below a folder, relative to it. Links are not followed. */
static void listFiles(const std::wstring &root, const std::wstring &below, std::vector<std::wstring> &files, std::vector<std::wstring> &folders) {
	WIN32_FIND_DATAW found;
	HANDLE search = FindFirstFileW((root + L"\\" + below + L"*").c_str(), &found);
	if (search == INVALID_HANDLE_VALUE)
		return;
	do {
		const std::wstring name = found.cFileName;
		if (name == L"." || name == L"..")
			continue;
		if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
			files.push_back(below + name);
		} else {
			folders.push_back(below + name);
			if (!(found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
				listFiles(root, below + name + L"\\", files, folders);
		}
	} while (FindNextFileW(search, &found));
	FindClose(search);
}

static bool deleteFile(const std::wstring &path) {
	return DeleteFileW(path.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
}

static bool removeTemporary(const std::wstring &folder) {
	if (GetFileAttributesW(folder.c_str()) == INVALID_FILE_ATTRIBUTES)
		return true;
	// These two are locked while another launcher or the installation needs the folder
	if (!deleteFile(folder + kInUse) || !deleteFile(folder + kUnpacked + L"\\" + kExe))
		return false;
	std::vector<std::wstring> files, folders;
	listFiles(folder, L"", files, folders);
	for (const std::wstring &file : files)
		deleteFile(folder + L"\\" + file);
	for (size_t i = folders.size(); i-- > 0;)
		RemoveDirectoryW((folder + L"\\" + folders[i]).c_str());
	return RemoveDirectoryW(folder.c_str()) != 0;
}

struct Sha256 {
	BCRYPT_ALG_HANDLE algorithm = nullptr;
	BCRYPT_HASH_HANDLE hash = nullptr;
	Sha256() {
		if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) == 0)
			BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0);
	}
	~Sha256() {
		if (hash)
			BCryptDestroyHash(hash);
		if (algorithm)
			BCryptCloseAlgorithmProvider(algorithm, 0);
	}
	bool add(const char *data, DWORD size) {
		return hash && BCryptHashData(hash, (PUCHAR)data, size, 0) == 0;
	}
	std::string finish() {
		UCHAR sum[32];
		if (!hash || BCryptFinishHash(hash, sum, sizeof(sum), 0) != 0)
			return "";
		std::string text;
		for (UCHAR value : sum) {
			text += "0123456789abcdef"[value >> 4];
			text += "0123456789abcdef"[value & 15];
		}
		return text;
	}
};

struct Internet {
	HINTERNET handle;
	explicit Internet(HINTERNET h) : handle(h) {}
	~Internet() {
		if (handle)
			WinHttpCloseHandle(handle);
	}
	operator HINTERNET() const { return handle; }
};

/** Fetches an address piece by piece. Returns the HTTP status, 0 without a complete answer. */
template<typename Sink>
static int fetch(const std::string &address, Sink sink) {
	const std::wstring url = wide(address);
	URL_COMPONENTS parts;
	memset(&parts, 0, sizeof(parts));
	parts.dwStructSize = sizeof(parts);
	parts.dwHostNameLength = parts.dwUrlPathLength = parts.dwExtraInfoLength = (DWORD)-1;
	if (!WinHttpCrackUrl(url.c_str(), 0, 0, &parts))
		return 0;
	const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
	const std::wstring path = std::wstring(parts.lpszUrlPath, parts.dwUrlPathLength) + std::wstring(parts.lpszExtraInfo, parts.dwExtraInfoLength);

	// GitHub wants a name from every program
	Internet session(WinHttpOpen(wide(kProgramVersion).c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
	if (!session)
		return 0;
	WinHttpSetTimeouts(session, 10000, 10000, 15000, 15000);
	Internet connection(WinHttpConnect(session, host.c_str(), parts.nPort, 0));
	if (!connection)
		return 0;
	Internet request(WinHttpOpenRequest(connection, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
	                                    parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0));
	DWORD status = 0, size = sizeof(status);
	if (!request || !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
	    || !WinHttpReceiveResponse(request, nullptr)
	    || !WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
		return 0;
	if (status != 200)
		return (int)status;
	std::vector<char> buffer(65536);
	for (;;) {
		DWORD read = 0;
		if (!WinHttpReadData(request, buffer.data(), (DWORD)buffer.size(), &read))
			return 0;
		if (!read)
			return 200;
		if (!sink(buffer.data(), read))
			return 0;
	}
}

// --- Worker thread --------------------------------------------------------------

enum Kind {
	kCleanUp,
	kLook,
	kLoad
};

/** Shared with the worker thread, which may outlive the launcher window. */
struct Update::Job {
	struct Shared {
		std::mutex mutex;
		std::atomic<bool> abandoned{false};
		std::atomic<int> progress{0};
		bool finished = false;
		// Order
		Kind kind = kCleanUp;
		uint32 event = 0;
		std::wstring folder;
		std::string url, digest;
		int64 size = 0;
		// Result
		int status = 0;
		bool good = false;
		std::string answer, message;

		void tell() {
			if (abandoned)
				return;
			SDL_Event e;
			SDL_zero(e);
			e.type = event;
			SDL_PushEvent(&e);
		}
		void run();
		void load();
	};
	std::shared_ptr<Shared> shared = std::make_shared<Shared>();
	HANDLE inUse = INVALID_HANDLE_VALUE; ///< keeps other launchers from cleaning up
};

void Update::Job::Shared::load() {
	const HANDLE file = CreateFileW((folder + kPackage).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE) {
		message = "Das Update lässt sich nicht speichern.";
		return;
	}
	Sha256 hash;
	int64 done = 0;
	bool written = true;
	status = fetch(url, [&](const char *data, DWORD count) {
		DWORD wrote = 0;
		done += count;
		if (abandoned || done > size)
			return false;
		written = WriteFile(file, data, count, &wrote, nullptr) && wrote == count;
		if (!written || !hash.add(data, count))
			return false;
		const int percent = (int)(done * 100 / size);
		if (percent != progress.exchange(percent))
			tell();
		return true;
	});
	CloseHandle(file);
	if (!written)
		message = "Das Update lässt sich nicht speichern. Ist noch genug Platz frei?";
	else if (status != 200 || done != size)
		message = "Das Update wurde nicht vollständig geladen. Bitte versuche es später noch einmal.";
	else if (hash.finish() != digest)
		message = "Das geladene Update ist beschädigt und wurde nicht installiert.";
	else
		good = true;
}

void Update::Job::Shared::run() {
	if (kind == kLoad) {
		load();
	} else {
		// The program that installed an update may need a moment to end
		for (int i = 0; i < 20 && !removeTemporary(folder) && !abandoned; i++)
			Sleep(100);
		if (kind == kLook) {
			status = fetch(url, [&](const char *data, DWORD count) {
				answer.append(data, count);
				return !abandoned && answer.size() <= kMaxAnswer;
			});
		}
	}
	{
		std::lock_guard<std::mutex> lock(mutex);
		finished = true;
	}
	tell();
}

// --- Launcher side ----------------------------------------------------------------

Update::Update(uint32 event) : _job(new Job) {
	_job->shared->event = event;
}

Update::~Update() {
	_job->shared->abandoned = true;
	if (_job->inUse != INVALID_HANDLE_VALUE)
		CloseHandle(_job->inUse);
	delete _job;
}

bool Update::allowed() {
	const char *other = SDL_getenv("RECOMPLAUNCHER");
	return !other || !*other;
}

Common::String Update::version() {
	return strchr(kProgramVersion, '/') + 1;
}

int Update::progress() const {
	return _job->shared->progress;
}

void Update::start(int kind) {
	const uint32 event = _job->shared->event;
	_job->shared = std::make_shared<Job::Shared>();
	Job::Shared &job = *_job->shared;
	job.event = event;
	job.kind = (Kind)kind;
	job.folder = folderOf(ownProgram()) + L"\\" + kTemporary;
	if (kind == kLoad) {
		job.url = _url.c_str();
		job.digest = _digest.c_str();
		job.size = _size;
	} else {
		job.url = g_options.updateUrl.empty() ? kReleases : g_options.updateUrl.c_str();
	}
	_busy = true;
	std::shared_ptr<Job::Shared> *own = new std::shared_ptr<Job::Shared>(_job->shared);
	SDL_Thread *thread = SDL_CreateThread([](void *data) -> int {
		std::unique_ptr<std::shared_ptr<Job::Shared> > shared((std::shared_ptr<Job::Shared> *)data);
		(*shared)->run();
		return 0;
	}, "Update", own);
	if (thread) {
		SDL_DetachThread(thread);
	} else {
		delete own;
		job.finished = true;
		job.message = "Das Update lässt sich nicht laden.";
		job.tell();
	}
}

void Update::check(bool look) {
	if (_busy || !allowed())
		return;
	if (_job->inUse != INVALID_HANDLE_VALUE) {
		// Left from a download that failed
		CloseHandle(_job->inUse);
		_job->inUse = INVALID_HANDLE_VALUE;
	}
	if (look)
		_state = kChecking;
	start(look ? kLook : kCleanUp);
}

void Update::load() {
	if (_busy || !allowed() || _state != kAvailable)
		return;
	const std::wstring folder = folderOf(ownProgram()) + L"\\" + kTemporary;
	if (_job->inUse == INVALID_HANDLE_VALUE && createFolder(folder))
		_job->inUse = CreateFileW((folder + kInUse).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
	_state = kLoading;
	if (_job->inUse == INVALID_HANDLE_VALUE) {
		// Tell the player on the same way as any other failure
		_job->shared->message = "Das Update kann nicht gespeichert werden. Entweder läuft schon ein Update, oder der Ordner "
		                        "des Launchers ist schreibgeschützt. Dann verschiebe ihn zum Beispiel in deine Dokumente.";
		_job->shared->kind = kLoad;
		_job->shared->good = false;
		_job->shared->finished = true;
		_busy = true;
		_job->shared->tell();
		return;
	}
	start(kLoad);
}

/** Compares versions such as 1.10.0 and v1.9; anything else counts as not newer. */
static bool newer(const char *a, const char *b) {
	for (int i = 0; i < 4; i++) {
		char *endA, *endB;
		const unsigned long numberA = strtoul(a, &endA, 10), numberB = strtoul(b, &endB, 10);
		if (numberA != numberB)
			return numberA > numberB;
		a = *endA == '.' ? endA + 1 : "";
		b = *endB == '.' ? endB + 1 : "";
	}
	return false;
}

static Common::String textOf(const Common::JSONObject &object, const char *key) {
	const Common::JSONObject::const_iterator found = object.find(key);
	return found != object.end() && found->_value->isString() ? found->_value->asString() : Common::String();
}

void Update::readRelease(const std::string &answer) {
	Common::ScopedPtr<Common::JSONValue> json(Common::JSON::parse(answer.c_str()));
	_state = kCheckFailed;
	if (!json || !json->isObject())
		return;
	const Common::JSONObject &release = json->asObject();
	Common::String tag = textOf(release, "tag_name");
	if (tag.hasPrefix("v"))
		tag.deleteChar(0);
	if (tag.empty() || strspn(tag.c_str(), "0123456789.") != tag.size() || tag.size() > 20)
		return;
	if (tag == version()) {
		_notes = textOf(release, "body");
		_notesVersion = tag;
	}
	if (!newer(tag.c_str(), version().c_str())) {
		_state = kCurrent;
		return;
	}
	const Common::JSONObject::const_iterator assets = release.find("assets");
	if (assets == release.end() || !assets->_value->isArray())
		return;
	const Common::String name = "TKKG-Launcher-v" + tag + "-Windows-x64.zip";
	for (const Common::JSONValue *value : assets->_value->asArray()) {
		if (!value->isObject() || textOf(value->asObject(), "name") != name)
			continue;
		const Common::JSONObject &asset = value->asObject();
		const Common::JSONObject::const_iterator size = asset.find("size");
		const Common::String url = textOf(asset, "browser_download_url");
		const Common::String digest = textOf(asset, "digest");
		if (size == asset.end() || !size->_value->isIntegerNumber() || !digest.hasPrefix("sha256:") || digest.size() != 7 + 64
		    || (g_options.updateUrl.empty() && !url.hasPrefix(kDownloads)))
			return;
		_size = size->_value->asIntegerNumber();
		if (_size <= 0 || _size > kMaxPackage)
			return;
		_url = url;
		_digest = digest.substr(7);
		_digest.toLowercase();
		_newVersion = tag;
		_notes = textOf(release, "body");
		_notesVersion = tag;
		_state = kAvailable;
		return;
	}
	// The files of a new release appear a little later than the release itself
	_state = kCurrent;
}

Common::String Update::poll() {
	Job::Shared &job = *_job->shared;
	{
		std::lock_guard<std::mutex> lock(job.mutex);
		if (!_busy || !job.finished)
			return "";
	}
	_busy = false;
	switch (job.kind) {
	case kLook:
		// Without any release GitHub answers 404
		if (job.status == 200)
			readRelease(job.answer);
		else
			_state = job.status == 404 ? kCurrent : kCheckFailed;
		if (_state == kCheckFailed)
			warning("Update check failed, status %d", job.status);
		break;
	case kLoad:
		_state = job.good ? kLoaded : kAvailable;
		return job.message.c_str();
	default:
		break;
	}
	return "";
}

/** Writes one file of the package. Only plain names below the folder are allowed. */
static bool unpack(const Common::ArchiveMember &member, const std::wstring &folder) {
	const Common::String name = member.getPathInArchive().toString('/');
	const std::wstring path = wide(name.c_str());
	std::wstring target = folder, part;
	std::vector<std::wstring> parts;
	for (size_t i = 0; i <= path.size(); i++) {
		if (i < path.size() && path[i] != L'/') {
			part += path[i];
			continue;
		}
		if (part.empty() || part.find_first_of(L"\\:*?\"<>|") != std::wstring::npos || part.back() == L'.' || part.back() == L' ')
			return false;
		parts.push_back(part);
		part.clear();
	}
	// The folder of the player is none of our business
	if (same(parts[0], L"spielstaende") || same(parts[0], kTemporary))
		return false;
	for (size_t i = 0; i + 1 < parts.size(); i++) {
		target += L"\\" + parts[i];
		if (!createFolder(target))
			return false;
	}
	target += L"\\" + parts.back();

	Common::ScopedPtr<Common::SeekableReadStream> stream(member.createReadStream());
	if (!stream || stream->size() > kMaxPackage)
		return false;
	std::vector<char> data((size_t)stream->size() + 1);
	const uint32 size = stream->read(data.data(), (uint32)stream->size());
	if (size != stream->size())
		return false;
	const HANDLE file = CreateFileW(target.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE)
		return false;
	DWORD wrote = 0;
	const bool good = WriteFile(file, data.data(), size, &wrote, nullptr) && wrote == size;
	return CloseHandle(file) && good;
}

/** Quotes an argument the way CommandLineToArgvW reads it. */
static std::wstring quote(const std::wstring &argument) {
	std::wstring result = L"\"";
	size_t slashes = 0;
	for (const wchar_t c : argument) {
		if (c == L'"')
			result.append(slashes + 1, L'\\');
		slashes = c == L'\\' ? slashes + 1 : 0;
		result += c;
	}
	return result.append(slashes, L'\\') + L"\"";
}

static bool startProgram(const std::wstring &program, const std::vector<std::wstring> &arguments) {
	std::wstring line = quote(program);
	for (const std::wstring &argument : arguments)
		line += L" " + quote(argument);
	std::vector<wchar_t> buffer(line.begin(), line.end());
	buffer.push_back(L'\0');
	STARTUPINFOW startup;
	memset(&startup, 0, sizeof(startup));
	startup.cb = sizeof(startup);
	PROCESS_INFORMATION process;
	if (!CreateProcessW(program.c_str(), buffer.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process))
		return false;
	CloseHandle(process.hThread);
	CloseHandle(process.hProcess);
	return true;
}

Common::String Update::install() {
	const std::wstring program = ownProgram();
	const std::wstring folder = folderOf(program) + L"\\" + kTemporary;
	const std::wstring unpacked = folder + kUnpacked;
	const char *const damaged = "Das Update lässt sich nicht entpacken und wurde nicht installiert.";
	_state = kAvailable;

	// Remains of an attempt that failed a moment ago
	std::vector<std::wstring> files, folders;
	listFiles(unpacked, L"", files, folders);
	for (const std::wstring &file : files)
		deleteFile(unpacked + L"\\" + file);
	if (!createFolder(unpacked))
		return damaged;
	{
		const Common::String package = narrow(folder + kPackage).c_str();
		Common::ScopedPtr<Common::Archive> archive(Common::makeZipArchive(Common::FSNode(Common::Path(package, Common::Path::kNativeSeparator))));
		if (!archive)
			return damaged;
		Common::ArchiveMemberList members;
		archive->listMembers(members);
		for (const Common::ArchiveMemberPtr &member : members) {
			if (!unpack(*member, unpacked)) {
				warning("Cannot unpack %s", member->getPathInArchive().toString('/').c_str());
				return damaged;
			}
		}
	}
	if (GetFileAttributesW((unpacked + L"\\" + kExe).c_str()) == INVALID_FILE_ATTRIBUTES
	    || GetFileAttributesW((unpacked + L"\\" + kLibrary).c_str()) == INVALID_FILE_ATTRIBUTES)
		return damaged;

	std::vector<std::wstring> arguments;
	arguments.push_back(L"--install-update");
	arguments.push_back(program);
	arguments.push_back(std::to_wstring(GetCurrentProcessId()));
	int count = 0;
	wchar_t **own = CommandLineToArgvW(GetCommandLineW(), &count);
	for (int i = 1; i < count; i++)
		arguments.push_back(own[i]);
	LocalFree(own);
	if (!startProgram(unpacked + L"\\" + kExe, arguments))
		return "Das neue Programm lässt sich nicht starten. Das Update wurde nicht installiert.";
	return "";
}

// --- Installation by the new program ----------------------------------------------

/** Waits until a file is no longer in use, for example by a second launcher. */
static bool waitUntilFree(const std::wstring &path) {
	for (int i = 0; i < 100; i++) {
		const HANDLE file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE | DELETE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
		                                nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (file != INVALID_HANDLE_VALUE) {
			CloseHandle(file);
			return true;
		}
		if (GetLastError() == ERROR_FILE_NOT_FOUND)
			return true;
		Sleep(100);
	}
	return false;
}

/** Puts a file in place in one step, so that there is always the old or the new one. */
static bool replaceFile(const std::wstring &source, const std::wstring &target, const std::wstring &copy) {
	if (!CopyFileW(source.c_str(), copy.c_str(), FALSE))
		return false;
	const HANDLE file = CreateFileW(copy.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (file == INVALID_HANDLE_VALUE)
		return false;
	const bool flushed = FlushFileBuffers(file) != 0;
	CloseHandle(file);
	if (!flushed)
		return false;
	// Virus scanners like to hold new files for a moment
	for (int i = 0; i < 50; i++) {
		if (MoveFileExW(copy.c_str(), target.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
			return true;
		Sleep(100);
	}
	return false;
}

static bool replaceAll(const std::wstring &source, const std::wstring &program) {
	const std::wstring target = folderOf(program);
	if (!waitUntilFree(program) || !waitUntilFree(target + L"\\" + kLibrary))
		return false;
	std::vector<std::wstring> files, folders;
	listFiles(source, L"", files, folders);
	for (const std::wstring &folder : folders) {
		if (!createFolder(target + L"\\" + folder))
			return false;
	}
	const std::wstring copy = folderOf(source) + L"\\kopie";
	for (const std::wstring &file : files) {
		if (!same(file, kExe) && !same(file, kLibrary) && !replaceFile(source + L"\\" + file, target + L"\\" + file, copy))
			return false;
	}
	// The old program runs with a newer SDL3, so an interruption between these two does no harm
	return replaceFile(source + L"\\" + kLibrary, target + L"\\" + kLibrary, copy)
		&& replaceFile(source + L"\\" + kExe, program, copy);
}

int installUpdate(const Common::StringArray &args) {
	if (args.size() < 4)
		return 2;
	const std::wstring program = wide(args[2].c_str());
	const std::wstring source = folderOf(ownProgram());
	// Only as part of an update, never from any other folder
	if (!same(source, folderOf(program) + L"\\" + kTemporary + kUnpacked) || !same(nameOf(ownProgram()), kExe))
		return 2;

	const HANDLE before = OpenProcess(SYNCHRONIZE, FALSE, strtoul(args[3].c_str(), nullptr, 10));
	if (before) {
		WaitForSingleObject(before, 30000);
		CloseHandle(before);
	}
	const bool good = replaceAll(source, program);
	if (!good) {
		Host::showError("Das Update konnte nicht installiert werden. Vielleicht ist der TKKG Launcher noch einmal geöffnet, "
		                "oder der Ordner ist schreibgeschützt.\n\nDie bisherige Version startet jetzt wieder. "
		                "Deine Spielstände sind unverändert.");
	}
	std::vector<std::wstring> arguments;
	for (uint i = 4; i < args.size(); i++)
		arguments.push_back(wide(args[i].c_str()));
	return startProgram(program, arguments) && good ? 0 : 1;
}

}
