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

#define FORBIDDEN_SYMBOL_ALLOW_ALL
#define SDL_MAIN_HANDLED

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include "launcher/launcher.h"
#include "launcher/update.h"

#include "game/games.h"
#include "game/live.h"
#include "host/fonts.h"
#include "host/gamepad.h"
#include "host/options.h"
#include "host/window.h"
#include "host/windowsize.h"

#include "common/file.h"
#include "common/formats/ini-file.h"
#include "common/fs.h"
#include "common/ptr.h"
#include "common/textconsole.h"
#include "graphics/font.h"
#include "graphics/managed_surface.h"
#include "image/png.h"

using Host::g_options;

namespace Launcher {

static const int kWidth = 680;
static const int kHeight = 460;
static const int kOptionsWidth = 600;
static const int kOptionsHeight = 420;
static const int kVolumeStep = 5;

enum Control {
	kPlay,
	kChooseImage,
	kChooseFolder,
	kOptions,
	kNotes,
	kUpdate,
	kGame1,
	kLastGame = kGame1 + Game::kGameCount - 1,
	// The options window, the tabs in the order of kTabNames
	kTabs,
	kLastTab = kTabs + 5,
	kGerman,
	kEnglish,
	kAskLanguage,
	kQuestions,
	kNotebook,
	kFullscreen,
	kSmaller,
	kLarger,
	kSmooth,
	kDarkBorders,
	kPictureBorders,
	kNoBorders,
	kVolume,
	kUpdateCheck,
	kClose,
	kControls,
	kNoControl = kControls
};

enum Tab {
	kEnhancements,
	kLanguage,
	kGraphics,
	kAudio,
	kInput,
	kUpdates,
	kTabCount
};

static const char *const kTabNames[kTabCount] = { "Enhancements", "Sprache", "Grafik", "Audio", "Controls", "Updates" };

struct Color {
	byte r, g, b;
};

static const Color kBackground = { 34, 34, 40 };
static const Color kHeader     = { 140, 12, 16 };
static const Color kCard       = { 50, 50, 58 };
static const Color kButton     = { 74, 74, 86 };
static const Color kButtonHot  = { 94, 94, 108 };
static const Color kMain       = { 186, 24, 26 };
static const Color kMainHot    = { 214, 40, 38 };
static const Color kUpdateNew  = { 40, 112, 58 };
static const Color kUpdateHot  = { 52, 136, 72 };
static const Color kDisabled   = { 62, 62, 70 };
static const Color kText       = { 244, 244, 246 };
static const Color kDim        = { 178, 178, 188 };
static const Color kGood       = { 140, 214, 130 };
static const Color kBad        = { 255, 170, 110 };
static const Color kFocus      = { 255, 255, 255 };

/** A line of the release notes, already wrapped. */
struct NoteLine {
	Common::U32String text;
	bool heading;
	bool bullet;    ///< first line of a list item
	int indent;
};

static const Common::Rect kNotesText(48, 152, 632, 332);
static const int kNotesLine = 20;
static const int kNotesVisible = 9;

/** A window on the screen with its picture and the fonts in the right size. */
struct View {
	SDL_Window *window = nullptr;
	SDL_Renderer *renderer = nullptr;
	SDL_Texture *texture = nullptr;
	float scale = 1;
	bool borrowed = false;    ///< window and renderer belong to the game
	int left = 0, top = 0;    ///< where the picture is in the window of the game, in pixels
	Graphics::ManagedSurface picture;
	Common::ScopedPtr<Graphics::Font> title, heading, normal, strong;

	~View() { close(); }
	void close();
};

class Window {
public:
	~Window();
	bool run();
	/** The options of the running game. */
	void runInGame(Host::Window &game);

private:
	bool open();
	/** Makes picture and fonts fit a window that is width units wide. */
	void loadFonts(View &view, int width);
	/** Runs until the launcher or the options of the game are finished; returns true to play. */
	bool loop();
	void readSettingsFile();
	void loadSettings();
	/** Saves the settings; the running game follows them at once. */
	void saveSettings();
	/** The language that is chosen, 0 if the game asks. */
	char chosenLanguage() const { return _game ? Game::language() : g_options.language; }
	void chooseLanguage(char language);
	void choose(const Common::String &path);
	/** Shows a game and the CD that was chosen for it. */
	void selectGame(int number);
	/** Reads what is remembered for each game on its own. */
	void loadLanguage();
	/** The part of the settings that belongs to the game. */
	Common::String section() const { return Common::String::format("tkkg%d", _number); }
	void showDialog(bool folder);
	/** Does what a button says; returns true if the launcher is finished. */
	bool activate(Control control);
	/** Whether a control does something at the moment, no matter which window is in front. */
	bool usable(Control control) const;
	/** Whether the player can reach a control now. */
	bool enabled(Control control) const;
	Common::String updateLabel() const;
	/** Reacts to the update thread; returns true if the launcher has to end for the new version. */
	bool updateChanged();
	void moveFocus(int step);
	void setVolume(int percent);
	/** Sets the volume from a mouse position in window coordinates. */
	void dragVolume(float x);
	void checkbox(Control control, bool checked, const char *label, bool round = false);
	Control controlAt(float x, float y) const;

	/** Sends the input of a test through SDL, up to the next Wait. */
	void sendTestInput();
	void savePicture();

	void draw();
	/** Opens the options in their own window, or inside the launcher where only one window fits. */
	void openOptions();
	void closeOptions();
	void selectTab(int tab);
	/** Goes to the next or previous tab. */
	void switchTab(int step);
	void drawOptions();
	void drawVolume();
	void drawSize();
	void drawInput();
	void openNotes();
	void closeNotes();
	/** Shows the notes once after an update, as soon as GitHub has answered. */
	void showNewNotes();
	/** Turns the Markdown of the release notes into lines that fit the window. */
	void layOutNotes();
	void scrollNotes(int lines);
	void drawNotes();
	void show();
	void present(View &view, bool finish = true);
	/** Whether an event belongs to the window that takes input; test input has no window. */
	bool inFront(SDL_WindowID window) const { return !window || window == SDL_GetWindowID(_view->window); }
	/** Turns a mouse position into the units of kRects. */
	Common::Point toUnits(float x, float y) const;
	int px(int value) const { return (int)(value * _view->scale + 0.5f); }
	uint32 color(const Color &c) const { return _view->picture.format.RGBToColor(c.r, c.g, c.b); }
	void box(const Common::Rect &rect, const Color &fill);
	/** A circle in the middle of a rectangle. */
	void disc(const Common::Rect &rect, int radius, const Color &fill);
	void frame(const Common::Rect &rect, const Color &line);
	void text(const Graphics::Font &font, const Common::U32String &string, const Common::Rect &rect, const Color &ink,
	          Graphics::TextAlign align = Graphics::kTextAlignLeft);
	void button(Control control, const char *label);
	/** Shortens a path in the middle, since start and end say the most. */
	Common::U32String shorten(const Common::U32String &path, int width) const;

	static const Common::Rect kRects[kControls];
	/** Where a control is; the tabs move together if the first one is missing. */
	Common::Rect place(Control control) const;
	/** The sizes for the screen on which the window is. */
	Host::WindowSizes sizes() const;

