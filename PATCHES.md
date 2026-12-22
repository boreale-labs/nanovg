# Patches to embedded third-party code

Local changes to code that is not ours. Re-apply them when the file is updated
from upstream.

## stb: `extern/stb`

`stb_image.h` and `stb_truetype.h` come from the submodule `extern/stb`, the
[boreale-labs/stb](https://github.com/boreale-labs/stb) fork (branch `aurore`). Its own
`PATCHES.md` lists what differs from upstream: change them there, then move the pin here.

## `backends/gl/nanovg_gl.h`: two-level mips (PS5)

Not an upstream change. With `NANOVG_GL_TWO_MIPS` (implied by `NVG_PS5`, GL3 and GLES3
only), a texture created without `NVG_IMAGE_GENERATE_MIPMAPS` gets immutable
two-level storage (`glTexStorage2D`, `GL_TEXTURE_MAX_LEVEL` 0) instead of a single
`glTexImage2D` level, then level 0 is uploaded with `glTexSubImage2D`. On the PS5 a
single-level texture costs about 41 ms per update (block layout, pixel-by-pixel CPU
conversion); two levels cost about 0.4 ms. Sampling stays on level 0, so the picture
is the same. Off by default: Switch (deko3d) and desktop GL are unchanged. Not
tested on a PS5 (no console). The CI job `gl` compiles it with `-DNVG_PS5`.

## `src/nanovg.*`, `backends/gl/nanovg_gl.h`: backdrop blur

Not an upstream change. `nvgBackdropBlur()` draws what is queued, copies the framebuffer
under a rectangle, halves it until the kernel is small, blurs it in two passes and returns
a paint. `NVGparams.renderBackdropBlur` is the backend's part: `NULL` (every backend but
GL) makes the call return 0, and the caller fills with an opaque color. GL3, GLES2 and
GLES3 have it; GL2 (no framebuffer objects in its core) and the consoles do not, and
`NANOVG_GL_NO_BACKDROP_BLUR` leaves it out. Its shaders and textures are created on the
first call only. The program header of the GL shaders moved out of `glnvg__renderCreate`
(`glnvg__shaderHeader`). An optional `NVGbackdropFilter` changes the blurred colors in the last
pass (saturation, then the luminosity blend mode), as the systems' materials do under their
tint. `ci/gl_blur_test.c` compares it with a computed Gaussian: 2.4/255
at worst.

## `src/fontstash.h`, `src/nanovg.*`: another rasterizer for a font

Not an upstream change. `nvgSetFontRasterizer()` gives one font a rasterizer of the
caller's (`FONSrasterizer`: measure a glyph, draw its coverage), such as DirectWrite,
CoreText or FreeType with the user's settings; the atlas, the fallbacks and the
line metrics stay fontstash's, and the kerning too unless it has its own (`kern`): the
FreeType build of fontstash reads the `kern` table alone, which recent fonts replace by GPOS. With `subpixel` above 1 the font's advances are not
rounded to whole pixels and each glyph is drawn at the nearest fraction of a pixel (or the one before: `before`), one
picture per fraction in the atlas (`FONSglyph.phase`). With `tones` above 1 it is told the
luminance of the text, as systems thicken dark text more than light text. A font without a rasterizer is
drawn and measured as before. `ci/rasterizer_test.c` checks both, and a glyph the
rasterizer refuses.

## Switch 2 (drako3d), checked 2026-12-20

No patch: the deko3d backend (`backends/deko3d/`) compiles unchanged against
[drako3d](https://github.com/ouncebrew/drako3d) (deko3d's API on the Switch 2's GPU)
with libounce, in the `deko3d backend (Switch 2, drako3d)` CI job (pins of Aurore's
`switch2/scripts/Dockerfile`: ounce-devkit, drakotools, drako3d). Compile only, never
run on a console. The prebuilt `.dksh` shaders are Maxwell's and must never be loaded on
a Switch 2: the app builds them with `uam2` (Aurore's `switch2` job checks it).


## `src/fontstash.h`, `src/nanovg.h`, `src/nanovg.c`: variable font axes (2026-12-21)

`fonsFontAxis` / `fonsSetFontVariation` and `nvgFontAxis` / `nvgSetFontVariation` read and set an
OpenType variation axis (`wght`, `opsz`) of a loaded face through FreeType's
`FT_Set_Var_Design_Coordinates`; without `FONS_USE_FREETYPE` they return 0 and change nothing.
`fonsGetFontData` / `nvgGetFontData` and `fonsCopyFallbacks` / `nvgCopyFallbackFonts` give back the bytes
a font was made from and copy its fallbacks to a second face of the same bytes. Aurore loads one face per
weight from the same bytes and sets `wght` before the first glyph is drawn. To send upstream with the
other fontstash changes.

## `src/nanovg.c`: where a line is cut, and its width

Not an upstream change. In `nvgTextBreakLines()`, the width of a row cut before its last
word is the width up to that word's end: upstream counts the character that follows the
cut too (and this fork counted the space), which drew centred and right-aligned rows a
few pixels to the left. A space no longer cuts a row by itself, so the marks after it are
known: a row does not begin with a closing mark (`.`, `。`, `)`, `?` even after a space)
nor end with an opening one, after the classes CL, CP, EX, IS, SY, QU and OP of Unicode's
UAX #14. `ci/line_break_test.c` checks both.

## `src/fontstash.h`, `src/nanovg.*`: what a font has by itself

Not an upstream change. `nvgGetFallbackFont()` reads the fallbacks of a font, in order, and
`nvgFontHasGlyph()` says whether a font has a character without them: enough for a caller to
give a bold face bold fallbacks, and to know which font draws a character.

## `src/fontstash.h`: letter spacing keeps its fraction

Not an upstream change. Fonts placed on whole pixels rounded the letter spacing with the
kerning: 0.25 px was nothing and 0.5 px a whole pixel after each letter. The kerning alone is
rounded now and the spacing adds up; each glyph is still drawn on a whole pixel.

## `src/fontstash.h`: the middle of a line

Not upstream's behaviour. fontstash divided a font's ascent (its line gap added) and descent
by their sum, while glyphs are scaled by the em: a text aligned to the top, the middle or
the bottom was drawn too high when the font is taller than its em, by 0.1 em with
Noto Sans. `fons__setVMetrics()` keeps the line 1 em tall, so no layout moves, and centres
the font's own ascent and descent on it. A font whose ascent and descent make 1 em (the
Switch's, 0.88 and 0.12) is drawn as before; a baseline alignment never changes.
`ci/vertical_metrics_test.c` checks it.
