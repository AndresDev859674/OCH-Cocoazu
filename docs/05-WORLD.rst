World
=====

``World`` (``src/net/minecraft/src/world/World.h``, ``world/World.cpp``, 8729 lines) is
the block world: chunk storage, block and light access, entity and tile-entity
bookkeeping, ticking, scheduled updates and persistence. It derives from
``IBlockAccess`` (the read-only block interface used by rendering and
entities). ``WorldClient`` (``world/WorldClient.cpp``) is the multiplayer subclass
that receives chunks from the network; ``WorldServer``-style logic is not part
of this client, although the generation providers live in the same tree.

Construction
------------

The constructors (six overloads) take an ``ISaveHandler``, a world name,
optionally ``WorldSettings``/``WorldProvider`` and a seed. Construction:

- initializes the lighting queue, entity lists, scheduled-update sets, weather
  and bounding-box scratch;
- stores ``saveHandler``, creates ``WorldInfo``, the ``WorldProvider``, the
  ``MapStorage`` and the scoreboard, and the village collection/siege;
- lets the provider register itself (``WorldProvider::registerWorld``) and
  creates the chunk provider (``getChunkProvider()`` -> ``createChunkProvider``,
  overridden per provider and per client/server subclass);
- computes the initial skylight and weather strengths.

``World::~World`` calls ``releaseOwnedResources()`` (also used by a
constructor that throws): it releases chunks, accesses, tile entities and the
provider. Worlds are normally destroyed through ``Minecraft``'s deferred
``worldsToDelete`` queue, never from inside a tick.

Dimensions
----------

``WorldProviderSurface`` (overworld), ``WorldProviderHell`` (Nether) and
``WorldProviderEnd`` (End) define the per-dimension rules: height, skylight,
biome source, chunk generator and spawn logic. The player moves between them
through ``Minecraft::usePortal``/``World::getEntrancePortalLocation``.

Coordinates and height
----------------------

- Horizontal coordinates are limited to +/-30,000,000 blocks; writes outside
  that range fail.
- Chunks are 16x16 columns; ``x & 0xf``/``z & 0xf`` are the in-chunk
  coordinates. Vertical bounds are ``0 <= y < WorldHeight::HEIGHT``.
- Chunk coordinates are shifted with ``JavaArithmetic::intShr(x, 4)`` to keep
  Java's arithmetic-shift semantics for negatives.

Chunk access
------------

``Chunk *getChunkFromChunkCoords(cx, cz)`` first asks the population square
cache (``squareChunk``: the four chunks around a decoration write) and then
``chunkProvider->provideChunk(cx, cz)``. Other queries:

- ``chunkExists`` / ``getChunkIfExists`` - presence without triggering load.
- ``isChunkResident``, ``isChunkInLoadRadius``,
  ``isChunkRetainedByEntity``, ``isChunkRequiredByRetainedEntity`` - the
  streaming/window policy used by render and unload code.
- ``isChunkPopulationPendingForRendering`` - a chunk whose decoration pass
  has not finished must not be meshed.
- ``chunkTopologyChanged`` - called by the provider whenever a chunk is added
  or removed, so cached topology (skylight columns, population squares) is
  invalidated.

The provider owns the chunks; ``World`` only dereferences them.

Block reads
-----------

- ``getBlockId(x, y, z)`` / ``getBlockMetadata(x, y, z)`` / ``isAirBlock`` -
  standard accessors through the chunk provider.
- ``blockExists`` bounds-checks and asks the provider.
- ``getHeightValue(x, z)``, ``getPrecipitationHeight``,
  ``getTopSolidOrLiquidBlock`` - column queries backed by the chunk height map.
- Light reads: ``getSavedLightValue(EnumSkyBlock, ...)``,
  ``getBlockLightValue`` (block light clamped by skylight),
  ``getSkyBlockTypeBrightness``, ``getFullBlockLightValue``,
  ``getLightBrightnessForSkyBlocks`` (the packed value used by renderers),
  ``getBrightness``.

Block writes
------------

There are two levels.

Low-level:

- ``setBlockAndMetadata(x, y, z, id, meta)`` and ``setBlock(x, y, z, id)``
  bounds-check, then:
  1. if a chunk-local decoration target is active
     (``beginChunkLocalDecoration``), writes go to
     ``ChunkLocalDecorationTarget`` and out-of-chunk writes are recorded as
     spills (``applyChunkLocalDecorationSpills``);
  2. else, when ``PLATFORM_POPULATION_BLOCK_WRITER`` is enabled and the
     population fast path covers the position, the write goes straight to the
     cached chunk (``getPopulationFastChunk``);
  3. otherwise ``getChunkFromChunkCoords(...)->setBlockID[WithMetadata]``.

High-level (notification):

- ``setBlockNotify152(x, y, z, id, meta, flags)`` is the 1.5.2-style entry.
  ``flags & 1`` sends neighbor updates, ``flags & 2`` marks the block for
  render update (skipped on multiplayer unless ``flags & 4`` is clear),
  ``flags & 4`` suppresses local neighbor updates in multiplayer.
- ``setBlockMetadataWithNotify``, ``setBlockWithNotify``,
  ``setBlockAndMetadataWithNotify``, ``setBlockToAir152`` wrap it.
- ``markBlockForUpdate``/``markBlockNeedsUpdate`` notify world accesses
  (``IWorldAccess`` implementations: renderer, sound, particles),
  ``markBlocksDirtyVertical`` and ``markBlocksDirty`` update render regions,
  ``notifyBlocksOfNeighborChange`` informs adjacent blocks, and
  ``notifyChunkPublishedForRender`` tells the renderer a chunk is ready.