	Host::Window *_game = nullptr; ///< the running game, or nullptr in the launcher
	View _main;
	View _optionsView;        ///< without a window while the options are closed or inside the launcher
	View *_view = &_main;     ///< the window that takes input and is drawn to
	Common::Point _origin;    ///< where the options are inside the launcher
	bool _showOptions = false;
	bool _sizeChanged = false; ///< another size of the window was chosen
	int _tab = kEnhancements;
	Uint32 _chosenEvent = 0;
	Uint32 _testEndEvent = 0;
	Uint32 _updateEvent = 0;
	uint _testPosition = 0;
	bool _testWaiting = false;
	bool _showNotes = false;
	Common::Array<NoteLine> _noteLines;
	int _noteTop = 0;
	Common::String _seenVersion;  ///< last version whose notes were shown
	bool _updateCheck = true;  ///< look for updates at the start
	Common::ScopedPtr<Update> _update;
	Common::ScopedPtr<Host::Gamepad> _ownGamepad;
	Host::Gamepad *_gamepad = nullptr;
	Common::Path _settingsFile;
	Common::INIFile _settings;
	int _number = 1;           ///< the game that is shown, 1 for TKKG 1
	Common::String _path;
	Game::Status _status = Game::kNothingChosen;
	Control _focus = kChooseImage;
	Control _hot = kNoControl;
	Control _pressed = kNoControl;
	bool _keyboard = false;    ///< show the focus only to players who use the keyboard
	bool _dialogOpen = false;
};

const Common::Rect Window::kRects[kControls] = {
	Common::Rect(456, 118, 632, 170),
	Common::Rect(48, 250, 268, 286),
	Common::Rect(280, 250, 500, 286),
	Common::Rect(24, 368, 200, 404),
	Common::Rect(424, 368, 656, 404),
	Common::Rect(424, 18, 656, 50),
	// The games, one tab each
	Common::Rect(24, 76, 92, 106),
	Common::Rect(94, 76, 162, 106),
	Common::Rect(164, 76, 232, 106),
	Common::Rect(234, 76, 302, 106),
	Common::Rect(304, 76, 372, 106),
	Common::Rect(374, 76, 442, 106),
	Common::Rect(444, 76, 512, 106),
	Common::Rect(514, 76, 582, 106),
	Common::Rect(584, 76, 656, 106),
	// The options window
	Common::Rect(24, 20, 140, 56),
	Common::Rect(142, 20, 226, 56),
	Common::Rect(228, 20, 308, 56),
	Common::Rect(310, 20, 388, 56),
	Common::Rect(390, 20, 482, 56),
	Common::Rect(484, 20, 576, 56),
	Common::Rect(48, 80, 552, 112),
	Common::Rect(48, 112, 552, 144),
	Common::Rect(48, 144, 552, 176),
	Common::Rect(48, 80, 552, 112),
	Common::Rect(48, 144, 552, 176),
	Common::Rect(48, 80, 552, 112),
	Common::Rect(170, 114, 202, 142),
	Common::Rect(456, 114, 488, 142),
	Common::Rect(48, 144, 552, 176),
	Common::Rect(48, 230, 552, 258),
	Common::Rect(48, 258, 552, 286),
	Common::Rect(48, 286, 552, 314),
	Common::Rect(156, 80, 456, 112),
	Common::Rect(48, 80, 552, 112),
	Common::Rect(424, 364, 576, 400)
};

Host::WindowSizes Window::sizes() const {
	return Host::WindowSizes(SDL_GetDisplayForWindow(_main.window));
}

Common::Rect Window::place(Control control) const {
	Common::Rect rect = kRects[control];
	if (control >= kTabs && control <= kLastTab && !usable(kTabs))
		rect.translate(kRects[kTabs].left - kRects[kTabs + 1].left, 0);
	return rect;
}

void View::close() {
	if (texture)
		SDL_DestroyTexture(texture);
	if (renderer && !borrowed)
		SDL_DestroyRenderer(renderer);
	if (window && !borrowed)
		SDL_DestroyWindow(window);
	texture = nullptr;
	renderer = nullptr;
	window = nullptr;
}

Window::~Window() {
	_ownGamepad.reset();
	_optionsView.close();
	_main.close();
	if (!_game)
		SDL_QuitSubSystem(SDL_INIT_VIDEO);
}

bool Window::open() {
	SDL_SetMainReady();
	if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	_main.scale = MAX(1.0f, SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay()));
	_main.window = SDL_CreateWindow("Detektiv Launcher", px(kWidth), px(kHeight), SDL_WINDOW_HIGH_PIXEL_DENSITY);
	if (_main.window)
		_main.renderer = SDL_CreateRenderer(_main.window, nullptr);
	if (!_main.renderer) {
		warning("SDL: %s", SDL_GetError());
		return false;
	}
	_chosenEvent = SDL_RegisterEvents(3);
	_testEndEvent = _chosenEvent + 1;
	_updateEvent = _chosenEvent + 2;
	_update.reset(new Update(_updateEvent));
	_ownGamepad.reset(new Host::Gamepad());
	_gamepad = _ownGamepad.get();
	return true;
}

void Window::loadFonts(View &view, int units) {
	int width = 0, height = 0;
	SDL_GetRenderOutputSize(view.renderer, &width, &height);
	if (view.borrowed) {
		// As large as in the picture of the game, which has 640x480
		view.scale = CLIP(MIN(width / 640.0f, height / 480.0f), 0.5f, 8.0f);
		const int windowWidth = width, windowHeight = height;
		width = (int)(kOptionsWidth * view.scale);
		height = (int)(kOptionsHeight * view.scale);
		view.left = (windowWidth - width) / 2;
		view.top = (windowHeight - height) / 2;
	} else {
		view.scale = MAX(1.0f, width / (float)units);
	}
	view.picture.create(width, height, Host::Window::pixelFormat());

	const struct {
		Common::ScopedPtr<Graphics::Font> &font;
		bool bold;
		int size;
	} fonts[] = {
		{ view.title, true, 28 },
		{ view.heading, true, 20 },
		{ view.strong, true, 17 },
		{ view.normal, false, 14 }
	};
	for (const auto &f : fonts) {
		f.font.reset(Host::loadFont(f.bold, (int)(f.size * view.scale + 0.5f)));
		if (!f.font)
			error("Cannot load the fonts of the launcher");
	}
	if (view.texture)
		SDL_DestroyTexture(view.texture);
	view.texture = SDL_CreateTexture(view.renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
}

// --- Settings ---------------------------------------------------------------

void Window::readSettingsFile() {
	const Common::Path data(g_options.dataPath, Common::Path::kNativeSeparator);
	const Common::FSNode folder(data);
	if (!folder.exists())
		folder.createDirectory();
	_settingsFile = data.appendComponent("einstellungen.ini");
	_settings.allowNonEnglishCharacters();
	const Common::FSNode file(_settingsFile);
	if (file.exists()) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(file.createReadStream());
		if (stream)
			_settings.loadFromStream(*stream);
	}
}

