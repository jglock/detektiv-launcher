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

#ifndef TKKG_CONFIG_H
#define TKKG_CONFIG_H

// Build configuration for the ScummVM parts. ScummVM generates this file with
// its configure script; here it only lists what the Director engine needs.

#define SCUMM_LITTLE_ENDIAN
#ifdef __x86_64__
#define HAVE_AMD64
#endif
#define DETECTION_STATIC
#define USE_RGB_COLOR
#define USE_HIGHRES
#define USE_ZLIB
#define USE_PNG
#define USE_JPEG
#define USE_FREETYPE2
#ifdef WIN32
#define SCUMMVM_SSE2
#define SCUMMVM_AVX2
#endif

// QuickTime codecs the Director engine asks for (used by later TKKG games)
#define USE_INDEO3
#define USE_QDM2
#define USE_SVQ1

#endif
