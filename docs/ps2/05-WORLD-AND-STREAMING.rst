World and streaming
===================

The PS2 runs the shared ``World`` with a tightly bounded chunk window. The
numbers live in ``src/ps2/tuning/Ps2CoreTuning.h`` (streaming and memory),
``Ps2WorldTuning.h`` (simulation) and ``src/platform/world/ViewDistancePolicy``
(runtime view distance).

Chunk window
------------

- Visible radius 2 chunks (5x5 horizontal grid), 3 vertical sections centered
  on the player (5x3x5 = 75 renderer slots). The world is 128 blocks tall;
  three sections is the same fixed cost as the old 3x8x3 grid while widening
  the horizontal window from 16 to 32 blocks.
- Streaming cache radius 2 with unload radius 3 (hysteresis). The comments
  record the trade-off: at radius 2 the cache equals the visible window, so
  chunks enter generation exactly when they become visible; radius 3 buys a
  lead ring for ~2 MB. The current value is back at 2 to save memory, with
  "3 / 4" documented as the rollback.
- Chunk map reserve 240 entries (the 15x15 unload ring at the top rung
  without rehashing).
- Eviction: at most one chunk unload per tick (two in an emergency), and only
  after ``PS2_MIN_UNUSED_TICKS_BEFORE_UNLOAD`` (60) world ticks outside the
  unload radius. Read-only worlds (already fully generated) use radius 2/3
  with 4 unloads per tick and 10 unused ticks.
- Multiplayer: the deferred-chunk cache is limited to 1 chunk, 6 MB of
  compressed cache, 2 promotions per tick, 512 deferred chunks, 128 changes
  per chunk and 4096 deferred changes. Queued ``Packet51`` objects count
  against ``NetworkManager`` accounting; the byte/entry limits are hard
  ceilings.
- Preload radius 32 blocks for new worlds.
- ``PS2_PLAYER_UPDATE_CHUNK_RANGE_BLOCKS`` is 0: vanilla refuses to tick an
  entity unless 32 blocks around it are loaded, which the 5x5 window cannot
  guarantee; the player only needs its own chunk.

Runtime view distance
---------------------

``ViewDistancePolicy`` exposes a ladder of 16-block rungs: minimum 1 chunk,
maximum 6 in single player, capped at 3 in multiplayer, default 2. The
Performance Mode toggle uses a fixed rung 2. The video settings slider snaps
the fine distance to the ladder, and ``platformViewDistanceApplyToWorld``
pushes the selected rung into the live world's chunk provider. On PS2 this is
a real runtime change; on other platforms the same functions return
compile-time constants.

Simulation radii
----------------

``Ps2WorldTuning.h`` deliberately ties simulation radii to the *render*
window, not the streaming cache, so raising the cache radius does not raise
per-tick cost. Notable policies:

- Random block ticks and mob spawn radii follow the visible radius.
- ``updateBlocksAndPlayCaveSounds`` is the worst per-tick spike (4-10 ms
  average measured). The port visits a fixed number of resident chunks per
  tick round-robin (cursor carried across ticks) and scales
  ``PS2_RANDOM_BLOCK_TICKS_PER_CHUNK`` by the same factor, so world speed is
  preserved rather than cut.
- Mob CPU budget: a live-mob cap and a vertical spawn band around players
  companion the cap; spawn validity tests are untouched.
- Entity simulation profile: physics/timers always tick; AI is throttled by
  distance bands, remote living entities periodically refresh the expensive
  local physics path, entity push resolution is skipped outside the visible
  radius, sheep wool is skipped beyond a squared distance.
- Float/local math: entity positions and AABBs stay double for Java/world
  fidelity, while local AI deltas, block ray costs, explosion rays, fluid
  search and AABB sweeps run in float or narrowed precision. Each switch has
  its accuracy argument in the header; setting a knob to 0 restores the exact
  double path.
- Spawner pass runs every N world ticks; the End uses its own reduced profile
  (endermen only, dragon AABB scans simplified, particles not built).
- World particles are skipped by default (``PS2_SKIP_WORLD_PARTICLES``).

Entity bookkeeping
------------------

``World`` uses ``Ps2EntityPointerIndex`` (``src/ps2/world``) on PS2 to keep
loaded-entity pointer lookups fast without the desktop hash sets, matching the
``PLATFORM_PS2`` guards in ``World``'s entity list code.

Saving
------

Runtime autosave is disabled on PS2 (``PS2_DISABLE_RUNTIME_AUTOSAVE``): the
Memory Card is extremely slow, so the port saves at explicit points (menus,
world exit, shutdown). A new world also skips the initial full save
(``PS2_SKIP_NEW_WORLD_FULL_SAVE``). Save targets are described in
``06-STORAGE.rst``.

Memory budget
-------------

Measured heap use at the default window was about 8 MB of the 32 MB budget,
plus the mesh cache (see ``04-TERRAIN-AND-VU.rst`` for the pressure policy).
The ``[PS2][FRAME]`` log line reports ``mallocUsed`` and the mesh/RAM counters;
``Ps2CoreTuning.h`` uses it as the rollback signal for the chunk radius.