void Window::loadSettings() {
	readSettingsFile();
	const Common::FSNode file(_settingsFile);
	Common::String value;
	if (_settings.getKey("vollbild", "anzeige", value) && value == "ja")
		g_options.fullscreen = true;
	if (_settings.getKey("fenster", "anzeige", value))
		g_options.windowSize = value == "groesste" ? Host::kSizeLargest : MAX(0, atoi(value.c_str()));
	if (_settings.getKey("weich", "anzeige", value) && value == "ja")
		g_options.smooth = true;
	if (_settings.getKey("raender", "anzeige", value))
		g_options.borders = value == "aus" ? Host::kNoBorders : value == "spielbild" ? Host::kBordersPicture : Host::kBordersDark;
	else if (!g_options.borders)
		g_options.borders = Host::kBordersDark;
	if (_settings.getKey("mehrfragen", "tkkg1", value) && value == "ja")
		g_options.moreQuestions = true;
	if (_settings.getKey("notizblock", "tkkg1", value) && value == "ja")
		g_options.notebook = true;
	if (_settings.getKey("suchen", "updates", value) && value == "nein")
		_updateCheck = false;
	if (_settings.getKey("lautstaerke", "ton", value))
		g_options.volume = CLIP(atoi(value.c_str()), 0, 100);
	// The first version that remembers this is 1.1.0, so settings without it come from before an update
	_seenVersion = Update::version();
	if (file.exists() && !_settings.getKey("gesehen", "updates", _seenVersion))
		_seenVersion.clear();
	if (_settings.getKey("spiel", "start", value) && value.hasPrefix("tkkg"))
		_number = CLIP(atoi(value.c_str() + 4), 1, Game::kGameCount);
	_path = g_options.gamePath;
	if (_path.empty())
		_settings.getKey("cd", section(), _path);
	_status = Game::open(_path);
	if (Game::g_running)
		_number = Game::g_running;
	loadLanguage();
	_focus = _status == Game::kPlayable ? kPlay : kChooseImage;
}

void Window::loadLanguage() {
	Common::String value;
	if (_settings.getKey("sprache", section(), value))
		g_options.language = value == "deutsch" ? 'd' : value == "englisch" ? 'e' : 0;
}

void Window::saveSettings() {
	if (_game) {
		_game->applyOptions();
	} else {
		if (_status == Game::kPlayable)
			_settings.setKey("cd", section(), _path);
		_settings.setKey("spiel", "start", section());
		_settings.setKey("suchen", "updates", _updateCheck ? "ja" : "nein");
		_settings.setKey("gesehen", "updates", _seenVersion);
	}
	_settings.setKey("sprache", section(), g_options.language == 'd' ? "deutsch" : g_options.language == 'e' ? "englisch" : "fragen");
	// Both hold for all games. The first versions had them only for TKKG 1.
	_settings.setKey("mehrfragen", "tkkg1", g_options.moreQuestions ? "ja" : "nein");
	_settings.setKey("notizblock", "tkkg1", g_options.notebook ? "ja" : "nein");
	_settings.setKey("vollbild", "anzeige", g_options.fullscreen ? "ja" : "nein");
	_settings.setKey("fenster", "anzeige", g_options.windowSize == Host::kSizeAutomatic ? "automatisch"
	                 : g_options.windowSize == Host::kSizeLargest ? "groesste" : Common::String::format("%d", g_options.windowSize));
	_settings.setKey("weich", "anzeige", g_options.smooth ? "ja" : "nein");
	_settings.setKey("raender", "anzeige", g_options.borders == Host::kNoBorders ? "aus" : g_options.borders == Host::kBordersPicture ? "spielbild" : "dunkel");
	_settings.setKey("lautstaerke", "ton", Common::String::format("%d", g_options.volume));
	if (!_settings.saveToFile(_settingsFile))
		warning("Cannot save the settings");
}

// --- Choosing the disc --------------------------------------------------------

void Window::choose(const Common::String &path) {
	_path = path;
	_status = Game::open(path);
	if (Game::g_running && Game::g_running != _number) {
		_number = Game::g_running;
		g_options.language = 0;
		loadLanguage();
	}
	if (_status == Game::kPlayable) {
		_focus = kPlay;
		saveSettings();
	}
}

void Window::selectGame(int number) {
	if (number == _number)
		return;
	_number = number;
	g_options.language = 0;
	loadLanguage();
	_path.clear();
	_settings.getKey("cd", section(), _path);
	_status = Game::open(_path);
	saveSettings();
}

// SDL may call this from another thread, so the answer travels as an event
static void SDLCALL dialogClosed(void *userdata, const char *const *files, int filter) {
	SDL_Event event;
	SDL_zero(event);
	event.type = (Uint32)(uintptr)userdata;
	if (!files) {
		SDL_Log("File dialog: %s", SDL_GetError());
		event.user.code = 1;
	}
	event.user.data1 = files && files[0] ? SDL_strdup(files[0]) : nullptr;
	SDL_PushEvent(&event);
}

void Window::showDialog(bool folder) {
	if (_dialogOpen)
		return;
	_dialogOpen = true;
	static const SDL_DialogFileFilter filters[] = {
		{ "CD-Abbilder (ISO, CUE, BIN, IMG, MDF)", "iso;cue;bin;img;mdf" },
		{ "Alle Dateien", "*" }
	};
	void *userdata = (void *)(uintptr)_chosenEvent;
	if (folder)
		SDL_ShowOpenFolderDialog(dialogClosed, userdata, _main.window, nullptr, false);
	else
		SDL_ShowOpenFileDialog(dialogClosed, userdata, _main.window, filters, ARRAYSIZE(filters), nullptr, false);
}

bool Window::activate(Control control) {
	if (control == kNoControl || !enabled(control) || _dialogOpen)
		return false;
	if (control >= kGame1 && control <= kLastGame)
		selectGame(control - kGame1 + 1);
	switch (control) {
	case kPlay:
		// The disc may be gone since the launcher opened
		_status = Game::open(_path);
		return _status == Game::kPlayable;
	case kChooseImage:
	case kChooseFolder:
		showDialog(control == kChooseFolder);
		break;
	case kOptions:
		openOptions();
		break;
	case kClose:
		closeOptions();
		break;
	case kGerman:
	case kEnglish:
	case kAskLanguage:
		chooseLanguage(control == kGerman ? 'd' : control == kEnglish ? 'e' : 0);
		break;
	case kQuestions:
		g_options.moreQuestions = !g_options.moreQuestions;
		saveSettings();
		break;
	case kNotebook:
		g_options.notebook = !g_options.notebook;
		saveSettings();
		break;
	case kFullscreen:
		g_options.fullscreen = !g_options.fullscreen;
		saveSettings();
		break;
	case kSmaller:
	case kLarger:
		g_options.windowSize = sizes().next(g_options.windowSize, control == kLarger ? 1 : -1);
		_sizeChanged = true;
		saveSettings();
		break;
	case kSmooth:
		g_options.smooth = !g_options.smooth;
		saveSettings();
		break;
	case kDarkBorders:
	case kPictureBorders:
	case kNoBorders:
		g_options.borders = control == kDarkBorders ? Host::kBordersDark : control == kPictureBorders ? Host::kBordersPicture : Host::kNoBorders;
		saveSettings();
		break;
	case kUpdateCheck:
		_updateCheck = !_updateCheck;
		saveSettings();
		break;
	case kNotes:
		if (_showNotes)
			closeNotes();
		else
			openNotes();
		break;
	case kUpdate:
		if (_update->state() == Update::kAvailable)
			_update->load();
		else
			_update->check(true);
		break;
	default:
		if (control >= kTabs && control <= kLastTab)
			selectTab(control - kTabs);
		break;
	}
	return false;
}

