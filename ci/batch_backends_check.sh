#!/bin/sh
# Host check (no SDK, no GPU) that every backend which draws convex fills and strokes
# registers with the core's merging (NVGparams.batchFlags) and accepts the merged fill
# (convex == NVG_PATH_CONVEX_BATCH). The GL backend is built by its own job; the others
# are compiled in the devkit images. The drawing itself is checked on a console.
set -e
fail=0
for f in backends/gl/nanovg_gl.h backends/deko3d/nanovg_dk.h backends/gxm/nanovg_gxm.h \
         backends/citro3d/nanovg_citro3d.h backends/sdlgpu/nanovg_sdlgpu.h; do
	for pat in 'batchFlags' 'NVG_BATCH_CONVEX_FILL' 'NVG_BATCH_STROKE' 'NVG_PATH_CONVEX_BATCH'; do
		if ! grep -q "$pat" "$f"; then echo "FAIL: $f lacks $pat"; fail=1; fi
	done
done
exit $fail
