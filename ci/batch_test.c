// Host test of the merging of triangle calls (N5): a recording backend, no GPU.
// Text is drawn in runs of equal paint with fills in between; the merged stream must
// hold the same vertices in the same order, in fewer calls.
//   cc -std=c99 -Wall -Isrc -Iextern/stb ci/batch_test.c src/nanovg.c -lm -o /tmp/batch_test
//   /tmp/batch_test example/Roboto-Regular.ttf
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nanovg.h"

#define MAXEV 4096
typedef struct { int kind; int nverts; int npaths; unsigned long hash; } Ev; // kind: 0 triangles, 1 fill, 2 stroke
typedef struct { Ev ev[MAXEV]; int n; int tex; } Rec;

static int r_create(void* u) { (void)u; return 1; }
static int r_ctex(void* u, int t, int w, int h, int f, const unsigned char* d) { (void)t;(void)w;(void)h;(void)f;(void)d; return ++((Rec*)u)->tex; }
static int r_dtex(void* u, int i) { (void)u;(void)i; return 1; }
static int r_utex(void* u, int i, int x, int y, int w, int h, const unsigned char* d) { (void)u;(void)i;(void)x;(void)y;(void)w;(void)h;(void)d; return 1; }
static int r_gtex(void* u, int i, int* w, int* h) { (void)u;(void)i; *w = 512; *h = 512; return 1; }
static void r_vp(void* u, float w, float h, float r) { (void)u;(void)w;(void)h;(void)r; }
static void r_cancel(void* u) { (void)u; }
static void r_flush(void* u) { (void)u; }
static unsigned long g_shapehash; // order of the fill and stroke vertices, whatever the grouping
static int g_unmarked; // paths of a merged fill without the batch marker
static void push(Rec* r, int kind, int nverts, unsigned long hash) { if (r->n < MAXEV) { r->ev[r->n].kind = kind; r->ev[r->n].nverts = nverts; r->ev[r->n].npaths = 0; r->ev[r->n].hash = hash; r->n++; } }
static void hashpaths(Rec* r, int kind, const NVGpath* pa, int np) { int i, j; push(r, kind, 0, 0); r->ev[r->n-1].npaths = np; for (i = 0; i < np; i++) { const NVGvertex* v = kind == 1 ? pa[i].fill : pa[i].stroke; int n = kind == 1 ? pa[i].nfill : pa[i].nstroke; for (j = 0; j < n; j++) g_shapehash = g_shapehash * 33 + (unsigned long)(v[j].x * 16.0f) + 7 * (unsigned long)(v[j].y * 16.0f); if (kind == 1 && np > 1 && pa[0].convex == NVG_PATH_CONVEX_BATCH && pa[i].convex != NVG_PATH_CONVEX_BATCH) g_unmarked++; } }
static void r_fill(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, const float* b, const NVGpath* pa, int np) { (void)p;(void)c;(void)s;(void)f;(void)b; hashpaths((Rec*)u, 1, pa, np); }
static void r_stroke(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, float w, const NVGpath* pa, int np) { (void)p;(void)c;(void)s;(void)f;(void)w; hashpaths((Rec*)u, 2, pa, np); }
static void r_tri(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, const NVGvertex* v, int n, float f) {
	unsigned long h = 5381; int i; (void)p;(void)c;(void)s;(void)f;
	for (i = 0; i < n; i++) { h = h * 33 + (unsigned long)(v[i].x * 16.0f) + 7 * (unsigned long)(v[i].y * 16.0f); }
	push((Rec*)u, 0, n, h);
}
static void r_del(void* u) { (void)u; }

