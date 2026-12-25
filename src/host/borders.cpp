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

#include "host/borders.h"

#include "host/fonts.h"

#include "common/ptr.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"
#include "graphics/font.h"

namespace Host {

struct Ink {
	byte r, g, b;
};

static const Ink kDark = { 34, 34, 40 }, kFace = { 50, 50, 58 }, kEdge = { 110, 110, 124 };
static const Ink kLight = { 244, 244, 246 }, kDim = { 178, 178, 188 }, kRed = { 186, 24, 26 };
static const Ink kPaper = { 250, 246, 228 }, kLine = { 120, 130, 150 }, kGlow = { 255, 208, 84 }, kSocket = { 150, 150, 164 };

static const float kHeight = 480;
// The blurred picture: one cell for so many pixels of the game
static const int kCell = 5, kColumns = 64, kRows = 96;

static Graphics::PixelFormat format() {
	return Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24); // SDL_PIXELFORMAT_ARGB8888
}

// --- Painting ---------------------------------------------------------------

static void blend(uint32 &pixel, const Ink &ink, float cover) {
	if (cover <= 0)
		return;
	const float below = (pixel >> 24) / 255.0f * (1 - cover), alpha = cover + below;
	const float part = cover / alpha;
	const byte r = (byte)(ink.r * part + ((pixel >> 16) & 255) * (1 - part) + 0.5f);
	const byte g = (byte)(ink.g * part + ((pixel >> 8) & 255) * (1 - part) + 0.5f);
	const byte b = (byte)(ink.b * part + (pixel & 255) * (1 - part) + 0.5f);
	pixel = ((uint32)(alpha * 255 + 0.5f) << 24) | (r << 16) | (g << 8) | b;
}

/** Fills all points of an area that belong to a shape, with smooth edges. */
template<class Shape>
static void fill(Graphics::Surface &surface, float left, float top, float right, float bottom, const Ink &ink, Shape inside) {
	const int kSteps = 4;
	const int x1 = MAX(0, (int)left - 1), x2 = MIN<int>(surface.w, (int)right + 2);
	const int y1 = MAX(0, (int)top - 1), y2 = MIN<int>(surface.h, (int)bottom + 2);
	for (int y = y1; y < y2; y++) {
		uint32 *pixel = (uint32 *)surface.getBasePtr(x1, y);
		for (int x = x1; x < x2; x++, pixel++) {
			int hits = 0;
			for (int i = 0; i < kSteps * kSteps; i++)
				hits += inside(x + (i % kSteps + 0.5f) / kSteps, y + (i / kSteps + 0.5f) / kSteps);
			blend(*pixel, ink, hits / (float)(kSteps * kSteps));
		}
	}
}

static void roundBox(Graphics::Surface &surface, float left, float top, float right, float bottom, float radius, const Ink &ink) {
	fill(surface, left, top, right, bottom, ink, [=](float x, float y) {
		if (x < left || x > right || y < top || y > bottom)
			return false;
		const float dx = MAX(MAX(left + radius - x, x - right + radius), 0.0f), dy = MAX(MAX(top + radius - y, y - bottom + radius), 0.0f);
		return dx * dx + dy * dy <= radius * radius;
	});
}

static void disc(Graphics::Surface &surface, float x, float y, float radius, const Ink &ink) {
	roundBox(surface, x - radius, y - radius, x + radius, y + radius, radius, ink);
}

static void line(Graphics::Surface &surface, float x1, float y1, float x2, float y2, float width, const Ink &ink) {
	const float half = width / 2, dx = x2 - x1, dy = y2 - y1, square = dx * dx + dy * dy;
	fill(surface, MIN(x1, x2) - half, MIN(y1, y2) - half, MAX(x1, x2) + half, MAX(y1, y2) + half, ink, [=](float x, float y) {
		const float along = CLIP(((x - x1) * dx + (y - y1) * dy) / square, 0.0f, 1.0f);
		const float awayX = x - x1 - along * dx, awayY = y - y1 - along * dy;
		return awayX * awayX + awayY * awayY <= half * half;
	});
}