bool Window::enabled(Control control) const {
	if (_showOptions != (control >= kTabs))
		return false;
	if (_showNotes && control != kNotes && control != kUpdate)
		return false; // hidden behind the notes
	switch (control) {
	case kQuestions:
	case kNotebook:
		return _tab == kEnhancements;
	case kGerman:
	case kEnglish:
		return _tab == kLanguage;
	case kAskLanguage:
		return _tab == kLanguage && !_game;
	case kSmaller:
	case kLarger:
		return _tab == kGraphics && usable(control);
	case kFullscreen:
	case kSmooth:
	case kDarkBorders:
	case kPictureBorders:
	case kNoBorders:
		return _tab == kGraphics;
	case kVolume:
		return _tab == kAudio;
	case kUpdateCheck:
		return _tab == kUpdates;
	default:
		return usable(control);
	}
}

bool Window::usable(Control control) const {
	switch (control) {
	case kNotes:
		return _showNotes || !_update->notes().empty();
	case kPlay:
		return _status == Game::kPlayable && _update->state() != Update::kLoading;
	case kSmaller:
	case kLarger:
		return !g_options.fullscreen && !Host::inGamingMode() && sizes().next(g_options.windowSize, control == kLarger ? 1 : -1) != sizes().next(g_options.windowSize, 0);
	case kTabs + kUpdates:
		return !_game && Update::allowed();
	case kUpdate:
		return Update::allowed() && !_update->busy();
	default:
		return true;
	}
}

Common::String Window::updateLabel() const {
	switch (_update->state()) {
	case Update::kChecking:
		return "Suche nach Updates ...";
	case Update::kCurrent:
		return "Kein Update verfügbar";
	case Update::kCheckFailed:
		return "Update-Suche fehlgeschlagen";
	case Update::kAvailable:
#ifndef WIN32
		return "Update auf " + _update->newVersion() + " laden";
#else
		return "Update auf " + _update->newVersion() + " installieren";
#endif
	case Update::kLoading:
	case Update::kLoaded:
		return Common::String::format("Update wird geladen: %d %%", _update->progress());
	default:
		return "Nach Updates suchen";
	}
}

bool Window::updateChanged() {
	Common::String problem = _update->poll();
	if (_update->state() == Update::kLoaded) {
		problem = _update->install();
		if (problem.empty())
			return true;
	}
	showNewNotes();
	if (!problem.empty()) {
		show();
		Host::showError(problem);
	}
	return false;
}

// --- Options ------------------------------------------------------------------

void Window::openOptions() {
	_showOptions = true;
	if (!usable((Control)(kTabs + _tab)))
		_tab = kLanguage;
	_focus = (Control)(kTabs + _tab);
	_hot = kNoControl;
	if (Host::inGamingMode())
		return;
	int x = 0, y = 0, width = 0, height = 0;
	SDL_GetWindowPosition(_main.window, &x, &y);
	SDL_GetWindowSize(_main.window, &width, &height);
	const int ownWidth = width * kOptionsWidth / kWidth, ownHeight = height * kOptionsHeight / kHeight;
	View &view = _optionsView;
	view.window = SDL_CreateWindow("Optionen", ownWidth, ownHeight, SDL_WINDOW_HIGH_PIXEL_DENSITY | SDL_WINDOW_HIDDEN);
	if (view.window)
		view.renderer = SDL_CreateRenderer(view.window, nullptr);
	if (!view.renderer) {
		warning("SDL: %s", SDL_GetError());
		view.close();
		return; // then inside the launcher
	}
	SDL_SetWindowPosition(view.window, x + (width - ownWidth) / 2, y + (height - ownHeight) / 2);
	SDL_SetWindowParent(view.window, _main.window);
#ifndef MACOSX // there it would become a sheet without a title
	SDL_SetWindowModal(view.window, true);
#endif
	loadFonts(view, kOptionsWidth);
	SDL_ShowWindow(view.window);
}

void Window::closeOptions() {
	_showOptions = false;
	_focus = kOptions;
	_hot = _pressed = kNoControl;
	_view = &_main;
	_origin = Common::Point();
	if (_optionsView.window) {
		SDL_SetWindowModal(_optionsView.window, false);
		_optionsView.close();
		SDL_RaiseWindow(_main.window);
	}
	if (!_game)
		showNewNotes();
}

void Window::chooseLanguage(char language) {
	if (_game)
		Game::setLanguage(language);
	// Who wants to be asked at the start will be asked again
	if (!_game || g_options.language)
		g_options.language = language;
	saveSettings();
}

void Window::selectTab(int tab) {
	_tab = tab;
	_focus = (Control)(kTabs + tab);
}

void Window::switchTab(int step) {
	int tab = _tab;
	do {
		tab = (tab + step + kTabCount) % kTabCount;
	} while (!usable((Control)(kTabs + tab)));
	selectTab(tab);
}

void Window::drawVolume() {
	const Common::Rect &volume = kRects[kVolume];
	const int middle = (volume.top + volume.bottom) / 2;
	const int knob = volume.left + volume.width() * g_options.volume / 100;
	text(*_view->normal, Common::U32String("Lautstärke"), Common::Rect(48, volume.top, volume.left - 14, volume.bottom), kText);
	box(Common::Rect(volume.left, middle - 3, volume.right, middle + 3), kButton);
	box(Common::Rect(volume.left, middle - 3, knob, middle + 3), kMain);
	box(Common::Rect(knob - 5, middle - 10, knob + 5, middle + 10), _hot == kVolume || _pressed == kVolume ? kFocus : kDim);
	if (_keyboard && _focus == kVolume)
		frame(Common::Rect(volume.left - 10, volume.top, volume.right + 10, volume.bottom), kFocus);
	text(*_view->normal, Common::U32String(Common::String::format("%d %%", g_options.volume)),
	     Common::Rect(volume.right + 14, volume.top, 552, volume.bottom), kDim, Graphics::kTextAlignRight);
}

void Window::drawSize() {
	const Common::Rect &smaller = kRects[kSmaller], &larger = kRects[kLarger];
	const bool whole = g_options.fullscreen || Host::inGamingMode();
	text(*_view->normal, Common::U32String(whole ? "Auflösung" : "Fenstergröße"), Common::Rect(48, smaller.top, smaller.left, smaller.bottom), kText);
	if (whole) {
		text(*_view->normal, Common::U32String(sizes().screen() + ", wie dein Bildschirm"), Common::Rect(smaller.left, smaller.top, 552, smaller.bottom), kDim);
		return;
	}
	button(kSmaller, "-");
	button(kLarger, "+");
	text(*_view->normal, Common::U32String(sizes().describe(g_options.windowSize, g_options.borders != Host::kNoBorders)),
	     Common::Rect(smaller.right, smaller.top, larger.left, larger.bottom), kText, Graphics::kTextAlignCenter);
}

