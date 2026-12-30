Renderer (GX path)
==================

The Wii renderer submits directly to libogc GX. ``src/wii/gx_wii`` owns only
VIDEO/GX startup, the external framebuffers and the EFB->XFB flip; state,
textures and geometry live in ``src/wii/render`` and the chunk builders in
``src/wii/minecraft``. ``RenderAPI_GX_WII.cpp``,
``RenderTerrainAPI_GX_WII.cpp`` and ``RenderLightingProfile_WII.cpp``
implement the platform facades.

Display and GX
--------------

``gx_wii`` (``gx_wii.h``/``.cpp``):

- ``wiigl_init(widescreen)`` - VIDEO/GX initialization, framebuffers, initial
  VI mode.
- ``wiigl_width()``/``wiigl_height()`` - live ``GXRModeObj`` values
  (inline in the header so no translation unit depends on an external
  symbol).
- ``wiigl_begin_frame()`` - start of the frame.
- ``wiigl_set_legacy_gamma_enabled(bool)`` - whether the native GX
  display-copy gamma approximation is used.
- ``wiigl_set_deflicker_enabled(bool)`` / ``wiigl_deflicker_enabled()`` - the
  vertical deflicker filter applied on the EFB->XFB copy (``wii_deflicker``
  option; takes effect from the next copy).
- ``wiigl_set_widescreen(bool)`` / ``wiigl_is_widescreen()`` - runtime aspect
  ratio switch.
- ``wiigl_submit_frame()`` - queue the EFB->XFB copy and a draw-done token
  without waiting; idempotent within a frame.
- ``wiigl_discard_pending_frame()`` - retire a submitted but unpresented copy
  because a new frame started (otherwise the previous image would be shown
  one swap late).
- ``wiigl_end_frame()`` - wait for the submitted frame, hand the XFB to the
  video interface and block until the retrace (submits first if needed).
- ``wiigl_retraces_per_frame()`` - retraces waited per presented frame, from
  ``WII_TARGET_FPS``.
- ``wiigl_last_present_ns(gpWaitNs, vsyncNs)`` - split of the last wait
  between ``GX_WaitDrawDone`` (GP still drawing/copying) and
  ``VIDEO_WaitVSync`` (the cap doing its job).
- ``wiigl_shutdown()`` and the XFB readback used by screenshots.

Native draw
-----------

``WiiNativeDraw`` submits the fixed 32-byte Minecraft Tessellator layout to
GX directly (``wii_native_draw_mesh(WiiNativeMeshView)``), covering the common
unlit path plus standard directional entity/item lighting. There is no
compatibility fallback: a false return means the mesh or state is outside the
supported fixed-function contract and is invalid for the Wii build.

Static geometry can be recorded as real GX display lists
(``wii_native_create_static_list_handle``,
``wii_native_compile_static_list``, ``wii_native_call_static_list``,
``wii_native_destroy_static_list_handle``). Chunk lists additionally carry
terrain transforms; static lists are replayed against the live modelview and
projection.

``WiiNativeTexture`` manages GX texture names, binding, RGBA upload of levels
and sub-images, sampler parameters (linear, mipmaps, clamp), quality
(mipmap-linear, anisotropy) and ``GXTexObj`` access. ``WiiNativeState``/
``WiiNativeStateSnapshot.h`` track the GX state so redundant state changes are
avoided.

Mesh sorting
------------

``WiiMeshSort`` reorders opaque terrain quads by geometric face direction:
groups +X, -X, +Y, -Y, +Z, -Z, then everything not axis-aligned (stairs,
fences, crossed plants), which can never be culled. It also returns
``WiiFaceGroupRanges``: quads per group and the section-local plane extents of
each group, so the draw can reject a whole direction when every quad faces
away from the eye - before the vertices go through the write-gather pipe and
the transform unit, which GX would otherwise still pay for. Unlike the PS2
path, the Wii terrain atlas is bound once per pass, so there is no second sort
by atlas tile.

Chunk building
--------------

``WorldRendererWii.cpp`` and ``RenderGlobalWii.cpp`` build and draw chunk
sections. ``WorldRendererWiiStats.h`` exposes build counters: raw peak bytes,
pool bytes/hits/misses/overflows and pool trimming
(``wiiWorldRendererBuildStats``, ``wiiWorldRendererBuildPoolTrim``). GX
accepts quads natively, so quads are not expanded into triangles
(``PLATFORM_TESSELLATOR_CONVERT_QUADS = 0``, 256 KiB Tessellator buffer).
``WiiBlockRenderInfo``, ``WiiProjection`` and ``WiiMatrix`` provide the
per-block and matrix helpers.

Textures
--------

The GX texture path supports RGBA8 and 16-bit RGB5A3 uploads
(``wii_texture_rgb5a3`` option, default on), mipmaps and anisotropy. Texture
creation/upload goes through the ``TextureResidencyPolicy`` facade.

Lighting
--------

``RenderLightingProfile_WII`` implements the fixed-function lighting profile
for GX: per-vertex brightness, light factor caching and sky/block light folded
into vertex color, matching the shared renderer's expectations.

Frame pacing
------------

``WII_TARGET_FPS`` is 30 (``WiiFrameTuning.h``). ``wiigl_end_frame`` waits
``round(refresh / target)`` retraces between presents (2 on NTSC/PAL60, 2 on
PAL50 = 25 fps), counted from the previous present so a missed retrace
presents on the next one instead of being held for a third. The comment in
the tuning header documents why the cap helps: the main thread sleeps in
``VIDEO_WaitVSync`` for the second half of every frame, and that CPU is where
the async generation worker runs.