static void write(Graphics::Surface &surface, const char *string, bool bold, float size, float x, float y, float width, const Ink &ink) {
	const Common::U32String text(string);
	Common::ScopedPtr<Graphics::Font> font(loadFont(bold, MAX(6, (int)(size + 0.5f))));
	if (font && font->getStringWidth(text) > width)
		font.reset(loadFont(bold, MAX(6, (int)(size * width / font->getStringWidth(text)))));
	if (!font)
		return;
	// White on black tells how much of every pixel the letters cover
	Graphics::Surface letters;
	const int w = font->getStringWidth(text) + 4, h = font->getFontHeight();
	letters.create(w, h, format());
	letters.fillRect(Common::Rect(w, h), format().RGBToColor(0, 0, 0));
	font->drawString(&letters, text, 2, 0, w, format().RGBToColor(255, 255, 255));
	const int left = (int)(x - w / 2.0f + 0.5f), top = (int)(y - h / 2.0f + 0.5f);
	for (int row = MAX(0, -top); row < h && top + row < surface.h; row++) {
		for (int column = MAX(0, -left); column < w && left + column < surface.w; column++)
			blend(*(uint32 *)surface.getBasePtr(left + column, top + row), ink, ((letters.getPixel(column, row) >> 8) & 255) / 255.0f);
	}
	letters.free();
}

// --- The pictures on the buttons; s is the size of the whole picture -----------

static void notebookPicture(Graphics::Surface &surface, float x, float y, float s) {
	roundBox(surface, x - s * .36f, y - s * .42f, x + s * .36f, y + s * .46f, s * .06f, kPaper);
	for (int i = 0; i < 4; i++) {
		const float row = y - s * .12f + i * s * .14f;
		line(surface, x - s * .24f, row, x + s * (i == 3 ? .06f : .24f), row, s * .035f, kLine);
	}
	roundBox(surface, x - s * .36f, y - s * .42f, x + s * .36f, y - s * .27f, s * .03f, kRed);
	for (int i = 0; i < 5; i++) {
		const float column = x - s * .26f + i * s * .13f;
		line(surface, column, y - s * .48f, column, y - s * .34f, s * .04f, kLight);
	}
}

static void bulbPicture(Graphics::Surface &surface, float x, float y, float s) {
	const float middle = y - s * .1f, radius = s * .27f;
	disc(surface, x, middle, radius, kGlow);
	fill(surface, x - radius, middle, x + radius, y + s * .24f, kGlow, [=](float px, float py) {
		const float down = (py - middle) / (y + s * .24f - middle);
		return down >= 0 && down <= 1 && SDL_fabsf(px - x) <= radius * (.92f - .5f * down);
	});
	for (int i = 0; i < 3; i++)
		line(surface, x - s * (.1f - i * .02f), y + s * (.3f + i * .07f), x + s * (.1f - i * .02f), y + s * (.3f + i * .07f), s * .045f, kSocket);
	for (int i = 0; i < 5; i++) {
		const float angle = SDL_PI_F * (1 + i / 4.0f), dx = SDL_cosf(angle), dy = SDL_sinf(angle);
		line(surface, x + dx * s * .35f, middle + dy * s * .35f, x + dx * s * .44f, middle + dy * s * .44f, s * .04f, kGlow);
	}
}

static void gearPicture(Graphics::Surface &surface, float x, float y, float s, const Ink &hole) {
	fill(surface, x - s * .5f, y - s * .5f, x + s * .5f, y + s * .5f, kLight, [=](float px, float py) {
		const float dx = px - x, dy = py - y, away = SDL_sqrtf(dx * dx + dy * dy);
		if (away <= s * .34f)
			return true;
		if (away > s * .46f)
			return false;
		const float turn = SDL_atan2f(dy, dx) / (SDL_PI_F / 4), side = SDL_fabsf(turn - SDL_floorf(turn + .5f)) * (SDL_PI_F / 4) * away;
		return side <= s * (.085f + (.46f - away / s) * .4f);
	});
	disc(surface, x, y, s * .14f, hole);
}

static void cornersPicture(Graphics::Surface &surface, float x, float y, float s) {
	const float r = s * .36f, l = s * .2f;
	for (int a = -1; a <= 1; a += 2) {
		for (int b = -1; b <= 1; b += 2) {
			line(surface, x + a * (r - l), y + b * r, x + a * r, y + b * r, s * .08f, kLight);
			line(surface, x + a * r, y + b * r, x + a * r, y + b * (r - l), s * .08f, kLight);
		}
	}
}

// --- Borders ------------------------------------------------------------------

bool Borders::State::operator==(const State &other) const {
	return width == other.width && height == other.height && blurred == other.blurred && english == other.english && gamepad == other.gamepad
		&& notebook == other.notebook && hints == other.hints && fullscreen == other.fullscreen && news == other.news;
}

void Borders::close() {
	for (SDL_Texture **textures : { _sides, _blurred }) {
		for (int i = 0; i < 2; i++) {
			if (textures[i])
				SDL_DestroyTexture(textures[i]);
			textures[i] = nullptr;
		}
	}
	if (_glow)
		SDL_DestroyTexture(_glow);
	_glow = nullptr;
	_painted = false;
}