void Window::drawInput() {
	static const char *const lines[][2] = {
		{ "Linker Stick", "Mauszeiger schnell bewegen" },
		{ "Rechter Stick, Steuerkreuz", "Mauszeiger langsam bewegen" },
		{ "A, RB, rechter Trigger", "Klicken" },
		{ "B", "Rechte Maustaste" },
		{ "Y", "Tastatur im Bild öffnen und schließen" },
		{ "X", "Notizblock öffnen und schließen" },
		{ "LB", "Tipp öffnen und schließen" },
		{ "Zurück (Back, View)", "Optionen im Spiel öffnen und schließen" },
		{ "Start", "Vollbild an und aus" }
	};
	int y = 70;
	text(*_view->strong, Common::U32String("Controller"), Common::Rect(48, y, 250, y + 24), kText);
	const bool connected = _gamepad && _gamepad->connected();
	text(*_view->normal, Common::U32String(connected ? "Verbunden" : "Nicht verbunden"), Common::Rect(256, y, 552, y + 24), connected ? kGood : kDim);
	y += 25;
	for (const auto &line : lines) {
		text(*_view->normal, Common::U32String(line[0]), Common::Rect(48, y, 250, y + 17), kDim);
		text(*_view->normal, Common::U32String(line[1]), Common::Rect(256, y, 552, y + 17), kText);
		y += 17;
	}
	y += 4;
	text(*_view->strong, Common::U32String("Tastatur"), Common::Rect(48, y, 250, y + 24), kText);
	y += 25;
#ifdef MACOSX
	const char *const fullscreen = "Cmd+F";
#else
	const char *const fullscreen = "F11 oder Alt+Eingabe";
#endif
	const char *const keys[][2] = {
		{ "Escape", "Optionen im Spiel öffnen und schließen" },
		{ "Tabulatortaste", "Notizblock öffnen und schließen" },
		{ "F1", "Tipp öffnen und schließen" },
		{ fullscreen, "Vollbild an und aus" }
	};
	for (const auto &line : keys) {
		text(*_view->normal, Common::U32String(line[0]), Common::Rect(48, y, 250, y + 17), kDim);
		text(*_view->normal, Common::U32String(line[1]), Common::Rect(256, y, 552, y + 17), kText);
		y += 17;
	}
}

void Window::drawOptions() {
	box(Common::Rect(0, 0, kOptionsWidth, kOptionsHeight), kBackground);
	if (!_optionsView.window)
		frame(Common::Rect(0, 0, kOptionsWidth, kOptionsHeight), kButtonHot);
	box(Common::Rect(24, 56, kOptionsWidth - 24, 348), kCard);
	for (int i = 0; i < kTabCount; i++) {
		const Control control = (Control)(kTabs + i);
		if (!usable(control))
			continue;
		const Common::Rect rect = place(control);
		box(rect, i == _tab ? kCard : _hot == control ? kButtonHot : kHeader);
		if (i == _tab)
			box(Common::Rect(rect.left, rect.top, rect.right, rect.top + 3), kMain);
		if (_keyboard && _focus == control)
			frame(rect, kFocus);
		text(*_view->normal, Common::U32String(kTabNames[i]), rect, kText, Graphics::kTextAlignCenter);
	}
	const Common::Rect below(78, 110, 552, 132); // explains the first checkbox of a tab
	switch (_tab) {
	case kEnhancements:
		checkbox(kQuestions, g_options.moreQuestions, "Mehrere Fragen bei einem Besuch stellen");
		text(*_view->normal, Common::U32String("Ohne den Haken spielt es sich wie das Original."), below, kDim);
		checkbox(kNotebook, g_options.notebook, "Notizblock mit den wichtigen Infos aus den Antworten");
		text(*_view->normal, Common::U32String("Öffnet sich im Spiel mit der Tabulatortaste oder X am Controller."), Common::Rect(78, 174, 552, 196), kDim);
		break;
	case kLanguage:
		checkbox(kGerman, chosenLanguage() == 'd', "Deutsch", true);
		checkbox(kEnglish, chosenLanguage() == 'e', "Englisch", true);
		if (_game && _number > 1) {
			text(*_view->normal, Common::U32String("Gilt, sobald du auf der Karte bist."), Common::Rect(48, 184, 552, 206), kDim);
		} else if (_game) {
			text(*_view->normal, Common::U32String("Gilt ab dem nächsten Satz. Schilder und Texte im Bild wechseln beim"), Common::Rect(48, 184, 552, 206), kDim);
			text(*_view->normal, Common::U32String("nächsten Öffnen, in zwei Szenen erst nach dem Verlassen."), Common::Rect(48, 206, 552, 228), kDim);
		} else {
			checkbox(kAskLanguage, !chosenLanguage(), "Beim Start des Spiels über die Flaggen wählen", true);
		}
		break;
	case kGraphics:
		checkbox(kFullscreen, g_options.fullscreen, "Vollbild");
		drawSize();
		checkbox(kSmooth, g_options.smooth, "Weiches Bild");
		text(*_view->normal, Common::U32String("Glättet die Bildpunkte beim Vergrößern."), Common::Rect(78, 174, 552, 196), kDim);
		text(*_view->normal, Common::U32String("Links und rechts neben dem Bild:"), Common::Rect(48, 206, 552, 230), kText);
		checkbox(kDarkBorders, g_options.borders == Host::kBordersDark, "Ruhige dunkle Ränder mit Knöpfen", true);
		checkbox(kPictureBorders, g_options.borders == Host::kBordersPicture, "Unscharfes Spielbild mit Knöpfen", true);
		checkbox(kNoBorders, g_options.borders == Host::kNoBorders, "Schwarz, ohne Knöpfe", true);
		text(*_view->normal, Common::U32String(_game && _sizeChanged ? "Die neue Fenstergröße gilt, sobald du weiterspielst." : "Die Knöpfe öffnen Notizblock, Tipp und Optionen."), Common::Rect(78, 316, 552, 338), kDim);
		break;
	case kAudio:
		drawVolume();
		break;
	case kInput:
		drawInput();
		break;
	default:
		checkbox(kUpdateCheck, _updateCheck, "Beim Start nach Updates suchen");
		break;
	}
	button(kClose, _game ? "Weiterspielen" : "Schließen");
}

// --- Release notes --------------------------------------------------------------

void Window::openNotes() {
	if (_update->notes().empty())
		return;
	_showNotes = true;
	_focus = kNotes;
	_noteTop = 0;
	layOutNotes();
}

void Window::closeNotes() {
	_showNotes = false;
}

void Window::showNewNotes() {
	if (_showOptions || _seenVersion == Update::version() || _update->notesVersion() != Update::version())
		return;
	_seenVersion = Update::version();
	saveSettings();
	openNotes();
}

/** Leaves out marks for bold text and code and keeps only the words of a link. */
static Common::U32String plainText(const Common::U32String &source) {
	Common::U32String result;
	for (uint i = 0; i < source.size(); i++) {
		const uint32 c = source[i];
		if (c == '`' || (c == '*' && i + 1 < source.size() && source[i + 1] == '*')) {
			i += c == '*';
			continue;
		}
		if (c == '[') {
			uint end = i + 1;
			while (end < source.size() && source[end] != ']')
				end++;
			uint close = end + 1;
			if (close < source.size() && source[close] == '(') {
				while (close < source.size() && source[close] != ')')
					close++;
				if (close < source.size()) {
					result += plainText(source.substr(i + 1, end - i - 1));
					i = close;
					continue;
				}
			}
		}
		// The font has no emoji
		if (c >= 32 && c < 0x10000 && c != 0xFE0F && c != 0x200D)
			result += c;
	}
	return result;
}

