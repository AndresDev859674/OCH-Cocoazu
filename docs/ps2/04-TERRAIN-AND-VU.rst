Terrain and vector units
========================

Terrain rendering is the dominant cost of the PS2 port, so it has its own
pipeline, its own mesh cache and two vector-unit programs.

Terrain pipeline
----------------

``src/ps2/render``:

- ``Ps2TerrainRenderer`` - top-level terrain pass, per section.
- ``Ps2TerrainRuntime`` - per-frame runtime state (passes, counters).
- ``Ps2TerrainCommands`` (``Ps2TerrainCommandBuild.cpp``,
  ``Ps2TerrainCommandSubmit.cpp``) - builds and submits the GS command
  stream for a section.
- ``Ps2TerrainCulling`` - frustum/visibility culling of sections and face
  buckets.
- ``Ps2TerrainEligibility`` - decides whether a section can take an
  accelerated path this pass.
- ``Ps2TerrainMesh``/``Ps2TerrainMeshView`` - mesh storage and a view over it.
- ``Ps2TerrainSectionDraw`` - per-section draw entry.
- ``Ps2SectionVisibility``/``Ps2SectionOcclusion`` - section visibility and
  occlusion.

The game-side builders are ``src/ps2/minecraft/WorldRendererPs2.cpp`` and
``RenderGlobalPs2.cpp``, which produce opaque and translucent passes per
section (the renderer alternates pass 0/1; ``Display_ps2.cpp`` accounts for
``kMeshPassCount = 2``).

Mesh cache and sorting
----------------------

- ``Ps2GreedyMesh`` merges adjacent coplanar faces before packing. It is the
  single largest vertex-count lever, and it is why linear depth is disabled
  (see ``03-RENDERER.rst``).
- ``Ps2MeshSort`` reorders a finished opaque section mesh once at build time
  by (atlas tile, face bucket, spatial cluster). It moves whole quads, so
  geometry is unchanged. ``PS2_MESH_FACE_SORT`` toggles it; the face-group
  metadata retains the face bucket and exact cluster AABB so
  ``PS2_FACE_BUCKET_CULL`` can reject groups at draw time.
- ``Ps2PersistentMesh`` keeps compiled section meshes alive;
  ``Ps2MeshStagingPool`` shares the staging buffers of in-progress builds
  instead of one pair per renderer (the grid used to hold 75 pairs; mesh work
  was 82-94% of the frame in the measured profile).
- ``Ps2BlockRenderInfo``, ``Ps2GeometryCache.h``, ``Ps2CubeFaceMask.h``,
  ``Ps2CaptureLayout.h``, ``Ps2LitCapture.h`` - per-block render info and
  capture helpers.

``Ps2MeshMemoryPolicy`` turns the mesh byte count and free heap into a
pressure level (``None``/``Soft``/``Hard``) from ``PS2_MESH_RAM_TARGET_BYTES``,
``PS2_MESH_RAM_HARD_BYTES`` and ``PS2_MESH_RAM_EMERGENCY_FREE_KB``, and
returns how many off-screen renderers may be evicted per frame and whether
offscreen rebuilds should be skipped. ``Ps2MeshTuning.h`` holds the numbers
(cluster count, face buckets, staging limits, sort limit, keep radius).

VU1 terrain
-----------

The direct path is VIF1 -> VU1 -> XGKICK:

- ``Ps2Vu1Path1`` - the Path1 contract (double-buffered packet pages).
- ``Ps2Vu1DmaQueue`` - DMA queue for VIF1 transfers.
- ``Ps2Vu1Terrain`` (``.h``/``.cpp``) - API: ``ps2_vu1_terrain_available``,
  ``begin_pass``, ``pass_ready``, ``draw_canary``, ``draw_slices``,
  ``clipped_probe_available``, statistics (pages, batches, vertices, qwords,
  xgkicks, buffer0/1 batches, clipped batches/vertices, probe retries, path
  transitions, waits, max page qwords, wait cycles, canary submitted/completed/
  failures).
- ``Ps2Vu1TerrainPackets``/``Ps2Vu1TerrainRuntime`` - packet construction and
  runtime state.
- Microcode: ``src/ps2/vu1/Ps2Vu1Terrain.vsm``, assembled by ``dvp-as`` at
  build time into ``Ps2Vu1Terrain.o`` and linked.

Status values: ``PS2_VU1_TERRAIN_RETRY_NATIVE`` (fall back to the EE path),
``PS2_VU1_TERRAIN_SUBMITTED``, ``PS2_VU1_TERRAIN_FATAL``. The option
``ps2_enable_vu1_terrain`` builds it; the VU1 program applies the GS XY clamp
itself before ``FTOI4``. A canary draw validates the microprogram before it is
trusted for a pass. Path1 is acquired only after the GS state for the pass has
been snapshotted (``Ps2TerrainGpuState``).

VU0 mesh finalize
-----------------

``Ps2Vu0MeshFinalize`` runs the numeric half of terrain-mesh packing in VU0
micro mode:

- ``ps2_vu0_mesh_finalize_begin(raw, vertexCount)`` launches a batch and
  returns while VU0 still runs; ``poll()`` returns
  ``Idle``/``Pending``/``Complete``/``Failed``, ``wait()``/``drain()`` block.
  Scalar EE work is allowed while pending; VU0 macro instructions are not.
- ``ps2_vu0_mesh_finalize_result()`` exposes the packed output,
  ``batch_capacity()`` its size.
- Microcode: ``src/ps2/vu0/Ps2Vu0MeshFinalize.vsm``. Option
  ``ps2_enable_vu0_mesh_finalize``.

VU0 also assists the 3D immediate path (``Ps2Vu0Draw3D``,
``Ps2Vu0DrawSupport``, ``Ps2Vu0Math``) with transform/projection and the
frustum classification of cluster AABBs against the frustum and guard band.
VU0 floats are single precision, while the EE expression they replace is
computed in double; the code documents the difference where it matters.

Tuning summary
--------------

``Ps2MeshTuning.h`` (613 lines) and ``Ps2PresentationTuning.h`` hold every
number cited above. They are deliberately explicit: each knob carries the
measurement or the arithmetic that chose it, and the "why" comments are the
design log of the renderer. ``Ps2MeshTuning copy.h`` is an older copy of the
tuning header (it still carries different values, e.g. ``PS2_VU1_TERRAIN_CANARY
1`` and a 6 ms chunk-build budget) and is not referenced by the build.
