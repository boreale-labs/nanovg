/* nvgBackdropBlur() on a real GL context, against a Gaussian computed here.
   No window or GPU needed: an EGL surfaceless context, Mesa's software renderer will do.
     cc -std=c99 -Wall -Isrc -Iextern/stb -Ibackends/gl ci/gl_blur_test.c src/nanovg.c -lEGL -lGL -lm -o gl_blur_test
     cc -std=c99 -Wall -DCHECK_GLES2 ... -lEGL -lGLESv2 -lm   (or -DCHECK_GLES3)
     ./gl_blur_test */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include "nanovg.h"
#if defined(CHECK_GLES2)
#include <GLES2/gl2.h>
#define NANOVG_GLES2_IMPLEMENTATION
#define CREATE nvgCreateGLES2
#define DELETE nvgDeleteGLES2
#elif defined(CHECK_GLES3)
#include <GLES3/gl3.h>
#define NANOVG_GLES3_IMPLEMENTATION
#define CREATE nvgCreateGLES3
#define DELETE nvgDeleteGLES3
#else
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#define NANOVG_GL3_IMPLEMENTATION
#define CREATE nvgCreateGL3
#define DELETE nvgDeleteGL3
#endif
#include "nanovg_gl.h"

#define W 320
#define H 240
static unsigned char before[W*H*4], after[W*H*4];
static int failures = 0;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int makeContext(void)
{
	PFNEGLGETPLATFORMDISPLAYEXTPROC getDisplay = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
	EGLDisplay dpy;
	EGLContext ctx;
	EGLConfig config;
	EGLint n;
#if defined(CHECK_GLES2) || defined(CHECK_GLES3)
	EGLint attribs[] = { EGL_CONTEXT_MAJOR_VERSION, 2, EGL_NONE };
	EGLint configAttribs[] = { EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_NONE };
#ifdef CHECK_GLES3
	attribs[1] = 3;
#endif
	EGLenum api = EGL_OPENGL_ES_API;
#else
	EGLint attribs[] = { EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 2, EGL_CONTEXT_OPENGL_PROFILE_MASK, EGL_CONTEXT_OPENGL_CORE_PROFILE_BIT, EGL_NONE };
	EGLint configAttribs[] = { EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_BIT, EGL_NONE };
	EGLenum api = EGL_OPENGL_API;
#endif
	if (getDisplay == NULL) return 0;
	dpy = getDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL);
	if (!eglInitialize(dpy, NULL, NULL) || !eglBindAPI(api)) return 0;
	if (!eglChooseConfig(dpy, configAttribs, &config, 1, &n) || n < 1) return 0;
	ctx = eglCreateContext(dpy, config, EGL_NO_CONTEXT, attribs);
	return ctx != EGL_NO_CONTEXT && eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, ctx);
}

/* A backdrop with nothing symmetrical in it: a flip or a shift of one pixel shows */
static void backdrop(NVGcontext* vg)
{
	int i;
	nvgBeginPath(vg); nvgRect(vg, 0, 0, W, H); nvgFillColor(vg, nvgRGB(240, 240, 235)); nvgFill(vg);
	for (i = 0; i < 9; i++) {
		nvgBeginPath(vg);
		nvgRect(vg, 7.0f + i * 37, 11.0f + i * 23, 25, 30 + i * 3);
		nvgFillColor(vg, nvgRGB(20 + i * 25, 200 - i * 20, i % 2 ? 230 : 40));
		nvgFill(vg);
	}
	nvgBeginPath(vg); nvgRect(vg, 200, 20, 90, 60); nvgFillColor(vg, nvgRGB(200, 30, 30)); nvgFill(vg);
}

static void begin(NVGcontext* vg, float ratio)
{
	glClearColor(0, 0, 0, 1);
	glClear(GL_COLOR_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
	nvgBeginFrame(vg, W / ratio, H / ratio, ratio);
	nvgScale(vg, 1 / ratio, 1 / ratio);
}

static void readPixels(unsigned char* out)
{
	int y;
	static unsigned char row[W*4];
	glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, out);
	for (y = 0; y < H / 2; y++) {
		memcpy(row, out + y*W*4, W*4);
		memcpy(out + y*W*4, out + (H-1-y)*W*4, W*4);
		memcpy(out + (H-1-y)*W*4, row, W*4);
	}
}

