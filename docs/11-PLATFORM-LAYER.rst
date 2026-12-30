Platform layer
==============

``src/platform`` holds the interfaces every target implements plus the shared
services built on them. This document covers the configuration contract, the
per-platform policies and the concrete services (storage, input, audio,
threads, tuning).

Configuration contract
----------------------

``PlatformConfig.h`` defines hardware macros from compiler defines
(``PS2_PLATFORM`` -> ``PLATFORM_PS2``, ``WII_PLATFORM`` -> ``PLATFORM_WII``,
``XBOX_PLATFORM`` -> ``PLATFORM_XBOX``, otherwise ``PLATFORM_PC``) and then
capability macros. The two gameplay profiles are orthogonal:

- ``PLATFORM_BOUNDED_WORLD`` - world must fit a fixed memory budget.
- ``PLATFORM_CONSOLE_LOW`` - weak CPU profile.

Other feature switches (each with a default derived from the target) include
``PLATFORM_HAS_CONTROLLER_CALIBRATION``, ``PLATFORM_HAS_ASPECT_RATIO_OPTION``,
``PLATFORM_CACHE_NEAREST_PLAYER``, ``PLATFORM_THROTTLE_ENTITY_AI``,
``PLATFORM_ENTITY_CHUNK_RETENTION``, ``PLATFORM_RANDOM_SPLIT_MULTIPLY``
(bit-identical 32-bit java.util.Random), ``PLATFORM_DIRECT_ANALOG_MOVEMENT``,
``PLATFORM_ASYNC_CHUNK_GENERATION``, ``PLATFORM_OPTIFINE_CUSTOM_ANIMATIONS``/
``_RANDOM_MOBS``/``_CUSTOM_FONTS``, ``PLATFORM_LOCAL_STATS``,
``PLATFORM_ENUMERATE_SAVE_DIRECTORIES``, ``PLATFORM_LOCAL_RESOURCES_ONLY``,
``PLATFORM_REGION_WHOLE_FILE_BUFFER``, ``PLATFORM_POPULATION_BLOCK_WRITER``,
``PLATFORM_CHUNK_LOCAL_DECORATION``, ``PLATFORM_USE_HEIGHTMAP_TERRAIN`` and
the lighting/frame-budget constants (``PLATFORM_LIGHTING_*``,
``PLATFORM_AUTOSAVE_PERIOD_TICKS``, ``PLATFORM_GENERATE_CHUNKS_PER_TICK``...).

Client policy
-------------

``ClientPlatformPolicy`` (header + one implementation per target) answers
per-platform startup questions: initial window size, the game data directory
(``minecraftDirectory``), the roots offered by the in-game file browser
(``storageRoots``), whether saves live in a ``saves/`` subdirectory,
game-settings defaults, startup texture preloading, world-entry asset
release, panorama sampling grid, and crash reporting.

Storage
-------

``Storage.h`` is a namespace facade (``exists``, ``mkdirs``, ``removeFile``,
``renameFile``, ``readFile``, ``readFileRange``, ``writeFile``,
``appendFile``, ``writeStreaming``, ``listDirs``, ``listPathEntries``,
``join``...). Backends:

- PC: POSIX file system (``PosixFileSystem``, ``StdioStream``).
- PS2: ``Ps2SaveFileSystem`` (Memory Card and USB mass storage).
- Wii: POSIX over libfat (SD/USB) through ``PosixFileSystem``.
- Xbox: XAPI file functions in ``src/xbox/storage/XboxFileSystem.cpp``,
  routed through the same ``PosixFileSystem`` API (``T:/U:`` devices).

On top of the backend, the asset pak layer (``AssetPak``, ``PakStorage``,
``PakArchive``, ``PakFile``) mounts ``assets.pak`` beside the executable and
serves read-only ``pak://`` paths, so a shipped world or asset can live inside
the pak and still go through the normal save-format code.

Input
-----

``Input.h`` defines the platform snapshots (``PlatformTextInputSnapshot``,
``PlatformGamepadSnapshot``) and helpers. ``InputBackend_<target>.cpp``
produces them: PC from SDL2 keyboard/mouse/gamepad, PS2 from the pad driver
(``Ps2InputMapper``, ``Ps2PadState``, ``Ps2PadKeyCodes``), Wii from
WPAD/PAD, Xbox from XInput. The LWJGL subset (``Display``, ``Keyboard``,
``Mouse``, ``GLContext``) has one implementation per target under
``src/<target>/lwjgl``.

Audio
-----

``SoundManager_<target>.cpp`` implements the facade in
``src/platform/audio``: miniaudio on PC, audsrv ADPCM on PS2, ASND on Wii,
DirectSound on Xbox. ``AudioAssetFormat`` and ``VorbisAssetOpen`` describe
the asset formats (Ogg Vorbis, PCM, ADPCM); ``AudioSpatialization`` maps
positions to the stereo/5.1 output.

