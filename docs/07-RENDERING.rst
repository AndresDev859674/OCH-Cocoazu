Rendering
=========

Rendering is split into an immediate-mode API for everything (GUI, entities,
sky, particles) and a terrain API for chunk meshes. Each has a facade in
``src/platform`` and one implementation per target, selected at build time.

Immediate API
-------------

``RenderAPI.h`` is a fixed-function-style interface:

- enums for primitives (``Points``..``Quads``), capabilities
  (``Texture2D``, ``Blend``, ``DepthTest``, ``Lighting``, ``Fog``, ...),
  compare functions, blend factors, faces and fog parameters;
- state calls (``renderEnable``/``renderDisable``), matrix stack
  (``renderPushMatrix``/``renderPopMatrix``/``renderTranslate``/...),
  color, texture binding, lighting, fog, and primitive submission.

The game code calls only this facade. Implementations:

- ``RenderAPI_GL.cpp`` (PC, OpenGL through the desktop backend),
- ``RenderAPI_GS_PS2.cpp`` (PS2 Graphics Synthesizer via gsKit-style paths),
- ``RenderAPI_GX_WII.cpp`` (Wii GX),
- ``RenderAPI_D3D8_XBOX.cpp`` (Xbox Direct3D 8 on the NV2A).

On PC, ``RenderAPI_PC.cpp`` is a dispatcher generated from the
``PC_RENDER_BACKEND_FUNCTIONS`` list: it forwards to the Direct3D 9 backend
(``src/pc/render/d3d9``, Windows only) or the OpenGL backend
(``PcOpenGlRenderBackend``). ``PcRenderBackend`` stores the requested/active
backend and whether a restart is required; the selection is read from the
render preference at startup (``src/pc/Main.cpp``).

Terrain API
-----------

``RenderTerrainAPI.h`` covers chunk section meshes:

- passes: ``Opaque``, ``Translucent``, ``TranslucentDepth``, ``TranslucentColor``;
- ``RenderTerrainBackendCache`` - backend-local mesh storage (PS2 keeps inline
  storage for 64 ``Ps2MeshCluster`` records);
- ``renderTerrainCacheInit/Destroy/Reset/Release`` and RAM accounting
  (``renderTerrainCacheRamBytes``, ``renderTerrainCacheRamBreakdown``,
  ``RenderTerrainMeshRam`` with live opaque/translucent, packed mesh, face
  groups and the staging pool);
- ``renderTerrainCacheSortFaces`` and the opaque build functions, including an
  asynchronous begin/status protocol
  (``renderTerrainCacheBeginOpaqueBuild`` returning ``Failed``/``Pending``/
  ``Complete``).

Implementations: ``RenderTerrainAPI_GL.cpp``, ``RenderTerrainAPI_GS_PS2.cpp``,
``RenderTerrainAPI_GX_WII.cpp``, ``RenderTerrainAPI_D3D8_XBOX.cpp``, with
shared helpers in ``RenderTerrainStaging.cpp`` and
``RenderTerrainChunkHandles.cpp``.

RenderGlobal
------------

``RenderGlobal`` (``src/net/minecraft/src/render/RenderGlobal.cpp``, 4399 lines)
owns the world renderers (``WorldRenderer`` per chunk section), the sky,
clouds, entities-adjacent effects and block breaking. Key entry points:

- ``loadRenderers()`` - (re)creates the renderer grid from the render
  distance; called when settings or resources change.
- ``markBlockRangeForRenderUpdate`` / dirty-region handling - fed by
  ``World``'s ``markBlocksDirty*`` and the lighting dirty-region batch.
- ``sortAndRender(...)`` - the per-frame world pass for a partial tick.
- ``renderSky(float)`` - sky dome, sun/moon, stars, clouds, fog color.
- ``renderEntities(...)`` - hands off to entity renderers.
- ``drawBlockBreaking(...)`` - the crack overlay on the targeted block.

The per-section mesh building is shared between Xbox and the low-end PC
profile: ``PcLegacySectionCache``, ``PcLegacyTerrainStaging``,
``PcLegacyMeshScheduler``, ``PcLegacySectionVisibility``,
``PcLegacyStaticTileEntityMesh`` (``src/pc/render``) and the incremental
``WorldRendererPcLegacy`` / ``RenderGlobalPcLegacyVisibility``. Console
backends can reorder faces per texture and spatial cluster (face groups) before
packing the mesh.

Entity rendering
----------------

``EntityRenderer`` (3770 lines) owns the camera, view bobbing, fog, hand
rendering, and the per-frame entity and tile-entity passes. It can run a
shader group (``isShaderActive``/``getShaderGroupName``) and the legacy
color-grade pass (``LegacyColorGradePass``/``Policy``). Xbox-specific
post-processing lives in ``src/platform/XboxPostFx*`` and the wave shader
include.

Tessellation
------------

``Tessellator`` collects vertices and submits through the immediate API.
Backends that can build display lists do so (``RenderList``,
``src/pc/minecraft/RenderList.cpp``, also compiled on Xbox), and text rendering
can batch through ``beginTextBatch``/``endTextBatch`` so a block of lines is one
submission on immediate-mode targets.

Textures
--------

``RenderEngine`` loads textures from the resource packs and uploads them
through the backend. Residency is platform-specific
(``TextureResidencyPolicy``): dynamic textures keep the CPU mirror needed for
sub-image animation; static ones may drop staging after upload. PS2 can store
textures as 8-bit palettized PSMT8 + CT16 CLUT, Wii can upload RGB5A3 instead
of RGBA8.

Screenshots
-----------

``ScreenshotBackend`` captures the framebuffer per platform (file on PC,
Memory Card/USB on PS2, SD on Wii, ``T:/U:`` on Xbox).

Profiling hooks
---------------

Render phases are instrumented through ``platform/Profiler.h`` and
``ClientProfiler`` (``PLATFORM_PROFILE_RENDER_PHASES``). On bounded targets the
frame budget ``PlatformStreamingFrameBudget`` also caps how much of a frame
lighting, mesh building and chunk work may consume.
