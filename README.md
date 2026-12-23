<div align="center">

<img src=".github/readme/banner.png" alt="nanovg" width="100%">

### nanovg — Antialiased 2D vector drawing, on every screen

**2D vector · antialiased · deko3d · GL**

[![Build](https://github.com/boreale-labs/nanovg/actions/workflows/build.yml/badge.svg)](https://github.com/boreale-labs/nanovg/actions/workflows/build.yml)
[![status: internal fork](https://img.shields.io/badge/status-internal%20fork-orange)](README.md)
[![license: zlib](https://img.shields.io/badge/license-zlib-blue.svg)](LICENSE.txt)

</div>

---

This is a **fork of [NanoVG](https://github.com/memononen/nanovg)**, the small
antialiased vector graphics library with an HTML5-canvas-like API. The `aurore`
branch starts from upstream `master` (frozen since February 2026) and adds what
[Aurore](https://github.com/boreale-labs/Aurore), the Switch-like interface
library of [Boréale](https://boreale.dev/?utm_source=github&utm_medium=readme),
needs. Aurore takes it as a submodule, `library/lib/extern/nanovg`.

> [!NOTE]
> Looking for NanoVG itself? Take it from
> [memononen/nanovg](https://github.com/memononen/nanovg): this fork follows
> Aurore's needs.

## 🔧 What differs from upstream

- **More renderers**: deko3d for the Switch, first written by Adubbz; GXM for the
  Vita and a PS4 one, by xfangfang; citro3d for the New 3DS; and SDL_GPU (Vulkan,
  Metal, Direct3D 12). OpenGL stays.
- **Fewer draw calls**: consecutive triangles, convex fills and strokes of the same
  style reach the renderer as one call.
- **Text**: cleaner line breaks, letters centred on their line, letter spacing that
  keeps its fractions, fonts drawn by the system's rasterizer if the caller wants
  it, and, with FreeType, colour emoji and variable font axes.
- **Backdrop blur**, with OpenGL 3, OpenGL ES 2 and OpenGL ES 3.
- **Sturdier**: a texture the renderer refuses no longer crashes the text, and
  oversized pictures are refused before they are decoded.

[`PATCHES.md`](PATCHES.md) details most of these changes. CI compiles every
renderer; the Switch 2 (drako3d) and PS5 builds have not been tested on a console.
Changes taken from upstream pull requests and other forks use
`git cherry-pick -x`, so authors and origin stay traceable.

## 📖 Documentation

The upstream README, which documents the API, is kept in
[`docs/upstream-readme.md`](docs/upstream-readme.md). The layout:

| Folder | Content |
|---|---|
| [`src/`](src/) | The core: `nanovg.c`/`nanovg.h` and `fontstash.h` |
| [`extern/stb/`](extern/) | Submodule: the [boreale-labs/stb](https://github.com/boreale-labs/stb) fork, for `stb_image.h` and `stb_truetype.h` |
| [`backends/`](backends/) | One folder per renderer: `gl`, `deko3d` (Switch), `gxm` (Vita), `citro3d` (3DS), `ps4`, `sdlgpu` (SDL_GPU: Vulkan, Metal, Direct3D 12) |
| [`shaders/`](shaders/) | The shader sources of the backends, and the prebuilt deko3d binaries with the hash of their GLSL |
| [`example/`](example/) | The upstream examples (GL) |

A backend header is used with `src/` and `extern/stb/` on the include path, plus its own
folder. Clone with `--recurse-submodules`, or run `git submodule update --init`.

## 🤝 Contributing

Pull requests go to the `aurore` branch. Reprises from upstream and other forks
are merged with a merge commit so the original authors stay distinct; other
changes are squashed. Bugs in this fork go to this repository's issues; bugs that
also exist in upstream go to the [NanoVG tracker](https://github.com/memononen/nanovg/issues).

## 🧭 How it's made

[![Human-led, AI-assisted](https://raw.githubusercontent.com/boreale-labs/boreale/main/branding/badge-ai.svg)](https://boreale.dev/how/?utm_source=github&utm_medium=readme)

The fork is maintained by [JigSawFr](https://github.com/JigSawFr), a full-stack
engineer who has shipped production software for years, with AI coding
assistants as part of the toolbox.

- **I decide**: what is taken from upstream and other forks, and what ships.
- **AI helps write**: adapting patches, docs and tests.
- **I review everything**: every change is read, built and tested on the
  platforms before it reaches `aurore`.

The original NanoVG code is the work of its authors; nothing here calls an AI service.

## 📜 License and credits

**zlib**, unchanged from NanoVG: see [`LICENSE.txt`](LICENSE.txt). NanoVG is the
work of Mikko Mononen and its contributors; this fork keeps their copyright and
credits. Part of [Boréale](https://boreale.dev/?utm_source=github&utm_medium=readme)
with [PlayGuard](https://github.com/boreale-labs/PlayGuard),
[Pulka](https://github.com/boreale-labs/Pulka) and
[Aurore](https://github.com/boreale-labs/Aurore).

<sub>This fork is not affiliated with or endorsed by the NanoVG project.</sub>