Renderer and display
--------------------

The render facades are described in ``07-RENDERING.rst``. Display/context
creation lives in ``src/<target>/lwjgl`` (``Display_*.cpp``,
``GLContext_*.cpp``).

Threads and synchronization
---------------------------

``PlatformThread`` (``Thread.h``) wraps the native thread with a stack size,
priority and affinity mask; ``Mutex.h`` the lock. Wii's implementation stores a
raw handle, the others hide an ``Impl``. ``ChunkGenerationScheduler`` and the
networking threads are the main users.

Diagnostics and profiling
-------------------------

``Log.h`` (``MC_LOG_*``, level from ``mc_log_level``), ``Profiler_<target>``,
``ClientProfilerBackend_<target>``, ``Diagnostics_<target>`` and
``ScreenshotBackend_<target>`` are the per-target diagnostic services.
``WorldLoadTrace`` and ``NetCodeSection`` are shared helpers for world-load
timing and network shutdown ordering.

GPU compute accelerators (PC)
-----------------------------

PC builds can use two optional GPU compute backends. Both load their vendor
library at runtime (``dlopen``/``LoadLibrary``), so the build has no CUDA or
OpenCL SDK dependency and the game starts normally when no driver is present.

- ``src/pc/cuda/PcCudaAccelerator`` - CUDA Driver API detection, one shared
  context, device info, CUDA 6+ managed memory and per-thread
  ``cuCtxSetCurrent``. It selects the device with the largest VRAM when
  several are present. ``OPTICRAFT_CUDA=0`` disables it. As of this import it
  submits no kernels: it is context/hardware scaffolding, and the header says
  so.
- ``src/pc/cuda/PcMultiGpuDetector`` - detects NVLink/peer access, multiple
  NVIDIA GPUs, and AMD CrossFire through dynamically loaded NVML/ADL. It only
  reports hardware; no rendering is split across GPUs.
- ``src/pc/opencl/PcOpenClAccelerator`` (+ ``PcOpenClNoise.h``) - OpenCL ICD
  loaded at runtime, GPU enumeration preferring fp64 devices, embedded noise
  kernels, a permutation-table cache and batched dispatch. It self-tests
  against a CPU reference at startup and benchmarks CPU vs GPU in auto mode.
  ``OPTICRAFT_OPENCL=0`` disables it; ``OPTICRAFT_OPENCL_NOISE=0`` disables
  only the noise kernels; ``OPTICRAFT_OPENCL_BENCH=1`` logs the benchmark and
  ``OPTICRAFT_OPENCL_NOISE_VERIFY=1`` verifies every batch.

``src/pc/PcFocusOn`` maps the "Focus On" setting (Full CPU / GPU / Full GPU)
onto the chunk mesh scheduler budgets in ``PcLegacyMeshScheduler``.

The OpenCL noise path is integrated in
``worldgen/NoiseGeneratorOctaves``: the double-precision octave path submits a
batch and, on the first real batch (or every batch in verify mode), compares
the result with the CPU reference and disables acceleration on a mismatch.
The overworld generator in this tree is the 1.7.10 ``Terrain1710`` path, which
does not sample through ``NoiseGeneratorOctaves``; the Nether/End providers,
the biome source and any other ``NoiseGeneratorOctaves`` user do.

Tuning
------

``PlatformTuning.h`` pulls the per-target tuning headers
(``PlatformClientTuning.h``, ``PlatformGameTuning.h``,
``PlatformInputTuning.h``, ``PlatformAsyncTuning.h``, ``WiiTuning.h``,
``XboxTuning.h``, the PS2 tuning headers under ``src/ps2/tuning``). They hold
the numeric policies for view distance, chunk budgets, lighting budgets,
entity throttles and renderer limits.

Per-target summary
------------------

PC
  SDL2 window/input, OpenGL (or Direct3D 9 on Windows), POSIX storage, GL
  rendering. Entry ``src/pc/Main.cpp``. A 32-bit ``PLATFORM_PC_LEGACY`` profile
  shares the incremental terrain builder with Xbox.

PlayStation 2
  PS2SDK, EE core, GS via gsKit-style paths, VU0/VU1 microcode for terrain and
  mesh finalization, Memory Card/USB storage, DualShock input, audsrv audio.
  32 MB main memory. Entry ``src/ps2/main_ps2.cpp``.

Nintendo Wii
  devkitPPC/libogc, GX rendering, MEM1/MEM2 heaps (``WiiHeap``), libfat
  storage, WPAD/PAD input, ASND audio. Entry ``src/wii/main_wii.cpp``.

Original Xbox
  XDK 5849, Direct3D 8 on NV2A, XInput, DirectSound on the MCPX APU, XAPI
  storage on ``T:/U:``, 64 MB retail memory limit. Entry
  ``src/xbox/main_xbox.cpp``; see ``docs/XBOX_PORT.md``.
