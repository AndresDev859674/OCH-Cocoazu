# Nintendo Wii port

This directory documents the Wii implementation in `src/wii` (77 files) and
the platform services it uses from `src/platform` and `src/net/minecraft/src`.

Target: Nintendo Wii with devkitPPC/libogc, the Broadway CPU, the Hollywood
GPU through GX, MEM1/MEM2 memory, SD/USB storage through libfat, Wii Remote /
GameCube pad input, ASND audio and the libogc network stack.

## Documents

| Document | Subject |
| --- | --- |
| `01-BOOT-AND-MAIN.rst` | `main_wii.cpp`, `WiiBootstrap`, early init, video, storage, console, system events, crash handling |
| `02-MEMORY.rst` | MEM1/MEM2, `MALLOC_MEM2`, `WiiHeap` diagnostics, the bounded-world budget |
| `03-RENDERER.rst` | `gx_wii` (VIDEO/GX, framebuffers, EFB->XFB), native draw, textures, mesh sorting, `WorldRendererWii` |
| `04-WORLD-AND-STREAMING.rst` | `WiiWorldTuning`, `WiiStreamingTuning`, `WiiFrameTuning`, `WiiGameplayTuning` |
| `05-INPUT.rst` | `WiiInput`, Wii Remote, pointer, GameCube pad, bindings, cursor policy, LWJGL shims |
| `06-STORAGE.rst` | libfat devices, install layout, `assets.pak`, early storage, resource shims |
| `07-NETWORK-AND-AUDIO.rst` | libogc networking, `JavaNetwork_wii`, ASND audio |
| `08-BUILD.rst` | Meson branch, devkitPro layout, options, link libraries, staging and post-link |

## Conventions

English, technical, no simplification. Platform-specific code is guarded by
`WII_PLATFORM`/`PLATFORM_WII`; the Wii opts into `PLATFORM_BOUNDED_WORLD` but
deliberately not `PLATFORM_CONSOLE_LOW`, and the documents say so wherever it
matters.
