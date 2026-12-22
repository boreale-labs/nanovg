// Host test: a texture the backend cannot create (out of memory) must not take the
// program down. The font atlas keeps working, drops what does not fit, and grows again
// once the backend has memory back.
//   cc -std=c99 -Wall -Isrc -Iextern/stb ci/texture_fail_test.c src/nanovg.c -lm -o /tmp/texture_fail_test
//   /tmp/texture_fail_test example/Roboto-Regular.ttf
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "nanovg.h"

#define MAXTEX 64
typedef struct { int w[MAXTEX], h[MAXTEX], live[MAXTEX]; int n; int fail; int created, failed, bad; } Rec;

static int r_create(void* u) { (void)u; return 1; }
static int r_ctex(void* u, int t, int w, int h, int f, const unsigned char* d)
{
	Rec* r = (Rec*)u; (void)t; (void)f; (void)d;
	if (r->fail || r->n >= MAXTEX - 1) { r->failed++; return 0; }
	r->n++; r->w[r->n] = w; r->h[r->n] = h; r->live[r->n] = 1; r->created++;
	return r->n;
}
static int r_dtex(void* u, int i) { Rec* r = (Rec*)u; if (i <= 0 || i > r->n || !r->live[i]) { r->bad++; return 0; } r->live[i] = 0; return 1; }
static int r_utex(void* u, int i, int x, int y, int w, int h, const unsigned char* d)
{ Rec* r = (Rec*)u; (void)x;(void)y;(void)w;(void)h;(void)d; if (i <= 0 || i > r->n || !r->live[i]) { r->bad++; return 0; } return 1; }
static int r_gtex(void* u, int i, int* w, int* h)
{ Rec* r = (Rec*)u; if (i <= 0 || i > r->n || !r->live[i]) { r->bad++; *w = *h = 0; return 0; } *w = r->w[i]; *h = r->h[i]; return 1; }
static void r_vp(void* u, float w, float h, float r) { (void)u;(void)w;(void)h;(void)r; }
static void r_cancel(void* u) { (void)u; }
static void r_flush(void* u) { (void)u; }
static void r_fill(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, const float* b, const NVGpath* pa, int np) { (void)u;(void)p;(void)c;(void)s;(void)f;(void)b;(void)pa;(void)np; }
static void r_stroke(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, float f, float w, const NVGpath* pa, int np) { (void)u;(void)p;(void)c;(void)s;(void)f;(void)w;(void)pa;(void)np; }
static void r_tri(void* u, NVGpaint* p, NVGcompositeOperationState c, NVGscissor* s, const NVGvertex* v, int n, float f) { Rec* r = (Rec*)u; (void)p;(void)c;(void)s;(void)v;(void)n;(void)f; if (p->image <= 0 || p->image > r->n || !r->live[p->image]) r->bad++; }
static void r_del(void* u) { (void)u; }

// Many sizes of many glyphs: far more than one 512x512 atlas holds.
static void frame(NVGcontext* vg, int font)
{
	int i, j; char buf[64];
	nvgBeginFrame(vg, 800, 600, 1);
	nvgFontFaceId(vg, font);
	nvgFillColor(vg, nvgRGBA(255, 255, 255, 255));
	for (i = 0; i < 60; i++) {
		nvgFontSize(vg, 14.0f + (float)i * 1.5f);
		for (j = 0; j < 8; j++) { snprintf(buf, sizeof buf, "Atlas test %d-%d ABCDEFGHIJKLMNOPQRSTUVWXYZ", i, j); nvgText(vg, 5, 10.0f + (float)(i % 30) * 18, buf, NULL); }
	}
	nvgEndFrame(vg);
}

int main(int argc, char** argv)
{
	static Rec r; NVGparams p; NVGcontext* vg; int font, i, fails = 0;
	const char* ttf = argc > 1 ? argv[1] : "example/Roboto-Regular.ttf";
	memset(&p, 0, sizeof p);
	p.userPtr = &r; p.edgeAntiAlias = 1;
	p.renderCreate = r_create; p.renderCreateTexture = r_ctex; p.renderDeleteTexture = r_dtex;
	p.renderUpdateTexture = r_utex; p.renderGetTextureSize = r_gtex; p.renderViewport = r_vp;
	p.renderCancel = r_cancel; p.renderFlush = r_flush; p.renderFill = r_fill; p.renderStroke = r_stroke;
	p.renderTriangles = r_tri; p.renderDelete = r_del;
	vg = nvgCreateInternal(&p);
	if (vg == NULL) { fprintf(stderr, "FAIL: context\n"); return 1; }
	font = nvgCreateFont(vg, "f", ttf);
	if (font < 0) { fprintf(stderr, "font not found: %s\n", ttf); return 2; }

	// 1. The backend refuses every new texture: text is dropped, nothing crashes.
	r.fail = 1;
	for (i = 0; i < 3; i++) frame(vg, font);
	printf("refused: failed=%d bad=%d\n", r.failed, r.bad);
	if (r.failed == 0) { fprintf(stderr, "FAIL: the test never hit a refused texture\n"); fails++; }
	if (r.bad != 0) { fprintf(stderr, "FAIL: %d calls with an invalid texture\n", r.bad); fails++; }

	// 2. Memory is back: the atlas grows again and text is drawn on valid textures.
	r.fail = 0;
	for (i = 0; i < 3; i++) frame(vg, font);
	printf("recovered: created=%d bad=%d\n", r.created, r.bad);
	if (r.created < 2) { fprintf(stderr, "FAIL: the atlas did not grow after recovery\n"); fails++; }
	if (r.bad != 0) { fprintf(stderr, "FAIL: %d calls with an invalid texture after recovery\n", r.bad); fails++; }

	nvgDeleteInternal(vg);
	if (r.bad != 0) { fprintf(stderr, "FAIL: %d invalid texture calls\n", r.bad); fails++; }
	if (fails) return 1;
	printf("OK\n");
	return 0;
}