void Window::layOutNotes() {
	_noteLines.clear();
	const Common::U32String notes = _update->notes().decode();
	Common::U32String source;
	for (uint i = 0; i <= notes.size() && _noteLines.size() < 2000; i++) {
		if (i < notes.size() && notes[i] != '\n') {
			if (notes[i] != '\r')
				source += notes[i];
			continue;
		}
		uint start = 0;
		while (start < source.size() && source[start] == ' ')
			start++;
		NoteLine line = { Common::U32String(), false, false, 0 };
		uint marks = start;
		while (marks < source.size() && source[marks] == '#')
			marks++;
		if (marks > start && marks < source.size() && source[marks] == ' ') {
			line.heading = true;
			start = marks + 1;
		} else if (start + 1 < source.size() && (source[start] == '-' || source[start] == '*' || source[start] == '+') && source[start + 1] == ' ') {
			line.bullet = true;
			line.indent = 16 + (start >= 2 ? 16 : 0);
			start += 2;
		}
		const Common::U32String text = plainText(source.substr(start));
		source.clear();
		Common::Array<Common::U32String> wrapped;
		if (!text.empty())
			(line.heading ? *_view->strong : *_view->normal).wordWrapText(text, px(kNotesText.width() - line.indent - 16), wrapped);
		// One empty line is enough, and none at the start
		if (wrapped.empty() && (_noteLines.empty() || _noteLines.back().text.empty()))
			continue;
		if (wrapped.empty())
			_noteLines.push_back(line);
		for (const Common::U32String &part : wrapped) {
			line.text = part;
			_noteLines.push_back(line);
			line.bullet = false;
		}
	}
	while (!_noteLines.empty() && _noteLines.back().text.empty())
		_noteLines.pop_back();
	scrollNotes(0);
}

void Window::scrollNotes(int lines) {
	_noteTop = CLIP<int>(_noteTop + lines, 0, MAX<int>(0, (int)_noteLines.size() - kNotesVisible));
}

void Window::drawNotes() {
	box(Common::Rect(24, 92, kWidth - 24, 352), kCard);
	text(*_view->heading, Common::U32String("Neu in Version " + _update->notesVersion()), Common::Rect(48, 106, kWidth - 48, 136), kText);
	for (int i = 0; i < kNotesVisible && _noteTop + i < (int)_noteLines.size(); i++) {
		const NoteLine &line = _noteLines[_noteTop + i];
		const Common::Rect rect(kNotesText.left + line.indent, kNotesText.top + i * kNotesLine,
		                        kNotesText.right - 16, kNotesText.top + (i + 1) * kNotesLine);
		if (line.bullet)
			box(Common::Rect(rect.left - 12, rect.top + 8, rect.left - 7, rect.top + 13), kDim);
		text(line.heading ? *_view->strong : *_view->normal, line.text, rect, kText);
	}
	const int count = _noteLines.size();
	if (count > kNotesVisible) {
		const int height = kNotesText.height();
		const int top = kNotesText.top + height * _noteTop / count;
		box(Common::Rect(kNotesText.right - 6, kNotesText.top, kNotesText.right, kNotesText.bottom), kButton);
		box(Common::Rect(kNotesText.right - 6, top, kNotesText.right, top + height * kNotesVisible / count), kDim);
	}
}

void Window::setVolume(int percent) {
	g_options.volume = CLIP(percent, 0, 100);
	saveSettings();
	if (_game)
		_game->playTone();
}

void Window::dragVolume(float x) {
	const Common::Rect &bar = kRects[kVolume];
	const float position = (toUnits(x, 0).x - bar.left) / (float)bar.width();
	g_options.volume = CLIP((int)(position * 100 / kVolumeStep + 0.5f) * kVolumeStep, 0, 100);
}

void Window::moveFocus(int step) {
	_keyboard = true;
	int next = _focus;
	do {
		next = (next + step + kControls) % kControls;
		// The update button is only disabled for a moment, and the arrows change between the tabs
	} while ((!enabled((Control)next) && (next != kUpdate || _showOptions || !Update::allowed()))
	         || (next >= kTabs && next <= kLastTab && next != kTabs + _tab));
	_focus = (Control)next;
}

Common::Point Window::toUnits(float x, float y) const {
	const float density = SDL_GetWindowPixelDensity(_view->window);
	return Common::Point((int)SDL_floorf((x * density - _view->left) / _view->scale), (int)SDL_floorf((y * density - _view->top) / _view->scale)) - _origin;
}

Control Window::controlAt(float x, float y) const {
	const Common::Point point = toUnits(x, y);
	for (int i = 0; i < kControls; i++) {
		if (place((Control)i).contains(point) && enabled((Control)i))
			return (Control)i;
	}
	return kNoControl;
}

// --- Drawing ------------------------------------------------------------------

void Window::box(const Common::Rect &rect, const Color &fill) {
	_view->picture.fillRect(Common::Rect(px(rect.left + _origin.x), px(rect.top + _origin.y),
	                               px(rect.right + _origin.x), px(rect.bottom + _origin.y)), color(fill));
}

void Window::disc(const Common::Rect &rect, int radius, const Color &fill) {
	const float size = radius * _view->scale;
	const float x = (rect.left + rect.right + 2 * _origin.x) * _view->scale / 2, y = (rect.top + rect.bottom + 2 * _origin.y) * _view->scale / 2;
	for (int row = (int)(y - size); row <= (int)(y + size); row++) {
		const float away = row + 0.5f - y, square = size * size - away * away;
		if (square <= 0)
			continue;
		const float half = SDL_sqrtf(square);
		_view->picture.fillRect(Common::Rect((int)(x - half + 0.5f), row, (int)(x + half + 0.5f), row + 1), color(fill));
	}
}

void Window::frame(const Common::Rect &rect, const Color &line) {
	box(Common::Rect(rect.left, rect.top, rect.right, rect.top + 2), line);
	box(Common::Rect(rect.left, rect.bottom - 2, rect.right, rect.bottom), line);
	box(Common::Rect(rect.left, rect.top, rect.left + 2, rect.bottom), line);
	box(Common::Rect(rect.right - 2, rect.top, rect.right, rect.bottom), line);
}

void Window::text(const Graphics::Font &font, const Common::U32String &string, const Common::Rect &rect, const Color &ink,
                  Graphics::TextAlign align) {
	const int y = px(rect.top + _origin.y) + (px(rect.height()) - font.getFontHeight()) / 2;
	font.drawString(&_view->picture, string, px(rect.left + _origin.x), y, px(rect.width()), color(ink), align);
}

Common::U32String Window::shorten(const Common::U32String &path, int width) const {
	if (_view->normal->getStringWidth(path) <= px(width))
		return path;
	const Common::U32String dots("...");
	for (uint keep = path.size() - 1; keep > 8; keep--) {
		const uint start = keep / 3;
		const Common::U32String result = path.substr(0, start) + dots + path.substr(path.size() - (keep - start));
		if (_view->normal->getStringWidth(result) <= px(width))
			return result;
	}
	return dots;
}

void Window::button(Control control, const char *label) {
	const Common::Rect &rect = kRects[control];
	const bool hot = _hot == control || _pressed == control;
	const bool main = control == kPlay;
	const bool update = control == kUpdate && _update->state() == Update::kAvailable;
	box(rect, !usable(control) ? kDisabled : update ? (hot ? kUpdateHot : kUpdateNew) : main ? (hot ? kMainHot : kMain) : (hot ? kButtonHot : kButton));
	if (_keyboard && _focus == control)
		frame(rect, kFocus);
	text(main ? *_view->strong : *_view->normal, Common::U32String(label), rect, usable(control) ? kText : kDim, Graphics::kTextAlignCenter);
}

