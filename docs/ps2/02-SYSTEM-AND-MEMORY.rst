System and memory
=================

The PS2 target runs on the Emotion Engine with 32 MB of main RDRAM, a 16 KB
scratchpad, 8 KB data cache, the IOP for I/O, and VU0/VU1 with their own
memory. ``src/ps2/system`` holds the runtime pieces that make the port work on
that hardware.

Threads and priorities
----------------------

``Ps2ThreadPriority.h`` documents the EE scheduler: lower number = higher
priority, no time slicing; a thread runs only while all higher-priority
threads are blocked.

- ``kMain = 96`` - the frame loop. Started at 0 by the kernel, lowered in
  ``Ps2Bootstrap`` so workers can preempt it. It must stay numerically above
  lwIP's tcpip thread (88), or the busy-waiting frame loop starves
  ``tcpip_init`` forever.
- ``kMusicStream = 32`` - the music stream thread; blocked on IOP RPC most of
  the time.
- ``kAssetIo = 48`` - background texture asset I/O.
- ``kNetwork = 92`` - application network workers (below lwIP, above main).

Heap
----

``Ps2Heap`` (``Ps2Heap.h``/``.cpp``) is not an allocator: it is the
allocation-failure diagnostics layer, the PS2 counterpart of the Wii one. An
``operator new`` override captures the request size and caller and writes five
short lines for ``GuiErrorScreen`` through ``platformCaptureBadAlloc``. The
failure is logged from the allocation site, not the catch site, because after a
refused request the unwinder itself may need memory and never reach a handler.
It only catches allocation failure, not heap corruption; ``Ps2GsQueue`` has its
own overflow guard for the documented gsKit queue case.

``ps2_dbg_*`` counters (``ps2_dbg_ram_free_kb``, ``ps2_dbg_malloc_used_kb``,
``ps2_dbg_gs_queue_ram_bytes``, ``ps2_dbg_vram_current_kb``, ...) feed the F3
overlay and the ``[PS2][FRAME]`` log.

Scratchpad
----------

``Ps2Scratchpad.h`` is the allocation map for the 16 KB SPR at
``0x70000000``: no wait states and no data cache. It holds the GIF packet
staging buffers of ``Ps2Vu0Draw3D`` (6 KB and 9 KB), which otherwise exceed
the 8 KB data cache and evict themselves on every batch.

Rules encoded in the header: CPU access only (no DMA without the SPR address
bit), main thread only (the scratchpad is not saved across thread switches),
fixed offsets claimed centrally, and each user ``static_assert``s its size.

libc and runtime shims
----------------------

- ``Ps2LibcLocks`` - newlib lock hooks for a multithreaded program.
- ``Ps2Atomic.c``, ``Ps2AlignedErrno.c`` - the C shims pinned by the build
  (errno access and atomics that newlib expects).
- ``Ps2EarlyRuntime.cpp`` - minimal runtime setup before the C++ runtime is
  usable.
- ``Ps2EarlyCrash`` - installs the early exception/crash handler.
- ``Ps2TerminateRuntime.cpp`` - ``std::terminate``/abort behavior on the EE.
- ``Ps2Clock`` - a cheap monotonic clock from COP0 Count (294.912 MHz, 32-bit,
  wraps every ~14.6 s; it is extended to 64 bits by accumulating deltas, so it
  must be read at least once per wrap). It measures durations only;
  ``System::nanoTime`` stays on ``std::chrono`` for the game clock.

IOP
---

``Ps2Iop`` initializes file services (``initFileServices``), loads IOP modules
(``loadModule``) and ensures built-in ROM modules (``ensureRomModule``:
``Sio2``, ``Pad``, ``MemoryCardManager``, ``MemoryCardServer``). External
modules are loaded from the data tree by ``Ps2IrxLoader::load(assetKey,
fallbackPath)`` (for example ``irx/audsrv.irx``), with the SDK path as
fallback.

``Ps2UsbDrivers::ensureForLaunch`` reloads the USB mass-storage driver when
the ELF was launched from ``mass:`` by a loader that reset the IOP.

Remote debug and logging
------------------------

- ``Ps2RemoteDebug::checkpoint(site)`` is a no-op unless built for remote
  debugging (``ps2_remote_debug``); under ps2link it marks progress points.
- ``Ps2NetLog`` mirrors ``debug.log`` over UDP when ``PS2_NETLOG_HOST`` is
  defined at build time.
- ``Ps2WorkProfiler``/``Ps2ExtendedProfiler``/``Ps2Perf.h`` feed the frame
  and phase counters.
- ``Ps2OptimizationValidation`` (``ps2_optimization_validation`` option)
  enables low-overhead counters used to validate the optimization paths
  (lighting drain, population access, ...).

Memory-related tuning lives in ``05-WORLD-AND-STREAMING.rst`` and
``04-TERRAIN-AND-VU.rst`` (mesh memory policy).
