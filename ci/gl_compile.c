/* Compile check of the GL backend: the implementation is built from a small
   translation unit, against the system's GL headers (no GL context needed). */
#define GL_GLEXT_PROTOTYPES 1
#include <GL/gl.h>
#include <GL/glext.h>
#include "nanovg.h"
#if defined(CHECK_GL2)
#define NANOVG_GL2_IMPLEMENTATION
#else
#define NANOVG_GL3_IMPLEMENTATION
#endif
#include "nanovg_gl.h"
#include "nanovg_gl_utils.h"
