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

#include "host/fonts.h"

#include "common/memstream.h"

#ifdef __APPLE__
// C names start with an underscore there
#define EMBED(symbol, file) \
	asm(".section __TEXT,__const\n.balign 16\n.globl _" #symbol "\n_" #symbol ":\n.incbin \"" file "\"\n" \
	    ".globl _" #symbol "_end\n_" #symbol "_end:\n.byte 0\n.text\n"); \
	extern "C" const byte symbol[]; \
	extern "C" const byte symbol##_end[];
#else
#ifdef __linux__
#define READ_ONLY ".rodata"
#else
#define READ_ONLY ".rdata"
#endif
#define EMBED(symbol, file) \
	asm(".section " READ_ONLY "\n.balign 16\n.global " #symbol "\n" #symbol ":\n.incbin \"" file "\"\n" \
	    ".global " #symbol "_end\n" #symbol "_end:\n.byte 0\n.text\n"); \
	extern "C" const byte symbol[]; \
	extern "C" const byte symbol##_end[];
#endif

EMBED(font_regular, "resources/LiberationSans-Regular.ttf")
EMBED(font_bold, "resources/LiberationSans-Bold.ttf")

namespace Host {

Graphics::Font *loadFont(bool bold, int size, Graphics::TTFRenderMode mode) {
	const byte *start = bold ? font_bold : font_regular;
	const byte *end = bold ? font_bold_end : font_regular_end;
	return Graphics::loadTTFFont(new Common::MemoryReadStream(start, end - start), DisposeAfterUse::YES, size,
	                             Graphics::kTTFSizeModeCharacter, 0, 0, mode);
}

}
