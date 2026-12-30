Renderer (GS path)
==================

The PS2 renderer targets the Graphics Synthesizer through gsKit, with the EE
building packets and the VU units accelerating geometry. ``src/ps2/render``
contains the whole path: the immediate API, the terrain API, the state
machine, textures, lighting and the VU programs.

Display and GS context
----------------------

``Ps2Graphics`` (``Ps2Graphics.h``/``.cpp``) owns the global ``GSGLOBAL*
gsGlobal``:

- ``initialize()`` - gsKit init, screen mode, framebuffer/depth setup, VU
  setup.
- ``context()`` - the GS context for code that needs it directly
  (bootstrap/renderer internals; platform code should use the accessors).
- ``width()``/``height()``/``isPal()`` - live mode values (448 NTSC
  interlace, 512 PAL, 480 in 480p).
- ``progressive()``, ``progressivePreference()``,
  ``setProgressivePreference()``, ``applyVideoPreference(installDir)`` - the
  480i/480p switch driven by ``video480p.txt``.

The framebuffer is CT16 with a 16-bit depth target; ``PS2_GS_Z_MAX`` is the
full 16-bit range because gsKit pairs CT16 with unsigned PSMZ_16.
``PS2_GS_XY_MAX`` (4095.9375) is the largest coordinate the GS 12.4 fixed-point
field can represent; gsKit clamps to it, VU1 applies the same bound itself
because ``FTOI4`` does not clamp.

Immediate API
-------------

``RenderAPI_GS_PS2.cpp`` implements the ``RenderAPI`` facade. Internally it is
split into:

- ``Ps2DrawBackend``/``Ps2DrawCommon`` - entry points and shared state.
- ``Ps2DrawImmediate`` - primitive submission for the standard path.
- ``Ps2Draw2D`` - 2D sprite/textured-rect batch (the GUI path).
- ``Ps2Draw3D`` - 3D path with VU0-assisted transform/projection; its GIF
  staging buffers live in the scratchpad.
- ``Ps2RenderContext``, ``Ps2RenderFrame``, ``Ps2RenderState``,
  ``Ps2RenderGsState``, ``Ps2RenderTransform``, ``Ps2RenderTextureState``,
  ``Ps2RenderLighting``, ``Ps2RenderPhase``, ``Ps2RenderStats`` - the state
  machine and instrumentation around them.
- ``Ps2MatrixStack``, ``Ps2ProjectionState``, ``Ps2Viewport``,
  ``Ps2ClipGuard``, ``Ps2CubeFaceMask`` - math and clipping helpers.

GS queue
--------

gsKit draws into a queue that is flushed to the GS. ``Ps2GsQueue`` wraps it:

- ``ps2_gs_queue_guard(vertexCount)`` / ``_guard_prim(mode, count)`` check
  the space a draw will need before writing; an overflow is counted
  (``ps2_gs_queue_note_overflow``) instead of silently corrupting the packet
  stream that follows.
- ``Ps2GsQueueRenderStats`` reports flushes, peak bytes, guard overruns and
  the EE cycles spent inside the guard's synchronous flush
  (``gsKit_queue_exec`` + ``dmaKit_wait_fast``), so the cost of waiting for the
  GS is measurable per frame.
- ``ps2_gs_queue_check_overflow`` is the documented check for the heap
  corruption case (see ``02-SYSTEM-AND-MEMORY.rst``).

Textures
--------

``Ps2Texture`` (facade, gsKit-free) and ``Ps2TextureGs`` (gsKit-typed half)
manage GS texture handles:

- ``ps2_texture_resolve(name)`` returns the ``GSTEXTURE`` to draw with,
  flushing deferred sub-image uploads first.
- ``ps2_texture_sampler_registers(tex)`` builds TEX1 and (when mipmapped)
  MIPTBP1 for native packets that write the sampler themselves. TEX1 is always
  written, otherwise the draw inherits the previous texture's MXL/MIPTBP1.

With ``ps2_enable_psmt8`` textures are stored as 8-bit palettized PSMT8 with a
CT16 CLUT. PNG decoding is ``PngLoader_ps2``. Animated texture updates are
throttled by ``PS2_DYNAMIC_TEXTURE_INTERVAL_TICKS``
(``Ps2PresentationTuning.h``): every touched tile dirties the whole atlas, so
the interval bounds EE/GS time without changing geometry.

Lighting
--------

``RenderLightingProfile_PS2.cpp`` and ``Ps2RenderLighting`` implement the
fixed-function lighting profile: light factor caching, per-vertex brightness
computation for terrain and entities, and the lightmap behavior of the GS
path (no per-fragment lightmap; sky/block light is folded into vertex color).

Presentation and pacing
-----------------------

``Ps2FramePacingPolicy`` converts the target FPS into fields per frame
(``fieldsPerFrame(fieldHz, targetFps)``, 0 = uncapped) and decides whether to
wait for the target period. ``PS2_TARGET_FPS`` is 30 in
``Ps2CoreTuning.h``; 0 unlocks. ``PS2_FORCE_GUI_SCALE``/``
PS2_LEGACY_GUI_SCALE`` fix the GUI scale (the 640x448 framebuffer would
otherwise lock the HUD at the tiny scale 1).

Depth
-----

``PS2_LINEAR_DEPTH`` (0 by default) selects between a W-buffer style linear
depth and the vanilla hyperbolic ``z_ndc`` mapping; the default is the
hyperbolic mapping with a raised near plane (``PS2_NEAR_PLANE`` 0.2) because
greedy-merged terrain would bow with linear screen-space interpolation. The
long rationale is in ``Ps2ClipGuard.h`` and ``Ps2PresentationTuning.h``.

Statistics
----------

``Ps2RenderStats`` and ``PS2_RENDER_STATS`` counters (draws, clipped and
rejected primitives, native versus fallback paths, strip/triangle flushes,
ortho Z ranges, per-phase cycles) are printed in the ``[PS2]`` log lines and
the ``[PS2][FRAME]`` summary. ``ps2_render_stats`` enables the verbose set.
