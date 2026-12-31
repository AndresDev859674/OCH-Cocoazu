Memory and tuning
=================

The Xbox has 64 MB of unified RAM (CPU and GPU share it) and the title is held
to the retail figure even on 128 MB dev kits or xemu
(``xbox_limit_memory``). ``src/xbox/XboxTuning.h`` is the central override
file: it starts from the desktop defaults and changes only what the budget
requires. It deliberately does not copy the Wii/PS2 native-terrain knobs -
those belong to their own terrain pipelines and broke the desktop renderer
here.

World and streaming
-------------------

- ``PLATFORM_BOUNDED_WORLD`` (1).
- Render distance Short (2), mipmaps off, preload radius 32 blocks (5x5).
- Resident chunk cache radius 5, unload radius 6, player update chunk range
  16 blocks, 2 chunk unloads per tick, 20 unused ticks before unload.
- End: the central island and the dragon's patrol arena stay resident
  (``PLATFORM_END_RESIDENT_CHUNK_RADIUS`` 6), otherwise the dragon's
  retention square caused 100+ ms tick spikes from repeated save/unload/load.
- Only the 3x3 columns around the player generate on demand
  (``PLATFORM_GENERATE_SYNC_RADIUS`` 1, one chunk per tick). The rest go
  through the incremental generator: 16 steps per tick / 4 ms, 8 steps per
  frame / 3 ms, 16 source columns per step, 289 structure columns per step.
- Autosave every 1200 ticks.
- Experimental async chunk I/O (``xbox_async_chunk_io``) moves generation and
  loading to a background thread (priority 1) and serializes chunk NBT on the
  I/O thread.

Meshing
-------

- Incremental terrain builder shared with low-end PC
  (``PLATFORM_MESH_BUDGET``): slices of the section build, capped per frame.
- Urgent lane: a section changed within 16 blocks gets meshed first, up to
  6 ms per frame, so redstone/piston edits do not wait behind streaming.
- Coalesced rebuilds and the PC-legacy chunk build budgets
  (``PLATFORM_CHUNK_BUILD_BLOCKS_PER_STEP``, ``..._BUDGET_MS``,
  ``..._STEP_US``).
- ``XboxMeshMemoryPolicy``: under Soft/Hard pressure it trims the farthest
  published sections (off-frustum first), gates the scheduler from rebuilding
  evicted distant sections and evacuates sparse vertex pools so D3D8 buffers
  return RAM. It restores full distance once free RAM is above 8 MB and mesh
  bytes below 6 MB (hysteresis), without changing the player's render
  distance setting.

Simulation shortcuts
--------------------

These are behaviour-exact CPU shortcuts shared with PS2 and low-end PC, not
gameplay cuts: fast block collisions, early unit-cube collision test, early
collision exit, cached entity queries and chunk-existence lookups, cached
random-tick/spawn/random-display chunk sets, and direct section block reads.

Mob cap: 40 live mobs (80 in the End, Java's own limit; an idle enderman is
cheap and 40 kept 60 FPS on hardware).

Tessellator
-----------

Quads go straight to the NV2A (no triangle expansion, a third fewer vertices)
with the console-sized staging buffer; the desktop 8 MB buffer is never
needed.

Measured profile
----------------

The port runs around 60 FPS on the console at a two-chunk render distance with
28-33 MB of RAM free, as reported by the hardware runs the tuning numbers were
measured on. Use the in-memory log ring or the UDP log to read the live
counters when changing a knob.