void Borders::layOut(const State &state) {
	_places.clear();
	_side = state.width * kHeight / state.height;
	_half = MIN(29.0f, _side / 2 - 5);
	if (_half < 15) // too narrow, the keys still work
		return;
	int next[2] = { 0, 0 };
	for (int i = 0; i < kButtonCount; i++) {
		if ((i == kNotebook && !state.notebook) || (i == kHints && !state.hints) || (i == kFullscreen && !state.fullscreen))
			continue;
		const bool right = i == kOptions || i == kFullscreen;
		const Place place = { (Button)i, _side / 2, 84.0f + 111 * next[right]++, right };
		_places.push_back(place);
	}
}

Borders::Button Borders::at(float x, float y) const {
	for (const Place &place : _places) {
		const float middle = place.right ? 640 + place.x : place.x - _side;
		if (SDL_fabsf(x - middle) <= _half && SDL_fabsf(y - place.y) <= _half)
			return place.button;
	}
	return kNoButton;
}

void Borders::paintButton(Graphics::Surface &side, const Place &place, const State &state) {
	static const char *const names[kButtonCount][2] = {
		{ "Notizblock", "Notebook" }, { "Tipp", "Hint" }, { "Optionen", "Options" }, { "Vollbild", "Full screen" }
	};
	static const char *const keys[kButtonCount][2] = {
		{ "Tabulatortaste", "Tab key" }, { "F1", "F1" }, { "Escape", "Escape" },
#ifdef MACOSX
		{ "Cmd+F", "Cmd+F" }
#else
		{ "F11", "F11" }
#endif
	};
	static const char *const pad[kButtonCount] = { "X", "LB", "Back", "Start" };

	const float unit = state.height / kHeight, x = place.x * unit, y = place.y * unit, half = _half * unit, edge = unit;
	roundBox(side, x - half, y - half, x + half, y + half, 7 * unit, kEdge);
	roundBox(side, x - half + edge, y - half + edge, x + half - edge, y + half - edge, 6 * unit, kFace);
	const float size = half * 4 / 3;
	switch (place.button) {
	case kNotebook: notebookPicture(side, x, y, size); break;
	case kHints: bulbPicture(side, x, y, size); break;
	case kOptions: gearPicture(side, x, y, size, kFace); break;
	default: cornersPicture(side, x, y, size); break;
	}
	const float width = (_side - 4) * unit;
	write(side, names[place.button][state.english], true, 11 * unit, x, y + half + 9 * unit, width, kLight);
	write(side, state.gamepad ? pad[place.button] : keys[place.button][state.english], false, 9 * unit, x, y + half + 22 * unit, width, kDim);
	if (place.button == kNotebook && state.news) {
		const float bx = MIN(x + half - 2 * unit, side.w - 12 * unit), by = y - half + 2 * unit;
		disc(side, bx, by, 11 * unit, kLight);
		disc(side, bx, by, 9.6f * unit, kRed);
		write(side, Common::String::format("%u", MIN(state.news, 99u)).c_str(), true, 11 * unit, bx, by, 16 * unit, kLight);
	}
}

void Borders::paint(SDL_Renderer *renderer, const State &state) {
	layOut(state);
	Graphics::Surface side;
	side.create(state.width, state.height, format());
	const float unit = state.height / kHeight;
	for (int right = 0; right < 2; right++) {
		side.fillRect(Common::Rect(side.w, side.h), state.blurred ? 0 : format().ARGBToColor(255, kDark.r, kDark.g, kDark.b));
		const int width = MAX(1, (int)(unit + 0.5f)), x = right ? 0 : side.w - width;
		side.fillRect(Common::Rect(x, 0, MIN<int>(x + width, side.w), side.h), format().ARGBToColor(255, 16, 16, 20));
		for (const Place &place : _places) {
			if (place.right == (right == 1))
				paintButton(side, place, state);
		}
		if (_sides[right])
			SDL_DestroyTexture(_sides[right]);
		_sides[right] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, side.w, side.h);
		if (!_sides[right])
			continue;
		SDL_SetTextureBlendMode(_sides[right], SDL_BLENDMODE_BLEND);
		SDL_UpdateTexture(_sides[right], nullptr, side.getPixels(), side.pitch);
	}
	side.free();

	const int size = MAX(1, (int)(2 * _half * unit + 0.5f));
	Graphics::Surface glow;
	glow.create(size, size, format());
	glow.fillRect(Common::Rect(size, size), 0);
	roundBox(glow, 0, 0, size, size, 7 * unit, kLight);
	if (_glow)
		SDL_DestroyTexture(_glow);
	_glow = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, size, size);
	if (_glow) {
		SDL_SetTextureBlendMode(_glow, SDL_BLENDMODE_BLEND);
		SDL_SetTextureAlphaMod(_glow, 44);
		SDL_UpdateTexture(_glow, nullptr, glow.getPixels(), glow.pitch);
	}
	glow.free();
	_state = state;
	_painted = true;
}

