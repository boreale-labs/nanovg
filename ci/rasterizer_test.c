// Host test: a font drawn by a rasterizer of the caller's (nvgSetFontRasterizer): what it
// is asked, where its glyphs land, whole pixels or fractions of one, and the glyphs it
// refuses, left to fontstash's own.
//   cc -std=c99 -Wall -Isrc -Iextern/stb ci/rasterizer_test.c src/nanovg.c -lm -o /tmp/rasterizer_test
//   /tmp/rasterizer_test example/Roboto-Regular.ttf
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nanovg.h"

#define ATLAS 512
static unsigned char atlas[ATLAS * ATLAS];
static float quads[256][4]; // x0, y0, s0, t0 of each glyph drawn
static int nquads, fails;

static int b_create(void* u) { (void)u; return 1; }
static int b_ctex(void* u, int t, int w, int h, int f, const unsigned char* d) { (void)u;(void)t;(void)w;(void)h;(void)f;(void)d; return 1; }
static int b_dtex(void* u, int i) { (void)u;(void)i; return 1; }
static int b_utex(void* u, int i, int x, int y, int w, int h, const unsigned char* d)
{ (void)u;(void)i;(void)x;(void)y;(void)w;(void)h; memcpy(atlas, d, sizeof atlas); return 1; }
static int b_gtex(void* u, int i, int* w, int* h) { (void)u;(void)i; *w = *h = ATLAS; return 1; }
static void b_vp(void* u, float w, float h, float r) { (void)u;(void)w;(void)h;(void)r; }
static void b_none(void* u) { (void)u; }
static void b_fill(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, const float* b, const NVGpath* pa, int np) { (void)u;(void)p;(void)c;(void)s;(void)f;(void)b;(void)pa;(void)np; }
static void b_stroke(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, float w, const NVGpath* pa, int np) { (void)u;(void)p;(void)c;(void)s;(void)f;(void)w;(void)pa;(void)np; }
static void b_tri(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, const NVGvertex* v, int n, float f)
{
	int i; (void)u;(void)p;(void)c;(void)s;(void)f;
	for (i = 0; i < n && nquads < 256; i += 6, nquads++) {
		quads[nquads][0] = v[i].x; quads[nquads][1] = v[i].y;
		quads[nquads][2] = v[i].u; quads[nquads][3] = v[i].v;
	}
}

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #c); fails++; } } while (0)

// Boxes 4 wide and 6 high on the baseline, `advance` wide; the value drawn is 100 + 100 * shift
typedef struct { int measured, rendered, destroyed, refuse; float advance, tone; } Boxes;
static int box_measure(void* u, int glyph, float size, float shift, int* x0, int* y0, int* x1, int* y1, float* advance)
{
	Boxes* b = (Boxes*)u; (void)glyph; (void)shift;
	CHECK(size == 20.0f);
	b->measured++;
	if (b->refuse) return 0;
	*x0 = 1; *x1 = 5; *y0 = -6; *y1 = 0; *advance = b->advance;
	return 1;
}
static int box_render(void* u, int glyph, float size, float shift, float tone, unsigned char* out, int w, int h, int stride)
{
	Boxes* b = (Boxes*)u; int x, y; (void)glyph; (void)size;
	b->rendered++;
	b->tone = tone;
	CHECK(w == 4 && h == 6);
	for (y = 0; y < h; y++) for (x = 0; x < w; x++) out[y * stride + x] = (unsigned char)(100 + 100 * shift);
	return 1;
}
// Two pixels and a half less between two glyphs, nothing beside a character the font does not have
static float box_kern(void* u, int left, int right, float size)
{
	(void)u;
	CHECK(size == 20.0f);
	return left == 0 || right == 0 ? 0.0f : -2.5f;
}
static void box_destroy(void* u) { ((Boxes*)u)->destroyed++; }

static float spacing; // of draw(): a new frame forgets the context's
static float draw(NVGcontext* vg, int font, float x, const char* text)
{
	float end;
	nquads = 0;
	nvgBeginFrame(vg, 400, 100, 1);
	nvgFontFaceId(vg, font);
	nvgFontSize(vg, 20);
	nvgTextLetterSpacing(vg, spacing);
	end = nvgText(vg, x, 50, text, NULL);
	nvgEndFrame(vg);
	return end;
}
// The first pixel of glyph `i`: a quad starts one pixel before its box
static int texel(int i) { return atlas[(int)(quads[i][3] * ATLAS + 1.5f) * ATLAS + (int)(quads[i][2] * ATLAS + 1.5f)]; }