void Window::checkbox(Control control, bool checked, const char *label, bool round) {
	const Common::Rect &rect = kRects[control];
	const Common::Rect check(rect.left, rect.top + 6, rect.left + 20, rect.top + 26);
	if (round) {
		disc(check, 10, _hot == control ? kButtonHot : kButton);
		if (checked)
			disc(check, 5, kText);
	} else {
		box(check, _hot == control ? kButtonHot : kButton);
	}
	if (checked && !round)
		box(Common::Rect(check.left + 5, check.top + 5, check.right - 5, check.bottom - 5), kText);
	if (_keyboard && _focus == control)
		frame(Common::Rect(rect.left - 6, rect.top, rect.right, rect.bottom), kFocus);
	text(*_view->normal, Common::U32String(label), Common::Rect(check.right + 10, rect.top, rect.right, rect.bottom), kText);
}

void Window::draw() {
	_view->picture.fillRect(Common::Rect(_view->picture.w, _view->picture.h), color(kBackground));
	box(Common::Rect(0, 0, kWidth, 68), kHeader);
	text(*_view->title, Common::U32String("Detektiv Launcher"), Common::Rect(24, 0, 400, 68), kText);
	if (Update::allowed())
		button(kUpdate, updateLabel().c_str());
	else
		text(*_view->normal, Common::U32String("Updates über RecompLauncher"), kRects[kUpdate], kText, Graphics::kTextAlignRight);

	if (usable(kNotes))
		button(kNotes, _showNotes ? "Zurück" : ("Neu in Version " + _update->notesVersion()).c_str());
	text(*_view->normal, Common::U32String("Version " + Update::version()),
	     Common::Rect(500, 424, kWidth - 24, 444), kDim, Graphics::kTextAlignRight);
	if (_showNotes) {
		drawNotes();
		return;
	}

	box(Common::Rect(24, 106, kWidth - 24, 352), kCard);
	for (int i = 1; i <= Game::kGameCount; i++) {
		const Control control = (Control)(kGame1 + i - 1);
		const Common::Rect &rect = kRects[control];
		box(rect, i == _number ? kCard : _hot == control ? kButtonHot : kHeader);
		if (i == _number)
			box(Common::Rect(rect.left, rect.top, rect.right, rect.top + 3), kMain);
		if (_keyboard && _focus == control)
			frame(rect, kFocus);
		text(*_view->normal, Common::U32String(Common::String::format("TKKG %d", i)), rect, kText, Graphics::kTextAlignCenter);
	}
	text(*_view->heading, Common::U32String(Game::title(_number)), Common::Rect(48, 118, 440, 148), kText);
	text(*_view->normal, Common::U32String(Game::describe(_status)), Common::Rect(48, 150, 440, 172),
	     _status == Game::kPlayable ? kGood : _status == Game::kNothingChosen ? kDim : kBad);
	if (!_path.empty())
		text(*_view->normal, shorten(_path.decode(), kWidth - 96), Common::Rect(48, 194, kWidth - 48, 216), kDim);
	button(kPlay, "Spielen");
	button(kChooseImage, "CD-Abbild auswählen");
	button(kChooseFolder, "Ordner oder CD-Laufwerk");

	text(*_view->normal, Common::U32String("Du kannst das CD-Abbild auch auf dieses Fenster ziehen."),
	     Common::Rect(48, 304, kWidth - 48, 326), kDim);
	button(kOptions, "Optionen");
}

void Window::present(View &view, bool finish) {
	SDL_UpdateTexture(view.texture, nullptr, view.picture.getPixels(), view.picture.pitch);
	if (view.borrowed) {
		_game->drawBehind();
		const SDL_FRect place = { (float)view.left, (float)view.top, (float)view.picture.w, (float)view.picture.h };
		SDL_RenderTexture(view.renderer, view.texture, nullptr, &place);
	} else {
		SDL_RenderClear(view.renderer);
		SDL_RenderTexture(view.renderer, view.texture, nullptr, nullptr);
	}
	if (finish)
		SDL_RenderPresent(view.renderer);
}

void Window::show() {
	_view = &_main;
	_origin = Common::Point();
	if (_game) {
		drawOptions();
		present(_main);
		return;
	}
	draw();
	if (_showOptions && !_optionsView.window) {
		_origin = Common::Point((kWidth - kOptionsWidth) / 2, (kHeight - kOptionsHeight) / 2);
		drawOptions();
	}
	present(_main);
	if (_optionsView.window) {
		_view = &_optionsView;
		drawOptions();
		present(_optionsView);
	}
}

// --- Tests ------------------------------------------------------------------------

void Window::sendTestInput() {
	const float density = SDL_GetWindowPixelDensity(_view->window);
	Common::String step;
	_testWaiting = false;
	for (uint i = _testPosition; i <= g_options.launcherInput.size(); i++) {
		if (i < g_options.launcherInput.size() && g_options.launcherInput[i] != '|') {
			step += g_options.launcherInput[i];
			continue;
		}
		SDL_Event event;
		SDL_zero(event);
		int x, y;
		if (step == "Wait") {
			_testPosition = i + 1;
			event.type = _updateEvent;
			event.user.code = 1;
			SDL_PushEvent(&event);
			return;
		}
		if (step.hasPrefix("=")) {
			event.type = _chosenEvent;
			event.user.data1 = SDL_strdup(step.c_str() + 1);
			SDL_PushEvent(&event);
		} else if (sscanf(step.c_str(), "%d,%d", &x, &y) == 2) {
			event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
			event.button.button = SDL_BUTTON_LEFT;
			event.button.x = (px(x) + _view->left) / density;
			event.button.y = (px(y) + _view->top) / density;
			SDL_PushEvent(&event);
			event.type = SDL_EVENT_MOUSE_BUTTON_UP;
			SDL_PushEvent(&event);
		} else if (step.hasPrefix("Pad ")) {
			event.gbutton.button = SDL_GetGamepadButtonFromString(step.c_str() + 4);
			event.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
			event.gbutton.down = true;
			SDL_PushEvent(&event);
			event.type = SDL_EVENT_GAMEPAD_BUTTON_UP;
			event.gbutton.down = false;
			SDL_PushEvent(&event);
		} else if (!step.empty()) {
			event.type = SDL_EVENT_KEY_DOWN;
			event.key.key = SDL_GetKeyFromName(step.c_str());
			SDL_PushEvent(&event);
		}
		step.clear();
	}
	SDL_Event end;
	SDL_zero(end);
	end.type = _testEndEvent;
	SDL_PushEvent(&end);
}

void Window::savePicture() {
	if (g_options.launcherPicture.empty())
		return;
	if (_game) {
		drawOptions();
		present(_main, false);
		_game->savePixels(Common::Path(g_options.launcherPicture, Common::Path::kNativeSeparator));
		return;
	}
	show(); // leaves the window in front in _view
	Common::DumpFile file;
	if (file.open(Common::Path(g_options.launcherPicture, Common::Path::kNativeSeparator)))
		Image::writePNG(file, _view->picture.rawSurface());
}

// --- Main loop ------------------------------------------------------------------