/* The Gaussian of `before` at one pixel; the picture's edge repeats */
static void gauss(int x, int y, float sigma, float* rgb)
{
	int r = (int)ceilf(sigma * 3.5f), i, j, c;
	float sum = 0;
	rgb[0] = rgb[1] = rgb[2] = 0;
	for (j = -r; j <= r; j++) for (i = -r; i <= r; i++) {
		int px = x+i < 0 ? 0 : x+i >= W ? W-1 : x+i, py = y+j < 0 ? 0 : y+j >= H ? H-1 : y+j;
		float k = expf(-0.5f * (i*i + j*j) / (sigma*sigma));
		sum += k;
		for (c = 0; c < 3; c++) rgb[c] += k * before[(py*W+px)*4+c];
	}
	for (c = 0; c < 3; c++) rgb[c] /= sum;
}

/* `after` inside the rectangle is the blur of `before`, and outside is `before` */
static void compare(const char* name, int x0, int y0, int w, int h, float sigma, float tolerance)
{
	int x, y, c, outside = 0;
	float worst = 0;
	for (y = 0; y < H; y++) for (x = 0; x < W; x++) {
		const unsigned char* a = after + (y*W+x)*4;
		if (x >= x0 && x < x0+w && y >= y0 && y < y0+h) {
			float rgb[3];
			if ((x - x0) % 5 && x != x0+w-1) continue;
			if ((y - y0) % 5 && y != y0+h-1) continue;
			gauss(x, y, sigma, rgb);
			for (c = 0; c < 3; c++) worst = fmaxf(worst, fabsf(rgb[c] - a[c]));
		} else if (memcmp(a, before + (y*W+x)*4, 3) != 0) outside++;
	}
	printf("%-28s sigma %5.1f: worst difference %.2f/255, %d pixels touched outside\n", name, sigma, worst, outside);
	CHECK(worst <= tolerance, "%s: %.2f is over %.2f", name, worst, tolerance);
	CHECK(outside == 0, "%s: %d pixels outside", name, outside);
}

static void blurOnce(NVGcontext* vg, const char* name, int x, int y, int w, int h, float sigma, float ratio, float tolerance)
{
	NVGpaint paint;
	begin(vg, ratio); backdrop(vg); nvgEndFrame(vg); readPixels(before);
	begin(vg, ratio); backdrop(vg);
	CHECK(nvgBackdropBlur(vg, x, y, w, h, sigma, NULL, &paint) == 1, "%s: refused", name);
	nvgShapeAntiAlias(vg, 0);
	nvgBeginPath(vg); nvgRect(vg, x, y, w, h); nvgFillPaint(vg, paint); nvgFill(vg);
	nvgEndFrame(vg); readPixels(after);
	compare(name, x, y, w, h, sigma, tolerance);
	CHECK(glGetError() == GL_NO_ERROR, "%s: GL error", name);
}