static void scene(NVGcontext* vg, int font)
{
	int i;
	nvgBeginFrame(vg, 800, 600, 1);
	nvgFontFaceId(vg, font); nvgFontSize(vg, 18);
	nvgFillColor(vg, nvgRGBA(255, 255, 255, 255));
	for (i = 0; i < 20; i++) nvgText(vg, 10, 20.0f + i * 20, "same paint run", NULL);       // 20 -> 1
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 50, 50); nvgFill(vg);                               // breaks the run
	nvgFillColor(vg, nvgRGBA(255, 0, 0, 255));
	for (i = 0; i < 5; i++) nvgText(vg, 300, 20.0f + i * 20, "red", NULL);                  // 5 -> 1
	nvgFillColor(vg, nvgRGBA(255, 255, 255, 255));
	nvgScissor(vg, 0, 0, 100, 100);
	nvgText(vg, 10, 10, "scissor", NULL);                                                   // other scissor
	nvgText(vg, 10, 30, "scissor", NULL);
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 5, 5); nvgStroke(vg);
	nvgText(vg, 10, 50, "after", NULL);
	nvgEndFrame(vg);
}

static int g_blurred;

static void shapes(NVGcontext* vg, int font)
{
	NVGpaint blur;
	int i;
	nvgBeginFrame(vg, 800, 600, 1);
	nvgFillColor(vg, nvgRGBA(0, 0, 255, 255));
	for (i = 0; i < 10; i++) { nvgBeginPath(vg); nvgRect(vg, i * 30.0f, 0, 20, 20); nvgFill(vg); }          // 10 convex -> 1
	if (nvgBackdropBlur(vg, 0, 0, 100, 100, 8, NULL, &blur)) g_blurred = 1;                                  // no such backend call: refused, and breaks no run
	nvgBeginPath(vg); nvgCircle(vg, 100, 100, 30); nvgFill(vg);                                              // convex, joins them: 11 -> 1
	nvgFillColor(vg, nvgRGBA(0, 255, 0, 255));
	nvgBeginPath(vg); nvgRect(vg, 0, 50, 20, 20); nvgFill(vg);                                               // other paint
	nvgBeginPath(vg); nvgRect(vg, 0, 100, 100, 100); nvgRect(vg, 20, 120, 60, 60); nvgPathWinding(vg, NVG_HOLE); nvgFill(vg); // not convex: alone
	nvgBeginPath(vg); nvgRect(vg, 0, 50, 20, 20); nvgFill(vg);
	nvgBeginPath(vg); nvgRect(vg, 40, 50, 20, 20); nvgFill(vg);                                              // 2 -> 1
	nvgStrokeColor(vg, nvgRGBA(255, 0, 0, 255)); nvgStrokeWidth(vg, 3);
	for (i = 0; i < 5; i++) { nvgBeginPath(vg); nvgMoveTo(vg, 0, i * 10.0f); nvgLineTo(vg, 50, i * 10.0f + 5); nvgStroke(vg); } // 5 -> 1
	nvgStrokeWidth(vg, 4);
	nvgBeginPath(vg); nvgMoveTo(vg, 0, 0); nvgLineTo(vg, 50, 5); nvgStroke(vg);                              // other width
	nvgFontFaceId(vg, font); nvgFontSize(vg, 18); nvgFillColor(vg, nvgRGBA(255, 255, 255, 255));
	nvgText(vg, 10, 20, "text", NULL);                                                                       // flushes the shapes
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 20, 20); nvgFill(vg);
	nvgEndFrame(vg);
}

static void run(Rec* r, int flags, void (*sc)(NVGcontext*, int), const char* ttf)
{
	NVGparams p; NVGcontext* vg; int font;
	memset(&p, 0, sizeof p); memset(r, 0, sizeof *r);
	p.userPtr = r; p.edgeAntiAlias = 1; p.batchFlags = flags;
	p.renderCreate = r_create; p.renderCreateTexture = r_ctex; p.renderDeleteTexture = r_dtex;
	p.renderUpdateTexture = r_utex; p.renderGetTextureSize = r_gtex; p.renderViewport = r_vp;
	p.renderCancel = r_cancel; p.renderFlush = r_flush; p.renderFill = r_fill; p.renderStroke = r_stroke;
	p.renderTriangles = r_tri; p.renderDelete = r_del;
	vg = nvgCreateInternal(&p);
	font = nvgCreateFont(vg, "f", ttf);
	if (font < 0) { fprintf(stderr, "font not found: %s\n", ttf); exit(2); }
	sc(vg, font);
	nvgDeleteInternal(vg);
}

