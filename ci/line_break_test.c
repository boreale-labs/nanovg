// Host test: where nvgTextBreakLines() cuts a text and how wide it says each line is: the
// width of what is read, so that nvgTextBox() centres it; and no line begins with a closing
// mark or ends with an opening one.
//   cc -std=c99 -Wall -Isrc -Iextern/stb ci/line_break_test.c src/nanovg.c -lm -o /tmp/line_break_test
//   /tmp/line_break_test example/Roboto-Regular.ttf
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nanovg.h"

#define ATLAS 512
static float firstx[64], lasty = -1.0f; // the left of each line drawn
static int nlines, fails;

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
	int i; (void)u;(void)p;(void)c;(void)s;(void)f;
	for (i = 0; i < n; i += 6) {
		if (v[i].y != lasty && nlines < 64) firstx[nlines++] = v[i].x;
		lasty = v[i].y;
	}
}

// Every glyph is a box 8 wide in an advance of 10
static int box_measure(void* u, int glyph, float size, float shift, int* x0, int* y0, int* x1, int* y1, float* advance)
{
	(void)u;(void)glyph;(void)size;(void)shift;
	*x0 = 1; *x1 = 9; *y0 = -6; *y1 = 0; *advance = 10;
	return 1;
}
static int box_render(void* u, int glyph, float size, float shift, float tone, unsigned char* out, int w, int h, int stride)
{
	int y; (void)u;(void)glyph;(void)size;(void)shift;(void)tone;
	for (y = 0; y < h; y++) memset(out + y * stride, 255, w);
	return 1;
}

static int length(const char* s, const char* end)
{
	int n = 0;
	for (; s < end; s++) n += (*s & 0xC0) != 0x80;
	return n;
}

// `text` in `columns` columns against its lines, written with a '|' between them. A space a
// line ends with is not counted in its width.
static void lines(NVGcontext* vg, int columns, const char* text, const char* expected, int at)
{
	NVGtextRow rows[2];
	char got[512] = "";
	const char* rest = text;
	int n, i, chars = 0;
	while ((n = nvgTextBreakLines(vg, rest, NULL, columns * 10.0f, rows, 2)) != 0) {
		for (i = 0; i < n; i++) {
			const char* end = rows[i].end;
			while (end > rows[i].start && end[-1] == ' ') end--;
			if (rest != text || i > 0) strcat(got, "|");
			{
				size_t len = strlen(got), more = (size_t)(end - rows[i].start);
				memcpy(got + len, rows[i].start, more);
				got[len + more] = 0;
			}
			chars += rows[i].size;
			if (fabsf(rows[i].width - 10.0f * length(rows[i].start, end)) > 0.01f) {
				fprintf(stderr, "FAIL %d: line %d of \"%s\" is %g wide\n", at, i, text, rows[i].width);
				fails++;
			}
			if (fabsf(rows[i].maxx - (rows[i].width - 1.0f)) > 2.0f) {
				fprintf(stderr, "FAIL %d: line %d of \"%s\" ends at %g, is %g wide\n", at, i, text, rows[i].maxx, rows[i].width);
				fails++;
			}
		}
		rest = rows[n-1].next;
	}
	if (strcmp(got, expected) != 0) {
		fprintf(stderr, "FAIL %d: \"%s\"\n  expected \"%s\"\n  got      \"%s\"\n", at, text, expected, got);
		fails++;
	}
	if (chars != length(text, text + strlen(text))) {
		fprintf(stderr, "FAIL %d: \"%s\": the lines count %d characters\n", at, text, chars);
		fails++;
	}
}
#define LINES(columns, text, expected) lines(vg, columns, text, expected, __LINE__)
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FAIL %d: %s\n", __LINE__, #c); fails++; } } while (0)

static void box(NVGcontext* vg, int align, float width, const char* text)
{
	nlines = 0;
	lasty = -1.0f;
	nvgBeginFrame(vg, 400, 400, 1);
	nvgFontSize(vg, 20);
	nvgTextAlign(vg, align | NVG_ALIGN_TOP);
	nvgTextBox(vg, 0, 0, width, text, NULL);
	nvgEndFrame(vg);
}

