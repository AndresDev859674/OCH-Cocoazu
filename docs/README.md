# OptiCraft Heritage documentation

This directory documents the OptiCraft Heritage C++ codebase as it exists in
this tree: the client runtime, the world implementation, the platform
abstraction layer, the renderer front-ends, networking, the mod system, the
legacy console UI and the Meson build.

The documentation is written for people who have to change the code, not for
players. It assumes working knowledge of C++17, voxel engines and console
SDKs. It documents mechanisms and data flow; it does not try to motivate them
or to simplify them.

## Conventions

- English only.
- Objective: describe what the code does and where, without editorializing.
- Technical: name the classes, files and functions involved, and state the
  invariants and the platform guards that apply.
- No simplification: when a subsystem is split across backends, profiles or
  deferred queues, the split is described.

The numbered documents are reStructuredText. This file is Markdown because it
is the entry point.

## Contents

| Document | Subject |
| --- | --- |
| `01-GETTING-STARTED.rst` | Toolchains, configuring, building and running on each target |
| `02-BUILD-SYSTEM.rst` | Meson layout, source selection, cross files, post-link steps |
| `03-ARCHITECTURE.rst` | Runtime architecture, platform abstraction, backend matrix |
| `04-MINECRAFT.rst` | `Minecraft`: lifecycle, frame loop, tick, worlds, screens |
| `05-WORLD.rst` | `World`: chunks, block access and mutation, lighting, entities, save |
| `06-WORLD-GENERATION.rst` | Chunk providers, terrain generation, population, streaming |
| `07-RENDERING.rst` | `RenderAPI`/`RenderTerrainAPI`, backends, `RenderGlobal`, textures |
| `08-NETWORKING.rst` | Protocol adapters, `NetClientHandler`, native 1.7.10, consoles |
| `09-MODS.rst` | `IMod`/`ModManager`, catalog, compiled registry, `.ochpack` |
| `10-LEGACY-UI.rst` | Legacy console UI, Java UI, control prompts, input routing |
| `11-PLATFORM-LAYER.rst` | Per-platform policies: storage, input, audio, memory |
| `12-GAME_DATA.rst` | Runtime data layout, `assets.pak`, data generation and formats |
| `ps2/` | PlayStation 2 port (see `ps2/README.md`) |
| `wii/` | Nintendo Wii port (see `wii/README.md`) |
| `xbox/` | Original Xbox port (see `xbox/README.md`) |

## Scope and accuracy

Everything here describes the current source tree. Platform-specific behavior
is described per platform, guarded with the macro that selects it
(`PLATFORM_PC`, `PLATFORM_PS2`, `PLATFORM_WII`, `PLATFORM_XBOX`, plus the
profile macros `PLATFORM_BOUNDED_WORLD`, `PLATFORM_CONSOLE_LOW`,
`PLATFORM_PC_LEGACY`). When a document says "on PS2", the code path is really
guarded by `PLATFORM_PS2`; when it says "bounded-world profile", it is guarded
by `PLATFORM_BOUNDED_WORLD` and also applies to other targets that opt into
it.

The engine evolves; if a document and the code disagree, the code wins and the
document should be fixed.
