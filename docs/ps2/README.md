# PlayStation 2 port

This directory documents the PS2 implementation in `src/ps2` (212 files) and
the platform services it uses from `src/platform` and `src/net/minecraft/src`.

Target: PlayStation 2 with PS2SDK, the Emotion Engine (R5900), the Vector
Units VU0/VU1, the Graphics Synthesizer (GS) and the IOP, 32 MB of main
memory, Memory Card and USB mass storage, DualShock/USB input, audsrv audio
and ps2ip/SMAP networking.

## Documents

| Document | Subject |
| --- | --- |
| `01-BOOT-AND-MAIN.rst` | `main_ps2.cpp`, `Ps2Bootstrap`, boot screen, early crash, IOP, USB, assets |
| `02-SYSTEM-AND-MEMORY.rst` | Heap, thread priorities, libc locks, shims, IOP modules, remote debug, clock |
| `03-RENDERER.rst` | GS path: `Ps2Graphics`, draw backend, state, lighting, textures, GS queue |
| `04-TERRAIN-AND-VU.rst` | Terrain meshes, face sorting, clusters, VU1 terrain, VU0 mesh finalize, tuning |
| `05-WORLD-AND-STREAMING.rst` | Chunk window, view-distance ladder, simulation radii, entity index |
| `06-STORAGE.rst` | Asset locator, `assets.pak`, Memory Card/USB saves, file-system shims |
| `07-INPUT.rst` | Pad runtime, mapper, analog filter, pointer, USB input, key codes |
| `08-AUDIO.rst` | audsrv ADPCM, voices, music streaming, asset formats |
| `09-NETWORK.rst` | ps2ip/SMAP, Java network shim, TLS entropy, remote debug |
| `10-BUILD.rst` | Meson branch, cross file, VU microcode, options, staging and post-link |

## Conventions

English, technical, no simplification. Anything platform-specific is guarded
by `PS2_PLATFORM`/`PLATFORM_PS2`; profiles such as `PLATFORM_CONSOLE_LOW` and
`PLATFORM_BOUNDED_WORLD` are described where they are used, not assumed.
