World and streaming
===================

The Wii runs the shared ``World`` with the bounded-world profile enabled
(``PLATFORM_BOUNDED_WORLD``) but, unlike PS2, keeps ``PLATFORM_CONSOLE_LOW``
off: vanilla world generation, real lighting, ``options.txt`` and a
user-selectable render distance all stay. The numbers live in
``src/wii/tuning``: ``WiiWorldTuning.h`` (memory and renderer budget),
``WiiStreamingTuning.h`` (chunk streaming and async generation),
``WiiFrameTuning.h`` (frame pacing and mesh budget) and
``WiiGameplayTuning.h`` (gameplay/visual overrides).

Render distance and grid
------------------------

``PLATFORM_DEFAULT_RENDER_DISTANCE`` is 2 (Minecraft Beta scale: 0 Far,
1 Normal, 2 Short, 3 Tiny), i.e. the Wii starts at SHORT. The tuning header
documents the grid size for each setting:

- FAR - 26x8x26 = 5408 sections (676 chunk columns), about 54 MB of chunk
  columns before any triangle: never viable in this heap.
- NORMAL - 17x8x17 = 2312 sections.
- SHORT - 9x8x9 = 648 sections, roughly 35 MB at the measured ~54 KB per
  section.

SHORT was measured on hardware (2026-08-05) as the floor that boots reliably,
not a verdict on what the console can do. The vertical window is 5 sections
centered on the player (``PLATFORM_VERTICAL_CHUNK_COUNT 5``,
``PLATFORM_CENTER_VERTICAL_RENDERERS 1``), the PS2 5x3x5 idea at Wii
proportions.

Chunk streaming
---------------

- Resident chunk cache radius 5, unload radius 6 (one chunk of hysteresis).
- Preload radius stays 32 blocks (5x5 columns) even with SHORT: the
  preload loop steps 16 blocks at a time, and the memory it touched did not
  come back because ``unloadAllChunks()`` cannot release everything
  immediately.
- ``PLATFORM_PLAYER_UPDATE_CHUNK_RANGE_BLOCKS`` is 16: one chunk keeps a
  safety margin without requiring the vanilla 5x5 set.
- Chunk prefetch is enabled, one request every 2 frames, so generation is
  shifted away from the frame where the player crosses a chunk boundary.
- An LWP worker (priority 32, ``PLATFORM_WII_ASYNC_GENERATION_THREAD_PRIORITY``)
  performs region reads, zlib inflation and missing-chunk generation.
  Requests per tick 16, queue limit 16, publish per frame 1; the main thread
  only parses already-inflated NBT and publishes completed chunks.
- Renderer dependency requests: 3 per step, because a chunk mesh samples the
  one-block border of neighbouring columns.

Frame and mesh budget
---------------------

- ``PLATFORM_MESH_BUDGET`` is on: ``PLATFORM_MAX_RENDERER_UPDATES_PER_FRAME``
  is 8 and ``PLATFORM_CHUNK_BUILD_BUDGET_MS`` is 5 ms of a 33 ms frame at 30
  FPS. The budget and the retry loop are one knob; bounding one without the
  other changes nothing.
- Culling: at most 48 sections drawn per pass, distance cull radius 48 blocks
  (diagonal sections of the 90-degree frustum at 17x17 chunks are barely
  visible beyond that).

Lighting
--------

The bounded lighting engine runs with ``PLATFORM_LIGHTING_UPDATES_PER_FRAME``
256, an interactive queue threshold of 256 with a burst of 2048 when the
queue is short, a 3 ms wall-clock budget (``PLATFORM_LIGHTING_BUDGET_US``), a
merge scan of 96 and a hard queue cap of 8192. The rationale is the same as
PS2: a chunk arriving queues thousands of jobs, and draining vanilla's 500 in
one frame is a visible stall; a placed torch is interactive work and should
finish in the same frame.

Gameplay/visual overrides
-------------------------

``WiiGameplayTuning.h``:

- Legacy UI GUI scale 2 (``WII_LEGACY_GUI_SCALE``).
- Entity shadows skipped (``PLATFORM_SKIP_ENTITY_SHADOWS 1``): GX has real
  alpha so the shadow would render correctly, but with ~260 entities in a
  loaded world the per-entity block scan is no longer a small luxury. It does
  not disable the entities or their simulation.
- Heightmap terrain (``WII_USE_HEIGHTMAP_TERRAIN`` default 1): reuses the PS2
  all-float 2D heightmap path to replace the 3D density noise - the largest
  remaining per-chunk generation cost - without opting into the rest of
  ``PLATFORM_CONSOLE_LOW``. Sea level stays 63, base height 64, same profile
  as PS2. Terrain has no overhangs, and chunks generated into a pre-existing
  world will not line up with noise terrain around them; set it to 0 for the
  vanilla shape.

Memory budget
-------------

These knobs are sized against the MEM1/MEM2 budget in ``02-MEMORY.rst``. The
chunk column and GX display-list sizes quoted there are the two consumers;
``WiiWorldTuning.h`` is where the render distance, cache radius and preload
radius are tied back to them.