int main(int argc, char** argv)
{
	NVGparams p; NVGcontext* vg; NVGfontRasterizer r;
	const char* ttf = argc > 1 ? argv[1] : "example/Roboto-Regular.ttf";
	int font;
	memset(&p, 0, sizeof p); memset(&r, 0, sizeof r);
	p.renderCreate = b_create; p.renderCreateTexture = b_ctex; p.renderDeleteTexture = b_dtex;
	p.renderUpdateTexture = b_utex; p.renderGetTextureSize = b_gtex; p.renderViewport = b_vp;
	p.renderCancel = b_none; p.renderFlush = b_none; p.renderFill = b_fill; p.renderStroke = b_stroke;
	p.renderTriangles = b_tri; p.renderDelete = b_none;
	vg = nvgCreateInternal(&p);
	if (vg == NULL) { fprintf(stderr, "FAIL: context\n"); return 1; }
	font = nvgCreateFont(vg, "boxes", ttf);
	if (font < 0) { fprintf(stderr, "font not found: %s\n", ttf); return 2; }
	r.measure = box_measure; r.render = box_render; r.subpixel = 1;
	CHECK(nvgSetFontRasterizer(vg, font, &r) == 1);
	nvgFontFaceId(vg, font);
	nvgFontSize(vg, 20);
	nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_TOP);

	// Words, and a word longer than its line
	LINES(9, "one two three four", "one two|three|four");
	LINES(7, "one two three four", "one two|three|four");
	LINES(4, "abcdefghij", "abcd|efgh|ij");
	LINES(5, "ab cdefghij", "ab|cdefg|hij");
	LINES(9, "one\ntwo three four", "one|two three|four");
	// Spaces past the edge stay at the end of their line, even the last ones
	LINES(3, "one   two", "one|two");
	LINES(3, "one ", "one");

	// Between ideographs, kana and syllables, but not before a closing mark
	LINES(4, "가나다라마바", "가나다라|마바");
	LINES(4, "가나다라.", "가나다|라.");
	LINES(4, "가나다라. 마", "가나다|라. 마");
	LINES(4, "漢字漢字。漢字", "漢字漢|字。漢字");
	LINES(4, "かなかな」、かな", "かなか|な」、か|な");
	LINES(4, "漢字漢字!?", "漢字漢|字!?");
	LINES(4, "漢字漢字”漢", "漢字漢|字”漢");
	// nor after an opening one
	LINES(4, "漢字漢「漢字」", "漢字漢|「漢字」");
	LINES(4, "漢字漢(漢字)", "漢字漢|(漢字)");
	// Latin next to them
	LINES(4, "漢字漢ab", "漢字漢|ab");
	LINES(4, "ab漢字漢", "ab漢字|漢");

	// A mark set off by a space, as French does
	LINES(8, "on y va ?", "on y|va ?");
	LINES(7, "on y va ?", "on y|va ?");
	LINES(7, "un « mot » de", "un|« mot »|de");
	LINES(6, "le .txt", "le|.txt");
	// Nowhere else to cut: anywhere
	LINES(3, "mot ?", "mot|?");
	LINES(2, "......", "..|..|..");

	// Each line drawn in the middle, or against the right
	box(vg, NVG_ALIGN_CENTER, 100, "one two three four");
	CHECK(nlines == 2 && firstx[0] == 15 && firstx[1] == 0);
	box(vg, NVG_ALIGN_CENTER, 90, "one two three four");
	CHECK(nlines == 3 && firstx[0] == 10 && firstx[1] == 20 && firstx[2] == 25);
	box(vg, NVG_ALIGN_RIGHT, 90, "one two three four");
	CHECK(nlines == 3 && firstx[0] == 20 && firstx[1] == 40 && firstx[2] == 50);

	nvgDeleteInternal(vg);
	if (fails == 0) printf("line breaks: ok\n");
	return fails != 0;
}