int main(int argc, char** argv)
{
	NVGparams p; NVGcontext* vg; NVGfontRasterizer r;
	Boxes whole, quarter, below, kerned, shades, refused;
	const char* ttf = argc > 1 ? argv[1] : "example/Roboto-Regular.ttf";
	int own, a, b, c, d, i, n;
	float before, after;
	memset(&p, 0, sizeof p); memset(&r, 0, sizeof r);
	memset(&whole, 0, sizeof whole); memset(&quarter, 0, sizeof quarter); memset(&below, 0, sizeof below); memset(&kerned, 0, sizeof kerned); memset(&shades, 0, sizeof shades); memset(&refused, 0, sizeof refused);
	p.renderCreate = b_create; p.renderCreateTexture = b_ctex; p.renderDeleteTexture = b_dtex;
	p.renderUpdateTexture = b_utex; p.renderGetTextureSize = b_gtex; p.renderViewport = b_vp;
	p.renderCancel = b_none; p.renderFlush = b_none; p.renderFill = b_fill; p.renderStroke = b_stroke;
	p.renderTriangles = b_tri; p.renderDelete = b_none;
	vg = nvgCreateInternal(&p);
	if (vg == NULL) { fprintf(stderr, "FAIL: context\n"); return 1; }
	own = nvgCreateFont(vg, "own", ttf);
	a = nvgCreateFont(vg, "whole", ttf);
	b = nvgCreateFont(vg, "quarter", ttf);
	c = nvgCreateFont(vg, "refused", ttf);
	d = nvgCreateFont(vg, "shades", ttf);
	if (d < 0 || own < 0 || a < 0 || b < 0 || c < 0) { fprintf(stderr, "font not found: %s\n", ttf); return 2; }

	// The fallbacks of a font, and what a font has by itself
	CHECK(nvgGetFallbackFont(vg, own, 0) == -1 && nvgGetFallbackFont(vg, 99, 0) == -1);
	CHECK(nvgAddFallbackFontId(vg, own, b) && nvgAddFallbackFontId(vg, own, c));
	CHECK(nvgGetFallbackFont(vg, own, 0) == b && nvgGetFallbackFont(vg, own, 1) == c && nvgGetFallbackFont(vg, own, 2) == -1);
	nvgResetFallbackFontsId(vg, own);
	CHECK(nvgFontHasGlyph(vg, own, 'n') == 1 && nvgFontHasGlyph(vg, own, 0xFFFE) == 0 && nvgFontHasGlyph(vg, 99, 'n') == 0);

	r.measure = box_measure; r.render = box_render; r.destroy = box_destroy;
	CHECK(nvgSetFontRasterizer(vg, 99, &r) == 0);
	r.render = NULL;
	CHECK(nvgSetFontRasterizer(vg, a, &r) == 0);
	r.render = box_render;
	before = draw(vg, a, 10, "nnnn"); // cached with fontstash's own glyphs, dropped below

	// Whole pixels: the advance is rounded, one picture per glyph
	whole.advance = 6.4f; r.userPtr = &whole; r.subpixel = 1;
	CHECK(nvgSetFontRasterizer(vg, a, &r) == 1);
	after = draw(vg, a, 10, "nnnn");
	CHECK(after == 34.0f && after != before);
	CHECK(nquads == 4 && whole.rendered == 1);
	for (i = 0; i < nquads; i++) {
		CHECK(quads[i][0] == 10 + 6 * i + 1 - 1);
		CHECK(quads[i][1] == 50 - 6 - 1);
		CHECK(texel(i) == 100);
	}

	// Quarters: the advance is kept, the pen snapped to the nearest quarter
	quarter.advance = 6.3f; r.userPtr = &quarter; r.subpixel = 4;
	CHECK(nvgSetFontRasterizer(vg, b, &r) == 1);
	after = draw(vg, b, 10, "nnnnnnnn");
	CHECK(fabsf(after - (10 + 8 * 6.3f)) < 0.001f);
	CHECK(fabsf(nvgTextBounds(vg, 10, 50, "nnnnnnnn", NULL, NULL) - 8 * 6.3f) < 0.001f);
	CHECK(nquads == 8 && quarter.rendered == 4);
	for (i = 0; i < nquads; i++) {
		int q = (int)floorf((10 + i * 6.3f) * 4 + 0.5f);
		CHECK(quads[i][0] == (float)(q / 4));
		CHECK(texel(i) == 100 + 25 * (q % 4));
	}

	// or the quarter before it, give or take 1/64
	r.before = 1; r.userPtr = &below; below.advance = 6.3f;
	CHECK(nvgSetFontRasterizer(vg, a, &r) == 1 && whole.destroyed == 1);
	draw(vg, a, 10, "nnnnnnnn");
	for (i = 0; i < nquads; i++) {
		int q = (int)floorf((10 + i * 6.3f + 1/64.0f) * 4);
		CHECK(quads[i][0] == (float)(q / 4));
		CHECK(texel(i) == 100 + 25 * (q % 4));
	}
	r.before = 0;

	// Its own kerning, kept as it is between pixels
	CHECK(nvgSetFontRasterizer(vg, a, NULL) == 1 && below.destroyed == 1);
	kerned.advance = 6.3f; r.userPtr = &kerned; r.kern = box_kern;
	CHECK(nvgSetFontRasterizer(vg, a, &r) == 1);
	after = draw(vg, a, 10, "nnn\xef\xbf\xbe" "n");
	CHECK(fabsf(after - (10 + 5 * 6.3f - 2 * 2.5f)) < 0.001f);
	CHECK(nquads >= 3 && quads[1][0] == 13 && quads[2][0] == 17);
	// and rounded on whole pixels, 6 - 3 or 6 - 2 here
	r.subpixel = 1;
	CHECK(nvgSetFontRasterizer(vg, a, &r) == 1);
	CHECK(draw(vg, a, 10, "nnn") == 10 + 3 * 6 - 2 * 2);
	// The letter spacing is not: a quarter of a pixel adds up, and each glyph is still on a whole one
	spacing = 0.25f;
	before = draw(vg, a, 10, "nnnnn");
	CHECK(before == 10 + 5 * 6 - 4 * 2 + 4 * 0.25f && quads[4][0] == 10 + 4 * 6 - 4 * 2 + 1);
	// fontstash's own glyphs too, both ways
	spacing = 0;
	before = draw(vg, own, 10, "nnnnn");
	spacing = 0.4f;
	CHECK(fabsf(draw(vg, own, 10, "nnnnn") - before - 4 * 0.4f) < 0.001f);
	spacing = -0.4f;
	CHECK(fabsf(draw(vg, own, 10, "nnnnn") - before + 4 * 0.4f) < 0.001f);
	spacing = 0;
	r.kern = NULL;

	// Shades: one picture for each, none more when the font has a single one
	CHECK(quarter.tone == 0.0f);
	shades.advance = 6; r.userPtr = &shades; r.subpixel = 1; r.tones = 3;
	CHECK(nvgSetFontRasterizer(vg, d, &r) == 1);
	nvgBeginFrame(vg, 400, 100, 1);
	nvgFontFaceId(vg, d);
	nvgFontSize(vg, 20);
	for (i = 0; i < 2; i++) {
		nvgFillColor(vg, nvgRGB(0, 0, 0)); nvgText(vg, 10, 50, "n", NULL); CHECK(i || shades.tone == 0.0f);
		nvgFillColor(vg, nvgRGB(120, 120, 120)); nvgText(vg, 10, 50, "n", NULL); CHECK(i || shades.tone == 0.5f);
		nvgFillColor(vg, nvgRGB(250, 250, 250)); nvgText(vg, 10, 50, "n", NULL); CHECK(shades.tone == 1.0f);
		nvgTextBounds(vg, 10, 50, "n", NULL, NULL);
	}
	nvgEndFrame(vg);
	CHECK(shades.rendered == 3);
	r.tones = 1;

	// A glyph it refuses is drawn as without it
	refused.refuse = 1; r.userPtr = &refused; r.subpixel = 1;
	before = draw(vg, own, 10, "Aurora");
	n = nquads;
	CHECK(nvgSetFontRasterizer(vg, c, &r) == 1);
	after = draw(vg, c, 10, "Aurora");
	CHECK(before == after && n == nquads && refused.measured > 0 && refused.rendered == 0);

	// Given up, then the context's end: each is destroyed once
	CHECK(nvgSetFontRasterizer(vg, a, NULL) == 1);
	CHECK(kerned.destroyed == 2);
	CHECK(draw(vg, a, 10, "nnnn") == draw(vg, own, 10, "nnnn"));
	nvgDeleteInternal(vg);
	CHECK(whole.destroyed == 1 && quarter.destroyed == 1 && kerned.destroyed == 2 && shades.destroyed == 1 && refused.destroyed == 1);
	if (fails == 0) printf("rasterizer: OK\n");
	return fails != 0;
}