static int check_text(const Rec* r)
{
	int i, tri = 0;
	for (i = 0; i < r->n; i++) if (r->ev[i].kind == 0) tri++;
	// Expected: tri(white run) fill tri(red) tri(scissor run) stroke tri(after) = 6 calls, 4 triangle calls.
	return !(r->n == 6 && tri == 4 && r->ev[1].kind == 1 && r->ev[4].kind == 2);
}

int main(int argc, char** argv)
{
	Rec r, off, on; int i, tri = 0, total = 0, fails = 0;
	unsigned long hoff, hon;
	const char* ttf = argc > 1 ? argv[1] : "example/Roboto-Regular.ttf";
	run(&r, 0, scene, ttf);
	for (i = 0; i < r.n; i++) { printf("%d:%s(%d) ", i, r.ev[i].kind == 0 ? "tri" : r.ev[i].kind == 1 ? "fill" : "stroke", r.ev[i].nverts); if (r.ev[i].kind == 0) { tri++; total += r.ev[i].nverts; } }
	printf("\ncalls=%d triangle-calls=%d verts=%d\n", r.n, tri, total);
	if (check_text(&r)) { fprintf(stderr, "FAIL: unexpected call stream\n"); fails++; }
	run(&r, NVG_BATCH_CONVEX_FILL | NVG_BATCH_STROKE, scene, ttf);
	if (check_text(&r)) { fprintf(stderr, "FAIL: text scene changed with batching on\n"); fails++; }

	// Shapes: same vertices in the same order, in fewer calls; none merged with the flags at 0.
	g_shapehash = 5381; g_unmarked = 0; run(&off, 0, shapes, ttf); hoff = g_shapehash;
	g_shapehash = 5381; g_unmarked = 0; run(&on, NVG_BATCH_CONVEX_FILL | NVG_BATCH_STROKE, shapes, ttf); hon = g_shapehash;
	printf("shapes: off=%d calls, on=%d calls\n", off.n, on.n);
	for (i = 0; i < on.n; i++) printf("%d:%s(%d paths) ", i, on.ev[i].kind == 0 ? "tri" : on.ev[i].kind == 1 ? "fill" : "stroke", on.ev[i].npaths);
	printf("\n");
	// off: 10+1+1+1+1+1 fills, 5+1 strokes, text, 1 fill = 23 ; on: fill(11) fill(1) fill(1) fill(2, holes) fill(2) stroke(5) stroke(1) tri fill(1) = 8
	if (off.n != 23) { fprintf(stderr, "FAIL: %d calls with batching off\n", off.n); fails++; }
	if (on.n != 8) { fprintf(stderr, "FAIL: %d calls with batching on, expected 8\n", on.n); fails++; }
	if (on.ev[0].kind != 1 || on.ev[0].npaths != 11 || on.ev[3].npaths != 2 || on.ev[4].kind != 2 || on.ev[4].npaths != 5) { fprintf(stderr, "FAIL: unexpected groups\n"); fails++; }
	if (hoff != hon) { fprintf(stderr, "FAIL: vertices differ between the two streams\n"); fails++; }
	if (g_unmarked != 0) { fprintf(stderr, "FAIL: merged fill paths without NVG_PATH_CONVEX_BATCH\n"); fails++; }
	if (g_blurred) { fprintf(stderr, "FAIL: a backdrop blur without a backend for it\n"); fails++; }
	if (fails) return 1;
	printf("OK\n");
	return 0;
}
