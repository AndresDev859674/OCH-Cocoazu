Runtime and CRT
================

The Xbox runs the game on a modern VS2022 static CRT (UCRT + vcruntime +
libcpmt) glued to the 2003 XAPI/kernel. ``src/xbox/runtime`` is that glue.

Process entry
-------------

``XboxEntry.cpp`` mirrors the XDK's ``xapi0.c`` startup:

1. On the kernel's initial thread (which has no TLS block), size the static
   TLS block from ``_tls_used`` and store the Xbox TLS index.
2. Create the real main thread through XAPI ``CreateThread``, which allocates
   that TLS block, and let the initial thread return.
3. On the new thread: XAPI kernel patches (``XapiApplyKernelPatches``),
   ``XapiInitProcess``, the XDK runtime initializers in ``.CRT$RI*``, then
   the modern CRT startup (``mainCRTStartup``): UCRT init, C++ static
   constructors (``.CRT$XC*``) and ``main()``.

Because ``xapi0dat.obj`` would also define the ``.CRT$XI/XC`` bounds and
clash with the modern CRT, the entry defines its own bounds and runs the XDK
initializers itself.

CRT shim
--------

``XboxCrtShim.cpp`` implements the Win32 imports the modern CRT needs but
XAPI does not export (critical sections, thread-pool timers/waits, file APIs,
locale/string functions, TLS/Fls, events and semaphores, ...). It deliberately
includes no Windows or XDK headers: it declares the XAPI/kernel calls itself,
because the layout the CRT expects is the x86 desktop one.

``XboxImports.txt`` lists the 117 imports and ``XboxImports.asm`` (generated at
configure time) publishes the matching ``__imp__Name@N`` pointers, so the
CRT's ``dllimport`` call sites resolve statically. The assembly is built by a
MASM-compatible assembler (see ``01-TOOLCHAIN-AND-BUILD.rst``).

Pentium III vs. the SSE2 UCRT
-----------------------------

The Xbox CPU has SSE but no SSE2, while the VS2022 UCRT is compiled for SSE2.
``XboxP3Math.c`` (built with ``/arch:IA32``) provides x87/integer
implementations of the UCRT routines that do double math in SSE2 registers
without a CPU check: ``ldexp``, ``scalbn``, ``ceil``, ``floor``, the
formatter's ``log10`` and the x87 error hook. Being linked ahead of libucrt,
the library objects are never pulled in.

The remaining data-movement-only SSE2 (``movsd``/``movq``/``movlpd`` copies) is
rewritten after linking by ``scripts/meson/xbox_patch_sse2.py`` (formerly the
PowerShell ``patch_sse2_moves.ps1``).

At startup, ``pinCpuFeaturesToPentiumIII`` (``main_xbox.cpp``) also pins the
CRT's runtime CPU dispatch: it reads CPUID, calls ``_set_SSE2_enable(0)``,
forces ``__isa_available`` to the X86 level and sets MXCSR to its default
``0x1F80``. xemu may report more features than the real chip; this makes both
run the same x87 code paths.

Self-test
---------

``XboxSelfTest::run()`` (``system/XboxSelfTest.cpp``, log builds only) checks
integer/long/double math against Java reference values (``java.util.Random``
with fixed seeds, IEEE results) and exercises the CRT's double formatter. A
toolchain or runtime problem appears as one ``FAIL`` line in the log instead
of as broken terrain later.

Logging and crash handling
--------------------------

- ``XboxLogRing`` keeps a 64 KB in-memory copy of the log at plain C symbols
  (``g_xboxLogRing``), readable from guest memory with the xemu gdbstub
  tooling using the linker map.
- ``XboxCrashLog::install()`` catches crashes that bypass the red crash screen
  (access violations on any thread, C++ exceptions escaping worker threads)
  and parks the thread.
- ``XboxNetLog`` mirrors the log over UDP (build-time host).
- On-disk ``debug.log`` on ``T:`` is off by default (``XBOX_DISK_LOG`` 0):
  McLog reopens the file per line, which caused micro-stutter. The network log
  and the ring carry the same lines.

Clock and watchdog
------------------

``xboxGetMonotonicMicros()`` (``XboxClock.cpp``) is the cheap monotonic clock
used by the frame and lighting budgets. ``XboxWatchdog`` exists only in log
builds (``MC_LOG_LEVEL > 0``): the main loop publishes its current phase and
subphase, which the red crash screen and the log show when a frame hangs.

Build stamp
-----------

``XboxBuildStamp.h``/``xbox_build_stamp.py`` embed the version label and
source state; ``main_xbox.cpp`` logs it first so a boot that dies anywhere
after names its build.
