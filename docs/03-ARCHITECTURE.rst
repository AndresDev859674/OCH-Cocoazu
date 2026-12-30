Architecture
============

OptiCraft Heritage is a clean-room C++17 voxel game engine and client. The
codebase targets four families at once - desktop PC, PlayStation 2, Nintendo
Wii and original Xbox - and keeps them apart with a platform abstraction layer
plus compile-time capability profiles. This document describes the layers, the
backend matrix, the two UI generations and the runtime policies (threading,
deferred deletion, memory) that the rest of the documentation assumes.

Layers
------

::

    src/client/          Minecraft application object (game loop, screens, worlds)
    src/net/minecraft/src/  Game implementation: world, entities, rendering front-ends,
                            GUI, networking handlers, data structures
    src/java/            Java runtime compatibility (File, String, Random, System,
                            Runtime, Math, JavaNetwork, fdlibm)
    src/lwjgl/           Declarations of the LWJGL subset the game uses
    src/platform/        Facade headers plus one implementation per platform, and the
                            shared platform services (storage, chunks, world policies)
    src/pc|ps2|wii|xbox/   Per-console implementations (render, input, audio, storage,
                            network, system, tuning, main entry)
    src/mods/            Built-in mods (IMod implementations) and the mod GUI
    external/            Vendored C/C++ dependencies

The game code is written against the Java-era class structure (``World``,
``Chunk``, ``Entity``, ``GuiScreen``...) but is plain C++, with ``jstring`` and
friends defined in ``src/java``. There is no JVM or garbage collector: ownership
is explicit (``std::unique_ptr``, raw pointers with documented lifetimes), and
screens, players and worlds are freed through deferred queues.

Game source layout
------------------

