# Patches to embedded third-party code

Local changes to code that is not ours. Re-apply them when the file is updated
from upstream.

## `example/stb_image_write.h` (stb, public domain / MIT)

Changes made to clear CodeQL alerts (`cpp/world-writable-file-creation`,
`cpp/integer-multiplication-cast-to-long`). The file keeps its CRLF line endings.

- Output files are created through `stbiw__fopen_wb`, which uses `open()`
  (`_open()` on Windows) with mode `0644`, instead of `fopen(..., "wb")`
  (mode `0666`).
- Buffer sizes in `stbi__sbgrowf` and in the PNG encoder are computed in `size_t`
  instead of `int`.
