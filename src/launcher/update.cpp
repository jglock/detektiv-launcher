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


// The part of the updates that is the same on every system: reading what
// GitHub says about the latest release.

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#define SDL_MAIN_HANDLED

#include <string>

#include <SDL3/SDL.h>

#include "launcher/update.h"
#include "version.h"

#include "host/options.h"

#include "common/formats/json.h"
#include "common/ptr.h"

using Host::g_options;

namespace Launcher {

const char kUpdateReleases[] = "https://api.github.com/repos/jglock/detektiv-launcher/releases/latest";
static const char kDownloads[] = "https://github.com/";
// Every system takes only its own package
#ifdef WIN32
static const char kPackageEnd[] = "-Windows-x64.zip";
#elif defined(__linux__)
static const char kPackageEnd[] = "-Linux-x64.tar.gz";
#else
static const char kPackageEnd[] = "-macOS.zip";
#endif

bool Update::allowed() {
	const char *other = SDL_getenv("RECOMPLAUNCHER");
	return !other || !*other;
}

Common::String Update::version() {
	return strchr(kProgramVersion, '/') + 1;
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
	const Common::String name = "Detektiv-Launcher-v" + tag + kPackageEnd;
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
		if (_size <= 0 || _size > kMaxUpdateSize)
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

}