``src/net/minecraft/src`` is organized by domain. Each subdirectory holds both
the ``.h`` and ``.cpp`` of its classes; includes use paths relative to
``src/net/minecraft/src`` (for example ``#include "blocks/Block.h"``):

- ``blocks/`` (276 files) - ``Block`` and every block class, ``Material``,
  ``MapColor``, ``IBlockAccess``, block-related helpers.
- ``items/`` (196) - ``Item`` and item classes, creative tabs, recipes and
  crafting.
- ``entities/`` (376) - ``Entity`` and every entity, mob, projectile, AI helper,
  damage/combat classes.
- ``models/`` (94) - entity and block models.
- ``render/`` (212) - ``RenderGlobal``, ``EntityRenderer``, world renderer,
  ``Tessellator``, ``FontRenderer``, textures, particles, colorizers.
- ``gui/`` (214) - ``GuiScreen`` and every screen, widgets, chat, HUD strings.
- ``world/`` (198) - ``World``, ``WorldClient``, chunks, biomes, providers,
  save handlers, region files, village and map data.
- ``worldgen/`` (129) - terrain generators (``Terrain1710``, ``GenLayer``,
  ``Decorate``), structures' generators, Nether 1.16.5 generator.
- ``structures/`` (149) - ``Structure*`` and ``Component*`` pieces.
- ``network/`` (221) - packets, ``NetworkManager``, ``NetClientHandler``,
  protocol translators, auth/session.
- ``inventory/`` (79) - containers, slots, inventories, trading.
- ``tileentities/`` (62) - ``TileEntity`` classes and spawner logic.
- ``enchantments/`` (55) - enchantments and potions.
- ``features/`` (39) - the ``NewFeature*`` content added on top of the base.
- ``stats/`` (36) - statistics and achievements.
- ``core/`` (32) - ``Minecraft`` forwarder, ``GameSettings``, ``GameRules``,
  ``Timer``, profiler glue.
- ``nbt/`` (30), ``json/`` (80) - NBT and the JSON DOM/parser.
- ``threading/`` (28), ``enums/`` (27), ``optifine/`` (26),
  ``player/`` (18), ``attributes/`` (16), ``sound/`` (12),
  ``pathfinding/`` (9), ``util/`` (39).

Pre-existing subdirectories: ``commands/``, ``legacy/`` (the Legacy UI),
``protocol/`` (multi-version networking), ``scoreboard/``, ``skin/`` and
``texdl/``.

Platform abstraction
--------------------

``src/platform/PlatformConfig.h`` is the contract. It defines the hardware
macros (``PLATFORM_PC``, ``PLATFORM_PS2``, ``PLATFORM_WII``, ``PLATFORM_XBOX``)
from the compiler defines (``PS2_PLATFORM``, ``WII_PLATFORM``,
``XBOX_PLATFORM``) and then a set of capability/profile macros that describe
*why* a code path exists, not which console first needed it:

- ``PLATFORM_BOUNDED_WORLD`` - the resident world must fit a fixed memory
  budget: chunk cache radius, unload policy, preload radius and generation
  throttles.
- ``PLATFORM_CONSOLE_LOW`` - weak CPU profile: arithmetic shortcuts, reduced
  lighting/entity/random-tick work, fixed renderer grids, backend workarounds.

Hardware checks stay narrow (``PLATFORM_PS2`` for the pad, Memory Card and
gsKit; ``PLATFORM_WII`` for WPAD, libfat and GX; ``PLATFORM_XBOX`` for XAPI,
XInput, Direct3D 8 and ``T:/U:`` storage). Game-side compromises use the
profile macros, so a new port can opt into either profile without pretending
to be PS2. A separate ``PLATFORM_PC_LEGACY`` profile selects the 32-bit
low-end desktop renderer.

Backend matrix
--------------

One implementation of each facade is linked per target. The selection is done
by ``scripts/meson/select_sources.py`` (see ``02-BUILD-SYSTEM.rst``); the
facades live in ``src/platform`` and their implementations in
``src/platform`` or ``src/<platform>``:

============================ ===== ========= ======== =========
Facade                       PC    PS2       Wii      Xbox
============================ ===== ========= ======== =========
RenderAPI                    GL    GS        GX       D3D8
RenderTerrainAPI             GL    GS        GX       D3D8
SoundManager                 PC    PS2       Wii      Xbox
StorageBackend               PC    PS2       Wii      Xbox
InputBackend                 PC    PS2       Wii      Xbox
LegacyControlPromptBackend   PC    PS2       Wii      Xbox
Resources                    PC    PS2       Wii      Xbox
Diagnostics                  PC    PS2       Wii      Xbox
GameSettingsBackend          PC    PS2       Wii      Xbox
PlatformUserSettings         PC    PS2       Wii      Xbox
Profiler                     PC    PS2       Wii      Xbox
ClientProfilerBackend        PC    PS2       Wii      Xbox
ClientPlatformPolicy         PC    PS2       Wii      Xbox
ScreenshotBackend            PC    PS2       Wii      Xbox
RenderLightingProfile        PC    PS2       Wii      Xbox
TextureResidencyPolicy       PC    PS2       Wii      Xbox
============================ ===== ========= ======== =========

``RenderAPI.h`` is a fixed-function-style immediate API (capabilities,
matrices, lighting, fog, primitives, textures). ``RenderTerrainAPI`` is the
vertex-buffer side used by chunk meshes, so terrain can go through a different
path (for example PS2 VU1/VIF1 or GX display lists) than GUI and entities.
``RenderAPI_PC.cpp`` sits above the desktop render backend
(``src/pc/render/PcRenderBackend``), which selects the OpenGL backend (and the
legacy PC path when ``pc_legacy_build`` is on).

Two user interfaces
-------------------

The game ships two complete UI generations, switched by
``GameSettings::legacyUI`` (and ``newMainMenu`` for the main menu):

- The **Java UI**: ported screens under ``src/net/minecraft/src`` and
  ``src/mods``, mouse/keyboard driven, with optional controller navigation.
- The **Legacy UI**: the console-style menus under
  ``src/net/minecraft/src/legacy`` (116 files: panels, tabs, button prompts,
  crafting screen, options screens, panorama), driven by a menu pad with
  ``platformTextInputSnapshot`` and ``PLATFORM_TEXT_*`` actions.

Screens can opt into specialized navigation
(``GuiScreen::usesSpecializedMenuNavigation``) and into pointer input
(``allowsPlatformPointerInput``); the input router honors those flags.

Threading model
---------------

- Main/game thread: runs ``Minecraft::run()`` - timer, ticks
  (``runTick``), world tick, entity/render update, GUI, and the render
  submission.
- Chunk generation/load worker: ``ChunkGenerationScheduler``
  (``src/platform/chunks``) on targets where background chunk work is enabled
  (``PLATFORM_ASYNC_CHUNK_GENERATION``: Wii, legacy PC, and Xbox only in the
  experimental async build). Saved chunks can additionally be decoded on the
  worker (``PLATFORM_ASYNC_CHUNK_DECODE``) and chunk NBT serialized on the I/O
  thread.
- Platform I/O threads: storage backends and the experimental Xbox async level
  writes (``SaveHandler::asyncLevelWrites``).
- Networking: reader/writer threads belong to ``NetworkManager``; packet
  handlers run on the game thread through the read queue.

Because world/screen changes can happen from packet handling in the middle of
a tick, destruction is deferred: ``Minecraft`` keeps
``guiScreensToDelete``, ``playersToDelete``, ``retiredLocalPlayers`` and
``worldsToDelete`` and flushes them at the start of ``runTick``. Never delete a
world, player or screen from inside a handler that may still be on the stack.
``NetCodeSection`` tracks references held by the network section so shutdown
can wait for them.

Memory policies
---------------

- Fixed-memory consoles use the bounded-world profile. ``ChunkMemoryPolicy``
  (``src/platform/chunks``) and ``ViewDistancePolicy``
  (``src/platform/world``) decide the resident chunk window and view distance.
- PS2: 32 MB main memory, 4 MB VU1 micro memory; textures can be stored as
  PSMT8 + CLUT, meshes are built in VU1 micro memory.
- Wii: MEM1/MEM2 split (``WiiHeap``), textures optionally RGB5A3, bounded world
  on by default (``wii_bounded_world``).
- Xbox: the title is limited to the retail 64 MB (``xbox_limit_memory``) even
  on 128 MB dev kits; ``XboxFrameSlots`` and pool policies preallocate.
- PC: general heap; the legacy profile (``PLATFORM_PC_LEGACY``) reuses the
  incremental terrain builder shared with Xbox.

Java compatibility
------------------

``src/java`` provides the subset of the Java runtime the ported code expects:
``String`` (``jstring``), ``File``, ``System``, ``Runtime``, ``Random``
(java.util.Random with the 48-bit LCG; consoles use a split 32-bit multiply
that is bit-identical), ``Math`` and ``StrictMathCompat`` backed by fdlibm
(``src/java/fdlibm``), and ``JavaNetwork`` for socket streams. Arithmetic
helpers (``JavaArithmetic``) make Java overflow semantics explicit. The strict
math translation units are compiled with FMA contraction disabled because the
last bit of the result is observable in terrain generation and world seeds.

Assets
------

``GameResources`` (``src/net/minecraft/src/core/GameResources``) centralizes
lookups: ``assets/`` for textures, sounds and language files, ``resources/``
for audio and extra data. ``PlatformResources`` maps them per platform and can
mount a packed ``assets.pak`` (``AssetPak``) instead of loose files. See
``GAME_DATA.md`` for the asset inventory.

Codebase scale
--------------

``src/net/minecraft/src`` contains 2663 files. The largest units are the world
(``world/World.cpp``, 8729 lines), the application object
(``src/client/Minecraft.cpp``, 4688 lines), the chunk renderer
(``render/RenderGlobal.cpp``, 4399 lines) and the entity renderer
(``render/EntityRenderer.cpp``, 3770 lines).
