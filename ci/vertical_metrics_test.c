// Host test: where a text aligned to the top, the middle or the bottom is drawn. A line is
// 1 em tall, and the middle of the font's ascent and descent is on its middle, both in em.
//   cc -std=c99 -Wall -Isrc -Iextern/stb ci/vertical_metrics_test.c src/nanovg.c -lm -o /tmp/vertical_metrics_test
//   /tmp/vertical_metrics_test example/Roboto-Regular.ttf
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nanovg.h"

#define ATLAS 512
static float drawny; // the top of the last glyph drawn
static int fails;

static int b_create(void* u) { (void)u; return 1; }
static int b_ctex(void* u, int t, int w, int h, int f, const unsigned char* d) { (void)u;(void)t;(void)w;(void)h;(void)f;(void)d; return 1; }
static int b_dtex(void* u, int i) { (void)u;(void)i; return 1; }
static int b_utex(void* u, int i, int x, int y, int w, int h, const unsigned char* d) { (void)u;(void)i;(void)x;(void)y;(void)w;(void)h;(void)d; return 1; }
static int b_gtex(void* u, int i, int* w, int* h) { (void)u;(void)i; *w = *h = ATLAS; return 1; }
static void b_vp(void* u, float w, float h, float r) { (void)u;(void)w;(void)h;(void)r; }
static void b_none(void* u) { (void)u; }
static void b_fill(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, const float* b, const NVGpath* pa, int np) { (void)u;(void)p;(void)c;(void)s;(void)f;(void)b;(void)pa;(void)np; }
static void b_stroke(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, float w, const NVGpath* pa, int np) { (void)u;(void)p;(void)c;(void)s;(void)f;(void)w;(void)pa;(void)np; }
static void b_tri(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, const NVGvertex* v, int n, float f)
{
	(void)u;(void)p;(void)c;(void)s;(void)f;
	if (n > 0) drawny = v[0].y;
}

static void near(float got, float expected, float margin, const char* what, const char* font)
{
	if (fabsf(got - expected) > margin) {
		fprintf(stderr, "FAIL %s, %s: %g, expected %g\n", font, what, got, expected);
		fails++;
	}
}

static int s16(const unsigned char* p) { return (short)((p[0] << 8) | p[1]); }
static void put16(unsigned char* p, int v) { p[0] = (unsigned char)((v >> 8) & 255); p[1] = (unsigned char)(v & 255); }

static unsigned char* table(unsigned char* ttf, const char* tag)
{
	int i, n = s16(ttf + 4);
	for (i = 0; i < n; i++) {
		unsigned char* e = ttf + 12 + 16 * i;
		if (memcmp(e, tag, 4) == 0)
			return ttf + (((unsigned)e[8] << 24) | (e[9] << 16) | (e[10] << 8) | e[11]);
	}
	return NULL;
}

static float drawn(NVGcontext* vg, int font, float size, int align)
{
	nvgBeginFrame(vg, 400, 400, 1); // forgets the font
	nvgFontFaceId(vg, font);
	nvgFontSize(vg, size);
	nvgTextAlign(vg, NVG_ALIGN_LEFT | align);
	nvgText(vg, 10, 200, "H", NULL);
	nvgEndFrame(vg);
	return drawny;
}

// The font with another ascent, descent and line gap, in thousandths of an em (0, 0, 0: its own)
static void check(NVGcontext* vg, const unsigned char* file, int len, const char* name, int ascent, int descent, int gap)
{
	const float size = 100;
	unsigned char* ttf = malloc((size_t)len);
	unsigned char *hhea, *head;
	float asc, desc, lineh, middle, base, bounds[4];
	int upem, font;

	memcpy(ttf, file, (size_t)len);
	hhea = table(ttf, "hhea");
	head = table(ttf, "head");
	upem = s16(head + 18);
	if (ascent != 0) {
		put16(hhea + 4, ascent * upem / 1000);
		put16(hhea + 6, descent * upem / 1000);
		put16(hhea + 8, gap * upem / 1000);
	}
	// How far the font's own middle is above its baseline
	middle = size * (s16(hhea + 4) + s16(hhea + 6)) / 2.0f / upem;

	font = nvgCreateFontMem(vg, name, ttf, len, 1);
	nvgFontFaceId(vg, font);
	nvgFontSize(vg, size);
	nvgTextMetrics(vg, &asc, &desc, &lineh);
	near(lineh, size, 0.01f, "line height", name);
	near(asc - desc, size, 0.01f, "ascender to descender", name);
	near((asc + desc) / 2, middle, 0.01f, "middle", name);

	// Drawn on whole pixels, hence the margin
	base = drawn(vg, font, size, NVG_ALIGN_BASELINE);
	near(drawn(vg, font, size, NVG_ALIGN_MIDDLE) - base, middle, 1.0f, "drawn at the middle", name);
	near(drawn(vg, font, size, NVG_ALIGN_TOP) - base, middle + size / 2, 1.0f, "drawn at the top", name);
	near(drawn(vg, font, size, NVG_ALIGN_BOTTOM) - base, middle - size / 2, 1.0f, "drawn at the bottom", name);

	// The line's box is where it was asked, whatever the font
	nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	nvgTextBounds(vg, 0, 200, "H", NULL, bounds);
	near(bounds[1], 200 - size / 2, 0.01f, "top of the bounds", name);
	near(bounds[3], 200 + size / 2, 0.01f, "bottom of the bounds", name);
}

int main(int argc, char** argv)
{
	NVGparams params;
	NVGcontext* vg;
	unsigned char* file;
	long len;
	FILE* f = argc > 1 ? fopen(argv[1], "rb") : NULL;
	if (f == NULL) { fprintf(stderr, "usage: vertical_metrics_test font.ttf\n"); return 2; }
	fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET);
	file = malloc((size_t)len);
	if (fread(file, 1, (size_t)len, f) != (size_t)len) return 2;
	fclose(f);

	memset(&params, 0, sizeof params);
	params.renderCreate = b_create; params.renderCreateTexture = b_ctex; params.renderDeleteTexture = b_dtex;
	params.renderUpdateTexture = b_utex; params.renderGetTextureSize = b_gtex; params.renderViewport = b_vp;
	params.renderCancel = b_none; params.renderFlush = b_none; params.renderFill = b_fill;
	params.renderStroke = b_stroke; params.renderTriangles = b_tri; params.renderDelete = b_none;
	vg = nvgCreateInternal(&params);
	if (vg == NULL) return 2;

	check(vg, file, (int)len, "the font", 0, 0, 0);
	check(vg, file, (int)len, "1 em tall", 880, -120, 0);
	check(vg, file, (int)len, "taller than its em", 1069, -293, 0);
	check(vg, file, (int)len, "with a line gap", 905, -212, 200);

	nvgDeleteInternal(vg);
	free(file);
	printf(fails ? "vertical_metrics_test: %d failures\n" : "vertical_metrics_test: OK\n", fails);
	return fails != 0;
}
