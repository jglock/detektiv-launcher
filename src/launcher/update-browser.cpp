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


// Updates on macOS and Linux: the launcher looks for them and lets the browser
// load the package. An app from the internet that is not signed by Apple cannot
// replace itself reliably, so the player does that. On Linux the folder can be
// anywhere, so it works the same way there.

#ifndef WIN32

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#define SDL_MAIN_HANDLED

#include <curl/curl.h>
#ifdef __linux__
#include <dlfcn.h>
#endif

#include <atomic>
#include <memory>
#include <mutex>
#include <string>

#include <SDL3/SDL.h>

#include "launcher/update.h"
#include "version.h"

#include "host/options.h"

#include "common/debug.h"
#include "common/textconsole.h"

using Host::g_options;

namespace Launcher {

/** Shared with the worker thread, which may outlive the launcher window. */
struct Update::Job {
	struct Shared {
		std::mutex mutex;
		std::atomic<bool> abandoned{false};
		bool finished = false;
		uint32 event = 0;
		std::string url;
		int status = 0;      ///< HTTP status, 0 without a complete answer
		std::string answer;

		void tell() {
			if (abandoned)
				return;
			SDL_Event e;
			SDL_zero(e);
			e.type = event;
			SDL_PushEvent(&e);
		}
		void run();
	};
	std::shared_ptr<Shared> shared = std::make_shared<Shared>();
};

static size_t receive(char *data, size_t size, size_t count, void *user) {
	std::string &answer = *(std::string *)user;
	if (answer.size() + size * count > kMaxUpdateAnswer)
		return 0;
	answer.append(data, size * count);
	return size * count;
}

#ifdef __linux__
// Every distribution has libcurl, but under different names and with different
// symbol versions. Without it the launcher works, it only finds no updates.
struct Curl {
	decltype(&::curl_global_init) globalInit = nullptr;
	decltype(&::curl_easy_init) init = nullptr;
	decltype(&::curl_easy_setopt) setopt = nullptr;
	decltype(&::curl_easy_perform) perform = nullptr;
	decltype(&::curl_easy_getinfo) getinfo = nullptr;
	decltype(&::curl_easy_cleanup) cleanup = nullptr;
	bool loaded = false;

	Curl() {
		void *library = nullptr;
		for (const char *name : { "libcurl.so.4", "libcurl-gnutls.so.4", "libcurl-nss.so.4" }) {
			library = dlopen(name, RTLD_NOW | RTLD_LOCAL);
			if (library)
				break;
		}
		if (!library)
			return;
		loaded = find(library, "curl_global_init", globalInit) && find(library, "curl_easy_init", init)
			&& find(library, "curl_easy_setopt", setopt) && find(library, "curl_easy_perform", perform)
			&& find(library, "curl_easy_getinfo", getinfo) && find(library, "curl_easy_cleanup", cleanup);
	}

private:
	template<class T>
	static bool find(void *library, const char *name, T &function) {
		function = (T)dlsym(library, name);
		return function != nullptr;
	}
};

static const Curl &library() {
	static const Curl curl;
	return curl;
}

// The macros of curl.h that check the arguments would hide these names
#undef curl_easy_setopt
#undef curl_easy_getinfo
#define curl_global_init library().globalInit
#define curl_easy_init library().init
#define curl_easy_setopt library().setopt
#define curl_easy_perform library().perform
#define curl_easy_getinfo library().getinfo
#define curl_easy_cleanup library().cleanup
#endif

void Update::Job::Shared::run() {
#ifdef __linux__
	CURL *curl = library().loaded ? curl_easy_init() : nullptr;
#else
	CURL *curl = curl_easy_init();
#endif
	if (curl) {
		curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
		curl_easy_setopt(curl, CURLOPT_USERAGENT, kProgramVersion); // GitHub wants a name from every program
		curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
		curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
		curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
		curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, receive);
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &answer);
		long code = 0;
		if (curl_easy_perform(curl) == CURLE_OK)
			curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
		status = (int)code;
		curl_easy_cleanup(curl);
	}
	{
		std::lock_guard<std::mutex> lock(mutex);
		finished = true;
	}
	tell();
}

Update::Update(uint32 event) : _job(new Job) {
	_job->shared->event = event;
#ifdef __linux__
	if (!library().loaded) {
		warning("libcurl not found, no search for updates");
		return;
	}
#endif
	curl_global_init(CURL_GLOBAL_DEFAULT);
}

Update::~Update() {
	_job->shared->abandoned = true;
	delete _job;
}

int Update::progress() const {
	return 0;
}

void Update::check(bool look) {
	if (_busy || !allowed() || !look)
		return;
	const uint32 event = _job->shared->event;
	_job->shared = std::make_shared<Job::Shared>();
	_job->shared->event = event;
	_job->shared->url = g_options.updateUrl.empty() ? kUpdateReleases : g_options.updateUrl.c_str();
	_state = kChecking;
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
		_job->shared->finished = true;
		_job->shared->tell();
	}
}

Common::String Update::poll() {
	Job::Shared &job = *_job->shared;
	{
		std::lock_guard<std::mutex> lock(job.mutex);
		if (!_busy || !job.finished)
			return "";
	}
	_busy = false;
	// Without any release GitHub answers 404
	if (job.status == 200)
		readRelease(job.answer);
	else
		_state = job.status == 404 ? kCurrent : kCheckFailed;
	if (_state == kCheckFailed)
		warning("Update check failed, status %d", job.status);
	return "";
}

void Update::load() {
	if (_busy || !allowed() || _state != kAvailable)
		return;
	debug("Update: %s", _url.c_str());
	if (!g_options.launcherInput.empty())
		return; // a test must not open the browser
	if (SDL_OpenURL(_url.c_str())) {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Detektiv Launcher",
			"Dein Browser lädt jetzt die neue Version.\n\n"
#ifdef __linux__
			"Beende danach den Detektiv Launcher, entpacke die geladene Datei und nimm ab jetzt den neuen Ordner. "
#else
			"Beende danach den Detektiv Launcher, öffne die geladene ZIP-Datei und ersetze die alte App durch die neue. "
			"Beim ersten Start musst du sie wieder in den Systemeinstellungen freigeben, wie in der Anleitung beschrieben. "
#endif
			"Deine Spielstände bleiben erhalten.", nullptr);
	} else {
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Detektiv Launcher", "Der Browser lässt sich nicht öffnen.", nullptr);
	}
}

Common::String Update::install() {
	return "";
}

int installUpdate(const Common::StringArray &args) {
	return 2;
}

}

#endif
