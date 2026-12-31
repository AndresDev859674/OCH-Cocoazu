# Original Xbox port

This directory documents the Xbox implementation in `src/xbox` (52 files) and
the platform services it uses from `src/platform` and `src/net/minecraft/src`.

Target: the original Xbox - 733 MHz Pentium III-class CPU (SSE, no SSE2),
64 MB unified memory, NV2A GPU (Direct3D 8), MCPX audio/network - built with
the Xbox Development Kit (XDK 5849) and a modern C++17 compiler.

## Documents

| Document | Subject |
| --- | --- |
| `01-TOOLCHAIN-AND-BUILD.rst` | Hybrid VS2022/XDK toolchain, MASM paths, Meson branch, post-link and ISO staging |
| `02-RUNTIME-AND-CRT.rst` | `XboxEntry`, CRT shim, Win32 imports over XAPI, Pentium III math, crash log, watchdog |
| `03-RENDERER.rst` | Direct3D 8 on NV2A, post-processing, 480p/720p video modes, mesh memory |
| `04-MEMORY-AND-TUNING.rst` | The 64 MB budget, `XboxTuning.h`, generation/mob/mesh limits |
| `05-STORAGE.rst` | `D:`/`T:`/`Z:`/`U:` drives, XAPI file system, data layout, saves |
| `06-INPUT.rst` | XInput pad, mapping to the LWJGL queues, menu cursor, combos |
| `07-SYSTEM-AND-NETWORK.rst` | Bootstrap, clock, XNet networking, TLS, net log, watchdog |
| `08-DEBUGGING-AND-TESTING.rst` | Log ring, crash screen, auto tests, bring-up build, launcher, xemu |

## Conventions

English, technical, no simplification. Platform-specific code is guarded by
`XBOX_PLATFORM`/`PLATFORM_XBOX`; the Xbox opts into `PLATFORM_BOUNDED_WORLD`
and reuses the low-end PC incremental terrain builder, but not the Wii/PS2
native terrain pipelines.
