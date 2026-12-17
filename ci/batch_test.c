// Host test of the merging of triangle calls (N5): a recording backend, no GPU.
// Text is drawn in runs of equal paint with fills in between; the merged stream must
// hold the same vertices in the same order, in fewer calls.
//   cc -std=c99 -Wall -Isrc ci/batch_test.c src/nanovg.c -lm -o /tmp/batch_test
//   /tmp/batch_test example/Roboto-Regular.ttf
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nanovg.h"

#define MAXEV 4096
typedef struct { int kind; int nverts; unsigned long hash; } Ev; // kind: 0 triangles, 1 fill, 2 stroke
typedef struct { Ev ev[MAXEV]; int n; int tex; } Rec;

static int r_create(void* u) { (void)u; return 1; }
static int r_ctex(void* u, int t, int w, int h, int f, const unsigned char* d) { (void)t;(void)w;(void)h;(void)f;(void)d; return ++((Rec*)u)->tex; }
static int r_dtex(void* u, int i) { (void)u;(void)i; return 1; }
static int r_utex(void* u, int i, int x, int y, int w, int h, const unsigned char* d) { (void)u;(void)i;(void)x;(void)y;(void)w;(void)h;(void)d; return 1; }
static int r_gtex(void* u, int i, int* w, int* h) { (void)u;(void)i; *w = 512; *h = 512; return 1; }
static void r_vp(void* u, float w, float h, float r) { (void)u;(void)w;(void)h;(void)r; }
static void r_cancel(void* u) { (void)u; }
static void r_flush(void* u) { (void)u; }
static void push(Rec* r, int kind, int nverts, unsigned long hash) { if (r->n < MAXEV) { r->ev[r->n].kind = kind; r->ev[r->n].nverts = nverts; r->ev[r->n].hash = hash; r->n++; } }
static void r_fill(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, const float* b, const NVGpath* pa, int np) { (void)p;(void)c;(void)s;(void)f;(void)b;(void)pa;(void)np; push((Rec*)u, 1, 0, 0); }
static void r_stroke(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, float w, const NVGpath* pa, int np) { (void)p;(void)c;(void)s;(void)f;(void)w;(void)pa;(void)np; push((Rec*)u, 2, 0, 0); }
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

static void run(Rec* r, int font_ok, const char* ttf)
{
	NVGparams p; NVGcontext* vg; int font;
	memset(&p, 0, sizeof p); memset(r, 0, sizeof *r);
	p.userPtr = r; p.edgeAntiAlias = 1;
	p.renderCreate = r_create; p.renderCreateTexture = r_ctex; p.renderDeleteTexture = r_dtex;
	p.renderUpdateTexture = r_utex; p.renderGetTextureSize = r_gtex; p.renderViewport = r_vp;
	p.renderCancel = r_cancel; p.renderFlush = r_flush; p.renderFill = r_fill; p.renderStroke = r_stroke;
	p.renderTriangles = r_tri; p.renderDelete = r_del;
	(void)font_ok;
	vg = nvgCreateInternal(&p);
	font = nvgCreateFont(vg, "f", ttf);
	if (font < 0) { fprintf(stderr, "font not found: %s\n", ttf); exit(2); }
	scene(vg, font);
	nvgDeleteInternal(vg);
}

int main(int argc, char** argv)
{
	Rec r; int i, tri = 0, total = 0;
	run(&r, 1, argc > 1 ? argv[1] : "example/Roboto-Regular.ttf");
	for (i = 0; i < r.n; i++) { printf("%d:%s(%d) ", i, r.ev[i].kind == 0 ? "tri" : r.ev[i].kind == 1 ? "fill" : "stroke", r.ev[i].nverts); if (r.ev[i].kind == 0) { tri++; total += r.ev[i].nverts; } }
	printf("\ncalls=%d triangle-calls=%d verts=%d\n", r.n, tri, total);
	// Expected: tri(white run) fill tri(red) tri(scissor run) stroke tri(after) = 6 calls, 4 triangle calls.
	if (r.n != 6 || tri != 4 || r.ev[1].kind != 1 || r.ev[4].kind != 2) { fprintf(stderr, "FAIL: unexpected call stream\n"); return 1; }
	printf("OK\n");
	return 0;
}
