World generation and chunk streaming
====================================

The chunk pipeline has two halves: the terrain generators (used for
single-player and any locally generated chunk) and the streaming layer that
decides which chunks are resident, loads saved ones, and schedules background
work.

Provider interface
-------------------

``IChunkProvider`` is the contract ``World`` uses:

- ``chunkExists`` / ``getChunkIfExists`` / ``provideChunk`` / ``prepareChunk``
- ``populate``
- ``saveChunks`` / ``canSave`` / ``unload100OldestChunks``
- ``makeString`` / ``getLoadedChunkCount`` / ``getChunkTopologyVersion``
  / ``getLoadedChunksSnapshot`` / ``removeEntityFromLoadedChunks``

``ChunkProvider`` is the common base for generating providers (it adds the
save/load pipeline, entity registration in chunks and the dirty-chunk save
list). Implementations:

- ``ChunkProviderLoadOrGenerate`` - the client-side window: loads a chunk from
  disk if present, otherwise asks the generator. It owns the chunk map, the
  load/unload radii (``setChunkLoadRadiusFromRenderDistance``), the last-queried
  chunk cache and the topology version counter that ``World`` watches.
- ``ChunkProviderClient`` - multiplayer: chunks arrive from the server as
  packet payloads and are stored, not generated.
- ``ChunkProviderGenerate`` - overworld terrain.
- ``ChunkProviderHell`` - Nether terrain (1.16.5-style generator port:
  ``Nether1165Generator``/``Nether1165Noise``/``Nether1165Features``).
- ``ChunkProviderEnd`` - End terrain.
- ``ChunkProviderFlat`` - superflat worlds.
- ``ChunkProviderGenerateLite``, ``ChunkProviderGenerateDecorateLocal``,
  ``ChunkProviderGeneratePopulateIncremental`` - generation variants for
  constrained profiles (reduced work, chunk-local decoration against the
  generation buffer, incremental population).

Overworld generation
--------------------

``ChunkProviderGenerate`` produces 1.7.10-shaped overworld terrain:

- Biomes come from ``WorldChunkManager``/``GenLayer``; ``GenLayer1710``
  (``GenLayer.cpp`` delegates to it) provides the 1.7.10 biome layers and
  ``Biome1710`` the 1.7.10 biome table and climate numbers.
- Terrain shape, surface, caves and ravines come from
  ``Terrain1710::Generator``, built from the world seed. It replaces the
  1.6.4 density/surface octaves and carvers entirely (those permutation tables
  and carvers were deleted).
- Structures: mineshafts, villages, strongholds, scattered features and
  ruined portals (``NewFeatures::enabledForWorld``), each with its own start
  cache trimmed around the generated chunk (``PLATFORM_STRUCTURE_START_RETENTION_BLOCKS``).
- Decoration: ``Decorate1710`` runs the 1.7.10 vegetation/ore population.
  ``PLATFORM_CHUNK_LOCAL_DECORATION`` runs it against the raw generation buffer
  before the ``Chunk`` object exists
  (``ChunkProviderGenerateDecorateLocal.cpp``), writing blocks and metadata
  into ``blocksScratch``/``metadataScratch``.
- Copper ore is added by ``generateCopperOre``.

The 1.7.10 terrain is only wired into the plain ``provideChunk``/async path
used by PC and Xbox (sliced). The heightmap and chunk-local-decoration
profiles (PS2, PC legacy) currently ``#error`` at compile time until ported.

Async generation
----------------

``ChunkGenerationScheduler`` (``src/platform/chunks``) runs generation/load
on a worker thread when ``PLATFORM_ASYNC_CHUNK_GENERATION`` is on (Wii, PC
legacy; Xbox only with ``xbox_async_chunk_io``). API:

- ``request(x, z, queueLimit)`` / ``requestDetailed`` - enqueue, with
  ``Accepted``/``AlreadyQueued``/``QueueFull``/``Inactive`` status.
- ``dispatch(budget, predicate, context)`` - generate up to ``budget`` results
  whose coordinates pass the predicate (the near-player filter).
- ``setFocus(cx, cz)`` - nearest-first ordering
  (``PLATFORM_ASYNC_NEAREST_FIRST``).
- ``popResult(Result&)`` - ``LoadedData``, ``LoadedChunk`` (decoded on the
  worker when ``PLATFORM_ASYNC_CHUNK_DECODE``), ``GeneratedData``,
  ``Generated`` or ``ReadError``. Saved chunks keep entity construction on the
  game thread.
- ``complete(x, z)``, ``isWorkingOn``, ``queueSizes``, ``getWorkerState``,
  ``getAndResetWorkerTimeNs`` - bookkeeping and the F3/profiler counters.

The scheduler is constructed with the owning generator, the
``McRegionChunkLoader`` and (for worker-side decode) the world.

Resident window
---------------

``ViewDistancePolicy`` (``src/platform/world``) converts the platform's view
distance into the visible radius, the resident chunk-cache radius and the
unload radius, plus the fine-distance bounds used by the video settings. PS2
walks a 16-block rung ladder (1..6 chunks, default 2, capped at 3 in
multiplayer for the 32 MB budget); other platforms return compile-time
constants. ``ChunkMemoryPolicy`` enforces the per-chunk memory budget on
bounded-world targets. ``ChunkProviderLoadOrGenerate::unload100OldestChunks``
drops chunks outside the unload radius once per world tick.

Multiplayer chunks
------------------

``ChunkProviderClient`` receives ``Packet51MapChunk`` data. Chunks that arrive
before their neighbours are ready are parked in the deferred-chunk cache of
``WorldClient`` (bounded by the platform memory policy) and promoted when
needed; the counters are exposed for the F3 overlay. Lighting is then queued
through the normal ``World`` lighting engine, which is why chunk streaming
shows up as a lighting burst rather than a per-block storm.
