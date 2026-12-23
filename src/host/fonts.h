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

#ifndef TKKG_HOST_FONTS_H
#define TKKG_HOST_FONTS_H

#include "graphics/font.h"
#include "graphics/fonts/ttf.h"

namespace Host {

/** Loads Liberation Sans, which is part of the program. The caller owns the font. */
Graphics::Font *loadFont(bool bold, int size, Graphics::TTFRenderMode mode = Graphics::kTTFRenderModeLight);

}

#endif