bool Window::run() {
	if (!open()) {
		Host::showError("Das Fenster lässt sich nicht öffnen.");
		return false;
	}
	loadFonts(_main, kWidth);
	loadSettings();

	const bool test = !g_options.launcherInput.empty() || !g_options.launcherPicture.empty();
	_update->check(_updateCheck && (!test || !g_options.updateUrl.empty()));
	show();
	if (test)
		sendTestInput();
	return loop();
}

void Window::runInGame(Host::Window &game) {
	_game = &game;
	_number = Game::g_running;
	if (!usable((Control)(kTabs + _tab)))
		_tab = kLanguage;
	_gamepad = game.gamepad();
	_main.borrowed = true;
	_main.window = game.handle();
	_main.renderer = game.renderer();
	_showOptions = true;
	_focus = (Control)(kTabs + _tab);
	_keyboard = _gamepad && _gamepad->connected();
	loadFonts(_main, kOptionsWidth);
	readSettingsFile();
	show();
	if (!g_options.testScript.empty()) {
		_testEndEvent = SDL_RegisterEvents(1);
		sendTestInput();
	}
	loop();
	g_options.launcherInput.clear();
	g_options.launcherPicture.clear();
}

bool Window::loop() {
	SDL_Event event;
	while (SDL_WaitEvent(&event)) {
		bool play = false;
		if (_game && event.type == SDL_EVENT_QUIT) {
			SDL_PushEvent(&event); // for the game
			return false;
		}
		if (_game && (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED || event.type == SDL_EVENT_DROP_FILE))
			continue;
		if (_chosenEvent && event.type == _chosenEvent) {
			_dialogOpen = false;
			if (event.user.data1) {
				choose((const char *)event.user.data1);
				SDL_free(event.user.data1);
			}
			show();
			if (event.user.code == 1) // for example on Linux without a desktop portal and zenity
				Host::showError("Das Auswahlfenster lässt sich nicht öffnen. Du kannst das CD-Abbild stattdessen auf das Fenster des Launchers ziehen.");
			continue;
		}
		if (_updateEvent && event.type == _updateEvent) {
			if (updateChanged())
				return false;
			show();
			if (event.user.code == 1)
				_testWaiting = true;
			if (_testWaiting && !_update->busy())
				sendTestInput();
			continue;
		}
		if (_testEndEvent && event.type == _testEndEvent) {
			savePicture();
			return false;
		}
		if (_gamepad && _gamepad->connection(event)) {
			_keyboard = _keyboard || _gamepad->connected(); // show where the controller is
			show();
			continue;
		}
		if (_game && event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && event.gbutton.button == SDL_GAMEPAD_BUTTON_BACK)
			return false;
		if (_gamepad && _gamepad->toKey(event) && event.key.key == SDLK_ESCAPE && !_showNotes && !_showOptions)
			continue; // too easy to press by accident
		switch (event.type) {
		case SDL_EVENT_QUIT:
			return false;
		case SDL_EVENT_WINDOW_CLOSE_REQUESTED:
			if (!_optionsView.window || event.window.windowID != SDL_GetWindowID(_optionsView.window))
				return false;
			closeOptions();
			break;
		case SDL_EVENT_DROP_FILE:
			closeNotes();
			choose(event.drop.data);
			break;
		case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
			if (_optionsView.window && event.window.windowID == SDL_GetWindowID(_optionsView.window))
				loadFonts(_optionsView, kOptionsWidth);
			else
				loadFonts(_main, _game ? kOptionsWidth : kWidth);
			if (_showNotes)
				layOutNotes();
			break;
		case SDL_EVENT_WINDOW_EXPOSED:
		case SDL_EVENT_WINDOW_DISPLAY_CHANGED: // other sizes fit there
			break;
		case SDL_EVENT_WINDOW_MOUSE_LEAVE:
			if (!inFront(event.window.windowID))
				continue;
			_hot = kNoControl;
			break;
		case SDL_EVENT_MOUSE_WHEEL:
			if (!_showNotes)
				continue;
			scrollNotes(event.wheel.y > 0 ? -3 : event.wheel.y < 0 ? 3 : 0);
			break;
		case SDL_EVENT_MOUSE_MOTION: {
			if (!inFront(event.motion.windowID))
				continue;
			if (_pressed == kVolume) {
				dragVolume(event.motion.x);
				break;
			}
			const Control hot = controlAt(event.motion.x, event.motion.y);
			if (hot == _hot)
				continue;
			_hot = hot;
			break;
		}
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
			if (event.button.button != SDL_BUTTON_LEFT || !inFront(event.button.windowID))
				continue;
			_keyboard = false;
			_pressed = controlAt(event.button.x, event.button.y);
			if (_pressed == kVolume)
				dragVolume(event.button.x);
			break;
		case SDL_EVENT_MOUSE_BUTTON_UP:
			if (event.button.button != SDL_BUTTON_LEFT || !inFront(event.button.windowID))
				continue;
			if (_pressed == kVolume)
				setVolume(g_options.volume);
			else if (_pressed == controlAt(event.button.x, event.button.y))
				play = activate(_pressed);
			_pressed = kNoControl;
			break;
		case SDL_EVENT_KEY_DOWN:
			if (_showNotes) {
				int lines = 0;
				switch (event.key.key) {
				case SDLK_UP: lines = -1; break;
				case SDLK_DOWN: lines = 1; break;
				case SDLK_PAGEUP: lines = 1 - kNotesVisible; break;
				case SDLK_PAGEDOWN: lines = kNotesVisible - 1; break;
				case SDLK_HOME: lines = -10000; break;
				case SDLK_END: lines = 10000; break;
				case SDLK_ESCAPE:
					closeNotes();
					show();
					continue;
				default: break;
				}
				if (lines) {
					scrollNotes(lines);
					show();
					continue;
				}
			}
			if (event.key.repeat && _focus != kVolume)
				continue;
			switch (event.key.key) {
			case SDLK_PAGEUP:
			case SDLK_PAGEDOWN:
				if (!_showOptions)
					continue;
				_keyboard = true;
				switchTab(event.key.key == SDLK_PAGEDOWN ? 1 : -1);
				break;
			case SDLK_TAB:
				moveFocus(event.key.mod & SDL_KMOD_SHIFT ? -1 : 1);
				break;
			case SDLK_RIGHT:
			case SDLK_LEFT: {
				const int step = event.key.key == SDLK_RIGHT ? 1 : -1;
				if (_keyboard && _focus == kVolume)
					setVolume(g_options.volume + step * kVolumeStep);
				else if (_keyboard && _focus >= kTabs && _focus <= kLastTab)
					switchTab(step);
				else
					moveFocus(step);
				break;
			}
			case SDLK_DOWN:
				moveFocus(1);
				break;
			case SDLK_UP:
				moveFocus(-1);
				break;
			case SDLK_RETURN:
			case SDLK_KP_ENTER:
			case SDLK_SPACE:
				play = activate(_focus);
				break;
			case SDLK_ESCAPE:
				if (!_showOptions)
					return false;
				closeOptions();
				break;
			default:
				continue;
			}
			break;
		default:
			continue;
		}
		if (play) {
			saveSettings();
			g_options.gamePath = _path;
			Host::rememberScreen(_main.window);
			return true;
		}
		if (_game && !_showOptions)
			return false;
		show();
	}
	return false;
}

bool run() {
	Window window;
	return window.run();
}

void showOptions(Host::Window &game) {
	Window window;
	window.runInGame(game);
}

}
