# Vendor Collection

The `vendor:` prefix for Odin imports is a package collection that comes with this implementation of the Odin programming language.

Its use is similar to that of `core:` packages, which would be available in any Odin implementation.

These packages and their associated binary files are curated and maintained by the Odin team. Please don't open pull requests for `vendor:` without first consulting them, whether it be to propose a new package or update bindings to a newer version. In the best of cases this often results in a duplication of effort. Localized fixes where type or procedure definitions diverge between the Odin binding and upstream are welcome.

Presently, the `vendor:` collection comprises the following packages. Each name links to its documentation. The version is the upstream version that the bindings and the binaries we ship are for. Where a package has a `LICENSE` file in its directory, it applies in addition to what is listed here.

| Package | Description | Version | License[^licenses] | Upstream URL |
|---|---|---|---|---|
| [box2d](https://pkg.odin-lang.org/vendor/box2d/) | 2D physics engine | 3.2.0 | MIT | https://github.com/erincatto/box2d |
| [box3d](https://pkg.odin-lang.org/vendor/box3d/) | 3D physics engine | master snapshot | MIT | https://github.com/erincatto/box3d |
| [cgltf](https://pkg.odin-lang.org/vendor/cgltf/) | glTF 2.0 loader and writer | 1.15 | MIT | https://github.com/jkuhlmann/cgltf |
| [commonmark](https://pkg.odin-lang.org/vendor/commonmark/) | CommonMark (Markdown) parser and renderer | 0.31.2 | BSD-2-Clause | https://github.com/commonmark/cmark |
| [compress/lz4](https://pkg.odin-lang.org/vendor/compress/lz4/) | Fast lossless compression | 1.10.0 | BSD-2-Clause | https://github.com/lz4/lz4 |
| [curl](https://pkg.odin-lang.org/vendor/curl/) | URL transfers over HTTP(S) and more, with libcurl | 8.23.0 | curl | https://curl.se |
| [darwin](https://pkg.odin-lang.org/vendor/darwin/) | macOS frameworks, such as AppKit and Metal | macOS 26.2 SDK | [Odin's](../LICENSE), platform bindings only | https://developer.apple.com/documentation/ |
| [egl](https://pkg.odin-lang.org/vendor/egl/) | EGL, the Khronos platform graphics interface | EGL 1.5 | [Odin's](../LICENSE), platform bindings only | https://registry.khronos.org/EGL/ |
| [ENet](https://pkg.odin-lang.org/vendor/ENet/) | Reliable UDP networking | 1.3.18 | MIT | https://github.com/lsalzman/enet |
| [fontstash](https://pkg.odin-lang.org/vendor/fontstash/) | Font texture atlas builder | Port | zlib | https://github.com/memononen/fontstash |
| [glfw](https://pkg.odin-lang.org/vendor/glfw/) | Windows, input, and OpenGL and Vulkan contexts | 3.5.1 | zlib | https://github.com/glfw/glfw |
| [kb_text_shape](https://pkg.odin-lang.org/vendor/kb_text_shape/) | Unicode text segmentation and OpenType shaping | 2.31 | zlib | https://github.com/JimmyLefevre/kb |
| [lua/5.1](https://pkg.odin-lang.org/vendor/lua/5.1/) | Lua 5.1 scripting language | 5.1.5 | MIT | https://www.lua.org |
| [lua/5.2](https://pkg.odin-lang.org/vendor/lua/5.2/) | Lua 5.2 scripting language | 5.2.4 | MIT | https://www.lua.org |
| [lua/5.3](https://pkg.odin-lang.org/vendor/lua/5.3/) | Lua 5.3 scripting language | 5.3.6 | MIT | https://www.lua.org |
| [lua/5.4](https://pkg.odin-lang.org/vendor/lua/5.4/) | Lua 5.4 scripting language | 5.4.9 | MIT | https://www.lua.org |
| [lua/5.5](https://pkg.odin-lang.org/vendor/lua/5.5/) | Lua 5.5 scripting language | 5.5.1 | MIT | https://www.lua.org |
| [microui](https://pkg.odin-lang.org/vendor/microui/) | Tiny immediate-mode UI library | Port | MIT | https://github.com/rxi/microui |
| [miniaudio](https://pkg.odin-lang.org/vendor/miniaudio/) | Audio playback and capture | 0.11.26 | Public domain or MIT-0 | https://github.com/mackron/miniaudio |
| [nanovg](https://pkg.odin-lang.org/vendor/nanovg/) | Antialiased 2D vector graphics | Port | zlib | https://github.com/memononen/nanovg |
| [OpenEXRCore](https://pkg.odin-lang.org/vendor/OpenEXRCore/) | Reading and writing EXR images | 3.5.3 | BSD-3-Clause | https://github.com/AcademySoftwareFoundation/openexr |
| [OpenGL](https://pkg.odin-lang.org/vendor/OpenGL/) | OpenGL bindings with a loader and helpers | Generated with glad | MIT | https://github.com/Dav1dde/glad |
| [portmidi](https://pkg.odin-lang.org/vendor/portmidi/) | Real-time MIDI input and output | 2.0.8 | MIT | https://github.com/PortMidi/portmidi |
| [raylib](https://pkg.odin-lang.org/vendor/raylib/) (with raygui) | Simple library for making games, with raygui | 6.2 (raygui 5.0) | zlib | https://github.com/raysan5/raylib |
| [sdl2](https://pkg.odin-lang.org/vendor/sdl2/) | Windows, input, audio and graphics | 2.32.10 | zlib | https://github.com/libsdl-org/SDL |
| [sdl2/image](https://pkg.odin-lang.org/vendor/sdl2/image/) | SDL2 image loading | 2.8.12 | zlib | https://github.com/libsdl-org/SDL_image |
| [sdl2/mixer](https://pkg.odin-lang.org/vendor/sdl2/mixer/) | SDL2 audio mixing and music | 2.8.2 | zlib | https://github.com/libsdl-org/SDL_mixer |
| [sdl2/net](https://pkg.odin-lang.org/vendor/sdl2/net/) | SDL2 networking | 2.4.0 | zlib | https://github.com/libsdl-org/SDL_net |
| [sdl2/ttf](https://pkg.odin-lang.org/vendor/sdl2/ttf/) | SDL2 TrueType font rendering | 2.24.0 | zlib | https://github.com/libsdl-org/SDL_ttf |
| [sdl3](https://pkg.odin-lang.org/vendor/sdl3/) | Windows, input, audio and graphics | 3.4.18 | zlib | https://github.com/libsdl-org/SDL |
| [sdl3/image](https://pkg.odin-lang.org/vendor/sdl3/image/) | SDL3 image loading | 3.4.8 | zlib | https://github.com/libsdl-org/SDL_image |
| [sdl3/mixer](https://pkg.odin-lang.org/vendor/sdl3/mixer/) | SDL3 audio mixing and music | 3.2.4 | zlib | https://github.com/libsdl-org/SDL_mixer |
| [sdl3/net](https://pkg.odin-lang.org/vendor/sdl3/net/) | SDL3 networking | 3.2.0 | zlib | https://github.com/libsdl-org/SDL_net |
| [sdl3/ttf](https://pkg.odin-lang.org/vendor/sdl3/ttf/) | SDL3 TrueType font rendering | 3.2.2 | zlib | https://github.com/libsdl-org/SDL_ttf |
| [stb/easy_font](https://pkg.odin-lang.org/vendor/stb/easy_font/) | Quick bitmap font for debug text | Port | Public domain or MIT | https://github.com/nothings/stb |
| [stb/image](https://pkg.odin-lang.org/vendor/stb/image/) | Image loading, writing and resizing | stb_image 2.30, stb_image_write 1.16, stb_image_resize2 2.50 | Public domain or MIT | https://github.com/nothings/stb |
| [stb/rect_pack](https://pkg.odin-lang.org/vendor/stb/rect_pack/) | 2D rectangle packing | 1.01 | Public domain or MIT | https://github.com/nothings/stb |
| [stb/sprintf](https://pkg.odin-lang.org/vendor/stb/sprintf/) | Fast snprintf replacement | 1.10 | Public domain or MIT | https://github.com/nothings/stb |
| [stb/truetype](https://pkg.odin-lang.org/vendor/stb/truetype/) | TrueType font parsing and rasterizing | 1.26 | Public domain or MIT | https://github.com/nothings/stb |
| [stb/vorbis](https://pkg.odin-lang.org/vendor/stb/vorbis/) | Ogg Vorbis decoder | 1.22 | Public domain or MIT | https://github.com/nothings/stb |
| [vulkan](https://pkg.odin-lang.org/vendor/vulkan/) | Vulkan graphics and compute API | Headers 1.4.354 | Apache-2.0 | https://github.com/KhronosGroup/Vulkan-Headers |
| [wgpu](https://pkg.odin-lang.org/vendor/wgpu/) | WebGPU graphics API | 29.0.1.1 | Apache-2.0 or MIT | https://github.com/gfx-rs/wgpu-native |
| [x11/xlib](https://pkg.odin-lang.org/vendor/x11/xlib/) | X11 window system client library |  | [Odin's](../LICENSE), platform bindings only | https://www.x.org/releases/current/doc/ |
| [zlib](https://pkg.odin-lang.org/vendor/zlib/) | Deflate compression | 1.4 | zlib | https://github.com/madler/zlib |

[^licenses]: This column is indicative only. Always consult the license files present in the package, and at its upstream.