Population fast path
--------------------

Chunk decoration writes thousands of blocks into a small area. While the
provider is populating chunk ``(cx, cz)``, ``beginPopulationFastPath`` pins the
relevant chunks, ``endPopulationFastPath`` releases them, and
``batchPopulationLightingUpdate``/``flushPopulationLightingBatches`` coalesce
the light work instead of scheduling one job per block. Bulk world edits (for
example explosions or structure placement) use the same batching through
``recordBulkBlockBreak``/``flushBulkBlockBreakLighting``
(``BulkClearedBlock`` list) and ``notifyBulkBlockBreakNeighbors``.

Lighting engine
---------------

Light is propagated by queued flood-fill jobs. ``scheduleLightingUpdate``
appends boxes (``MetadataChunkBlock``) to ``lightingToUpdate``;
``LightingQueueCellSet`` deduplicates single-cell jobs so a cell is queued
once while it is pending.

``World::updatingLighting()`` drains the queue. It is called once per rendered
frame by ``Minecraft::run`` (not from ``World::tick``) with:

- a maximum of 50 nested invocations (``lightingUpdatesCounter >= 50`` bails);
- a job count per frame (``PLATFORM_LIGHTING_UPDATES_PER_FRAME``);
- an interactive burst: if the queue is short
  (``PLATFORM_LIGHTING_INTERACTIVE_QUEUE_MAX``), a larger count and budget
  (``PLATFORM_LIGHTING_INTERACTIVE_BURST``/``_BUDGET_US``) is allowed so a
  placed torch finishes in one frame;
- a wall-clock budget (``PLATFORM_LIGHTING_BUDGET_US``) clamped by the
  streaming frame budget, because one job can be an expensive open-sky
  column flood fill;
- a dirty-region batch (``LightingDirtyRegions``) that issues one render mark
  per touched section for the whole drain instead of one per job.

A job's cell is popped before it runs, so propagation may requeue it. Marking
during the drain sets ``markingFromLighting``, which the block-update code
checks to avoid redundant render marks.

Entities and tile entities
--------------------------

- ``loadedEntityList`` holds the entities in this world; ``unloadedEntityList``
  is the removal scratch; ``loadedTileEntityList`` the tile entities;
  ``playerEntities`` the players.
- ``entityJoinedWorld(Entity*)`` assigns the entity to the world, inserts it
  in the lists and the entity-id index, and calls ``addWorldAccess`` hooks.
- ``updateEntities()`` (called by ``Minecraft::runTick``, not by
  ``World::tick``) runs entity ticks, removes dead entities, flushes the
  unload list and updates tile entities. ``updateEntityWithOptionalForce``
  applies the distance/activation policy.
- ``setEntityDead``/``destroyEntity``/``queueEntityForDestruction`` mark and
  remove entities safely; ``detachEntityForWorldChange`` transfers them
  between worlds; ``suspendModEntities``/``reviveModEntities`` handle mods that
  disable their entities; ``forgetEntityPointer`` clears stale pointers.
- ``rebuildLoadedEntityIdIndex`` and the pointer-set helpers keep identity
  lookups valid after list edits.

Tick
----

``World::tick()`` runs for the client world each game tick (unless paused)
from ``Minecraft::runTick``. It:

1. Forces hardcore difficulty.
2. Cleans the biome cache.
3. Updates weather (``updateWeather``).
4. Handles sleeping players (advances the day when all sleep, respecting
   ``doDaylightCycle``).
5. Performs mob spawning (``SpawnerAnimals``; hostile every tick, passive every
   400 ticks, respecting ``doMobSpawning``).
6. Unloads the oldest chunks via ``chunkProvider->unload100OldestChunks()``.
7. Recomputes ``skylightSubtracted`` and updates renderers when it changes.
8. Autosaves every ``PLATFORM_AUTOSAVE_PERIOD_TICKS``: ``saveLevel()`` plus
   dirty chunk saves (incrementally on the Xbox experimental async build).
9. Advances total/world time and inhabited time.
10. Runs scheduled block ticks and random ticks (``tickBlocksAndAmbiance``).

Entity updates are deliberately outside this function so the client can
control the order (entity renderer, entities, world tick) and pause policy.

Persistence
-----------

``World`` writes through ``ISaveHandler`` and the region storage:

- ``saveLevel()`` - level data, player data, map storage.
- ``saveWorld(bool, IProgressUpdate*)`` - level plus all chunks, with progress.
- ``saveAllChunks(progressStage)`` and ``quickSaveWorld(progressStage)`` -
  partial saves used by the pause menu and autosave.
- ``saveWorldIndirectly`` - the queued variant used when leaving a world.

Chunks are stored by ``SaveHandler`` in region files (``RegionFile`` /
``RegionFileCache``, McRegion format), which the console storage backends map
onto Memory Card/USB (PS2), SD/NAND (Wii) and ``T:/U:`` (Xbox).

WorldClient
-----------

``WorldClient`` is the multiplayer world. It owns ``ChunkProviderClient``,
which stores chunks received as ``Packet51MapChunk`` payloads instead of
generating them, and it applies time, weather, spawn and health updates from
``NetClientHandler``. It keeps a bounded deferred-chunk cache (chunks that
arrived before their neighbours could be lit/meshed); the F3 overlay reports
its counters (``getDeferredChunkCount/Bytes/Evictions/Promotions``,
``getPendingEntitySpawnCount``, ``getKnownEntityCount``) through
``Minecraft::getDebugLine4``.