void Borders::blur(SDL_Renderer *renderer, const Graphics::Surface &frame) {
	// The picture continues like in a mirror. Column 0 is at the edge of the picture.
	static float cells[2][kRows][kColumns][3];
	const int columns = MIN(kColumns, frame.w / kCell), rows = MIN(kRows, frame.h / kCell);
	const int used = CLIP((int)(_side / kCell) + 4, 1, columns);
	for (int right = 0; right < 2; right++) {
		for (int row = 0; row < rows; row++) {
			for (int column = 0; column < used; column++) {
				uint32 sum[3] = { 0, 0, 0 };
				for (int y = 0; y < kCell; y++) {
					const uint32 *pixel = (const uint32 *)frame.getBasePtr(right ? frame.w - (column + 1) * kCell : column * kCell, row * kCell + y);
					for (int x = 0; x < kCell; x++, pixel++) {
						sum[0] += (*pixel >> 16) & 255;
						sum[1] += (*pixel >> 8) & 255;
						sum[2] += *pixel & 255;
					}
				}
				for (int c = 0; c < 3; c++)
					cells[0][row][column][c] = sum[c] * .38f / (kCell * kCell);
			}
		}
		// Three times the average of five neighbours comes close to a soft lens
		for (int pass = 0; pass < 6; pass++) {
			const bool across = pass & 1;
			for (int row = 0; row < rows; row++) {
				for (int column = 0; column < used; column++) {
					for (int c = 0; c < 3; c++) {
						float sum = 0;
						for (int i = -2; i <= 2; i++) {
							sum += across ? cells[pass & 1][row][CLIP(column + i, 0, used - 1)][c]
							              : cells[pass & 1][CLIP(row + i, 0, rows - 1)][column][c];
						}
						cells[!(pass & 1)][row][column][c] = sum / 5;
					}
				}
			}
		}
		static uint32 pixels[kRows * kColumns];
		for (int row = 0; row < rows; row++) {
			for (int column = 0; column < used; column++) {
				const float *cell = cells[0][row][column];
				pixels[row * kColumns + (right ? column : kColumns - 1 - column)] = 0xFF000000 | ((uint32)cell[0] << 16) | ((uint32)cell[1] << 8) | (uint32)cell[2];
			}
		}
		if (!_blurred[right]) {
			_blurred[right] = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, kColumns, kRows);
			SDL_SetTextureScaleMode(_blurred[right], SDL_SCALEMODE_LINEAR);
		}
		SDL_UpdateTexture(_blurred[right], nullptr, pixels, kColumns * sizeof(uint32));
	}
}

void Borders::draw(SDL_Renderer *renderer, const State &state, Button hot, const Graphics::Surface &frame, int windowWidth, int top) {
	if (state.width <= 0 || state.height <= 0) {
		clear();
		return;
	}
	if (!_painted || !(state == _state))
		paint(renderer, state);
	if (state.blurred)
		blur(renderer, frame);
	for (int right = 0; right < 2; right++) {
		const SDL_FRect place = { right ? (float)(windowWidth - state.width) : 0.0f, (float)top, (float)state.width, (float)state.height };
		if (state.blurred && _blurred[right]) {
			const float width = MIN(_side / kCell, (float)kColumns);
			const SDL_FRect source = { right ? 0.0f : kColumns - width, 0, width, (float)kRows };
			SDL_RenderTexture(renderer, _blurred[right], &source, &place);
		}
		if (_sides[right])
			SDL_RenderTexture(renderer, _sides[right], nullptr, &place);
	}
	for (const Place &place : _places) {
		if (place.button != hot || !_glow)
			continue;
		const float unit = state.height / kHeight, left = place.right ? (float)(windowWidth - state.width) : 0.0f;
		const SDL_FRect area = { left + (place.x - _half) * unit, top + (place.y - _half) * unit, 2 * _half * unit, 2 * _half * unit };
		SDL_RenderTexture(renderer, _glow, nullptr, &area);
	}
}

}