int main(void)
{
	NVGcontext* vg;
	NVGpaint paint, second;
	GLuint fbo, color, stencil;
	GLint bound = 0, vp[4];
	const unsigned char* p;

	if (!makeContext()) { printf("no surfaceless EGL context here\n"); return 77; }
	printf("%s\n", (const char*)glGetString(GL_VERSION));
	glGenTextures(1, &color); glBindTexture(GL_TEXTURE_2D, color);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glGenRenderbuffers(1, &stencil); glBindRenderbuffer(GL_RENDERBUFFER, stencil);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_STENCIL_INDEX8, W, H);
	glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_STENCIL_ATTACHMENT, GL_RENDERBUFFER, stencil);
	CHECK(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE, "framebuffer");
	glViewport(0, 0, W, H);

	vg = CREATE(NVG_ANTIALIAS | NVG_STENCIL_STROKES | NVG_DEBUG);
	CHECK(vg != NULL, "context");
	if (vg == NULL) return 1;

	blurOnce(vg, "small kernel", 60, 50, 140, 90, 3, 1, 2.5f);
	blurOnce(vg, "one halving", 60, 50, 140, 90, 7, 1, 2.5f);
	blurOnce(vg, "two halvings", 61, 53, 141, 91, 15, 1, 2.5f);
	blurOnce(vg, "three halvings", 60, 50, 140, 90, 30, 1, 2.5f);
	blurOnce(vg, "top left corner", 0, 0, 120, 40, 10, 1, 2.5f);
	blurOnce(vg, "bottom right corner", 200, 190, 120, 50, 10, 1, 2.5f);
	blurOnce(vg, "whole view", 0, 0, W, H, 12, 1, 2.5f);
	blurOnce(vg, "view of half the pixels", 60, 50, 140, 90, 10, 2, 2.5f);

	/* The caller's framebuffer and viewport come back */
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &bound); glGetIntegerv(GL_VIEWPORT, vp);
	CHECK(bound == (GLint)fbo && vp[2] == W && vp[3] == H, "state not restored");

	/* Under a transform, the same place gives the same picture */
	begin(vg, 1); backdrop(vg); nvgEndFrame(vg); readPixels(before);
	begin(vg, 1); backdrop(vg);
	nvgTranslate(vg, 60, 50); nvgScale(vg, 2, 2);
	CHECK(nvgBackdropBlur(vg, 0, 0, 70, 45, 5, NULL, &paint) == 1, "transform: refused");
	nvgShapeAntiAlias(vg, 0);
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 70, 45); nvgFillPaint(vg, paint); nvgFill(vg);
	nvgEndFrame(vg); readPixels(after);
	compare("transform", 60, 50, 140, 90, 10, 2.5f);

	/* Two in a frame: the second sees the first; what is drawn later is not blurred */
	begin(vg, 1);
	nvgBeginPath(vg); nvgRect(vg, 0, 0, W, H); nvgFillColor(vg, nvgRGB(255, 255, 255)); nvgFill(vg);
	CHECK(nvgBackdropBlur(vg, 0, 0, 100, 100, 8, NULL, &paint) == 1, "first");
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 100, 100); nvgFillPaint(vg, paint); nvgFill(vg);
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 160, 120); nvgFillColor(vg, nvgRGB(255, 0, 0)); nvgFill(vg);
	CHECK(nvgBackdropBlur(vg, 20, 20, 60, 60, 4, NULL, &second) == 1, "second");
	nvgBeginPath(vg); nvgRect(vg, 0, 0, W, H); nvgFillColor(vg, nvgRGB(0, 0, 255)); nvgFill(vg);
	nvgBeginPath(vg); nvgRect(vg, 20, 20, 60, 60); nvgFillPaint(vg, second); nvgFill(vg);
	nvgEndFrame(vg); readPixels(after);
	p = after + (50*W+50)*4;
	CHECK(p[0] > 252 && p[1] < 3 && p[2] < 3, "second blur: %d %d %d", p[0], p[1], p[2]);
	p = after + (200*W+300)*4;
	CHECK(p[0] == 0 && p[2] == 255, "drawn after: %d %d %d", p[0], p[1], p[2]);

	/* The filter: a flat backdrop makes it exact */
	{
		NVGbackdropFilter filter;
		int want[3][3] = { { 255, 97, 35 }, { 127, 127, 127 }, { 255, 184, 157 } }, i, c;
		/* saturate(1.8) of (200, 110, 76), saturate(0), then a lightness of 202/255 in full */
		float saturations[3] = { 1.8f, 0.0f, 1.0f };
		for (i = 0; i < 3; i++) {
			filter.saturation = saturations[i];
			filter.luminosity = i == 2 ? nvgRGB(202, 202, 202) : nvgRGBA(0, 0, 0, 0);
			begin(vg, 1);
			nvgBeginPath(vg); nvgRect(vg, 0, 0, W, H); nvgFillColor(vg, nvgRGB(200, 110, 76)); nvgFill(vg);
			CHECK(nvgBackdropBlur(vg, 20, 20, 60, 60, 8, &filter, &paint) == 1, "filter %d", i);
			nvgBeginPath(vg); nvgRect(vg, 20, 20, 60, 60); nvgFillPaint(vg, paint); nvgFill(vg);
			nvgEndFrame(vg); readPixels(after);
			p = after + (50*W+50)*4;
			for (c = 0; c < 3; c++) CHECK(abs(p[c] - want[i][c]) <= 2, "filter %d: %d %d %d", i, p[0], p[1], p[2]);
		}
	}

	/* Refused: off the view, empty, under a stencil */
	begin(vg, 1);
	CHECK(nvgBackdropBlur(vg, W + 5, 0, 50, 50, 8, NULL, &paint) == 0, "off the view");
	CHECK(nvgBackdropBlur(vg, 0, 0, 0, 50, 8, NULL, &paint) == 0, "empty");
	CHECK(nvgBackdropBlur(vg, 0, 0, 50, 50, 0, NULL, &paint) == 0, "no blur");
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 50, 50); nvgFillColor(vg, nvgRGB(0, 0, 0)); nvgStencil(vg);
	CHECK(nvgBackdropBlur(vg, 0, 0, 50, 50, 8, NULL, &paint) == 0, "stencil");
	nvgBeginPath(vg); nvgRect(vg, 0, 0, 50, 50); nvgStencilClear(vg);
	CHECK(nvgBackdropBlur(vg, 0, 0, 50, 50, 8, NULL, &paint) == 1, "after the stencil");
	nvgCancelFrame(vg);

	CHECK(glGetError() == GL_NO_ERROR, "GL error left");
	DELETE(vg);
	CHECK(glGetError() == GL_NO_ERROR, "GL error at the end");
	printf(failures ? "%d failure(s)\n" : "ok\n", failures);
	return failures ? 1 : 0;
}
