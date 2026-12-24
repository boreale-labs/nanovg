<div align="center">

<picture>
  <source media="(prefers-color-scheme: light)" srcset=".github/readme/banner-light.webp">
  <img src=".github/readme/banner-dark.webp" alt="nanovg: Boréale's fork of NanoVG, 2D vector drawing in C" width="760">
</picture>

</div>

# nanovg

A fork of [NanoVG](https://github.com/memononen/nanovg), the small antialiased vector graphics library with an API modelled on the HTML5 canvas. The `aurore` branch is upstream's `master` plus what is listed below.

It draws the interfaces of [Aurore](https://github.com/boreale-labs/Aurore), the UI library of [Boréale](https://boreale.dev/?utm_source=github&utm_medium=readme), which includes it as the submodule `library/lib/extern/nanovg`. [PlayGuard](https://github.com/boreale-labs/PlayGuard) and [Pulka](https://github.com/boreale-labs/Pulka) get it through Aurore.

[![Build](https://github.com/boreale-labs/nanovg/actions/workflows/build.yml/badge.svg)](https://github.com/boreale-labs/nanovg/actions/workflows/build.yml)
[![status: internal fork](https://img.shields.io/badge/status-internal%20fork-orange)](README.md)
[![license: zlib](https://img.shields.io/badge/license-zlib-blue.svg)](LICENSE.txt)

[Local changes](PATCHES.md) · [Upstream's README, with the API](docs/upstream-readme.md)

> [!NOTE]
> Looking for NanoVG itself? Take it from [memononen/nanovg](https://github.com/memononen/nanovg). This fork follows Aurore's needs.

## What differs from upstream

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

[`PATCHES.md`](PATCHES.md) details most of these changes.

> [!WARNING]
> CI compiles every renderer. The Switch 2 (drako3d) and PS5 builds have not been tested on a console.

## Following upstream

- `master` mirrors `memononen/nanovg` and takes no commit of ours. `aurore` contains all of it, up to [`ce3bf74`](https://github.com/memononen/nanovg/commit/ce3bf745eb2d2dbc14a50bf2446783f691ac4353) (2026-02-19), its last commit so far.
- Changes from upstream pull requests and other forks are taken with `git cherry-pick -x`, so that each commit keeps its author and says where it comes from.
- `stb_image.h` and `stb_truetype.h` come from the [boreale-labs/stb](https://github.com/boreale-labs/stb) fork, a submodule: change them there, then move the pin here.

## Use it

```sh
git clone --recurse-submodules https://github.com/boreale-labs/nanovg
cd nanovg
cc -std=c99 -Isrc -Iextern/stb -c src/nanovg.c
```

Compile `src/nanovg.c`, and include the header of one backend with `src/`, `extern/stb/` and the backend's folder on the include path. The API is upstream's.

## Layout

| Folder | Content |
|---|---|
| [`src/`](src/) | The core: `nanovg.c`/`nanovg.h` and `fontstash.h` |
| [`extern/stb/`](extern/) | Submodule: the [boreale-labs/stb](https://github.com/boreale-labs/stb) fork, for `stb_image.h` and `stb_truetype.h` |
| [`backends/`](backends/) | One folder per renderer: `gl`, `deko3d` (Switch), `gxm` (Vita), `citro3d` (3DS), `ps4`, `sdlgpu` (SDL_GPU: Vulkan, Metal, Direct3D 12) |
| [`shaders/`](shaders/) | The shader sources of the backends, and the prebuilt deko3d binaries with the hash of their GLSL |
| [`example/`](example/) | The upstream examples (GL) |
| [`ci/`](ci/) | The fork's tests: draw calls merged, line breaks, vertical metrics, blur, refused textures |

## Contributing

Pull requests go to the `aurore` branch. Those that bring commits from upstream or another fork are merged with a merge commit, so that the original authors stay distinct; the others are squashed. Bugs of this fork go to [its issues](https://github.com/boreale-labs/nanovg/issues), bugs NanoVG has too to [NanoVG's](https://github.com/memononen/nanovg/issues).

## How it's made

[![Human-led, AI-assisted](https://raw.githubusercontent.com/boreale-labs/boreale/main/branding/badge-ai.svg)](https://boreale.dev/how/?utm_source=github&utm_medium=readme)

The fork is maintained by [JigSawFr](https://github.com/JigSawFr), a full-stack
engineer who has shipped production software for years, with AI coding
assistants as part of the toolbox.

- **I decide**: what is taken from upstream and other forks, and what ships.
- **AI helps write**: adapting patches, docs and tests.
- **I review everything**: every change is read, built and tested on the
  platforms before it reaches `aurore`.

The original NanoVG code is the work of its authors; nothing here calls an AI service.

## License and credits

**zlib**, unchanged from NanoVG: see [`LICENSE.txt`](LICENSE.txt). NanoVG is the work of Mikko Mononen and its contributors; this fork keeps their copyright and credits.

This fork is not affiliated with or endorsed by the NanoVG project.
