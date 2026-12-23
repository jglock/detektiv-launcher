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

#include "engines/engine.h"
#include "engines/util.h"

#include "audio/mixer.h"
#include "common/config-manager.h"
#include "common/events.h"
#include "common/str.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "graphics/cursorman.h"
#include "gui/debugger.h"

Engine *g_engine = nullptr;

static void outputFormatter(char *dst, const char *src, size_t dstSize) {
	if (g_engine)
		g_engine->errorString(src, dst, dstSize);
	else
		Common::strlcpy(dst, src, dstSize);
}

Engine::Engine(OSystem *syst) :
	_system(syst),
	_mixer(syst->getMixer()),
	_eventMan(syst->getEventManager()),
	_saveFileMan(syst->getSavefileManager()),
	_targetName(ConfMan.getActiveDomainName()),
	_debugger(nullptr),
	_pauseLevel(0) {
	g_engine = this;
	Common::setErrorOutputFormatter(outputFormatter);

	// The engine replaces the cursor before it sets one; this gives it one to replace
	CursorMan.pushCursor(nullptr, 0, 0, 0, 0, 0);
	CursorMan.pushCursorPalette(nullptr, 0, 0);

	Engine::syncSoundSettings();
}

Engine::~Engine() {
	_mixer->stopAll();
	delete _debugger;
	Common::setErrorOutputFormatter(nullptr);
	g_engine = nullptr;
	CursorMan.popCursor();
	CursorMan.popCursorPalette();
}

void Engine::errorString(const char *buf_input, char *buf_output, int buf_output_size) {
	Common::strlcpy(buf_output, buf_input, buf_output_size);
}

void Engine::syncSoundSettings() {
	const bool mute = ConfMan.getBool("mute");
	const Audio::Mixer::SoundType types[] = {
		Audio::Mixer::kPlainSoundType, Audio::Mixer::kMusicSoundType,
		Audio::Mixer::kSFXSoundType, Audio::Mixer::kSpeechSoundType
	};
	for (Audio::Mixer::SoundType type : types)
		_mixer->muteSoundType(type, mute);

	_mixer->setVolumeForSoundType(Audio::Mixer::kPlainSoundType, Audio::Mixer::kMaxMixerVolume);
	_mixer->setVolumeForSoundType(Audio::Mixer::kMusicSoundType, ConfMan.getInt("music_volume"));
	_mixer->setVolumeForSoundType(Audio::Mixer::kSFXSoundType, ConfMan.getInt("sfx_volume"));
	_mixer->setVolumeForSoundType(Audio::Mixer::kSpeechSoundType, ConfMan.getInt("speech_volume"));
}

void Engine::pauseEngineIntern(bool pause) {
	_mixer->pauseAll(pause);
}

PauseToken Engine::pauseEngine() {
	if (++_pauseLevel == 1)
		pauseEngineIntern(true);
	return PauseToken(this);
}

PauseToken::PauseToken(const PauseToken &other) : _engine(other._engine) {
	if (_engine)
		_engine->_pauseLevel++;
}

PauseToken &PauseToken::operator=(const PauseToken &other) {
	if (other._engine)
		other._engine->_pauseLevel++;
	clear();
	_engine = other._engine;
	return *this;
}

void PauseToken::clear() {
	if (_engine && --_engine->_pauseLevel == 0)
		_engine->pauseEngineIntern(false);
	_engine = nullptr;
}

void Engine::quitGame() {
	Common::Event event;
	event.type = Common::EVENT_QUIT;
	g_system->getEventManager()->pushEvent(event);
}

bool Engine::shouldQuit() {
	return g_system->getEventManager()->shouldQuit();
}

void initGraphics(int width, int height, const Graphics::PixelFormat *format) {
	g_system->beginGFXTransaction();
	g_system->initSize(width, height, format);
	g_system->endGFXTransaction();
}

void initGraphics(int width, int height) {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatCLUT8();
	initGraphics(width, height, &format);
}
