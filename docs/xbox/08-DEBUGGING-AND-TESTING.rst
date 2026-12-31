Debugging and testing
=====================

The Xbox has no console and, in production, no readable log file. The port
therefore ships several ways to observe a run, plus test builds.

Observing a run
---------------

- **Log level builds** (``-Dmc_log_level=1..3``): more ``MC_LOG_*`` output.
- **In-memory ring**: the last 64 KB of the log are always in guest memory
  (``g_xboxLogRing``), readable with the xemu gdbstub tooling using the
  linker map.
- **UDP log**: with ``-Dxbox_netlog_host=<PC ip>`` every line is also sent
  over the network (``XboxNetLog``).
- **Disk log**: ``XBOX_DISK_LOG`` (0 by default) writes
  ``T:\debug.log``; per-line reopen caused micro-stutter.
- **Red crash screen** and ``XboxCrashLog``: a crash that bypasses the screen
  (access violation on any thread, C++ exception escaping a worker thread) is
  logged and the thread parked.
- **Watchdog** (log builds): on a hang, the red screen and log show the last
  main-loop phase and subphase.
- **`XboxSelfTest`**: boot-time numeric checks against Java reference values,
  printed as ``FAIL`` lines.

Bring-up build
--------------

``-Dxbox_bringup=true`` builds only ``src/xbox/tools/XboxBringup.cpp`` - a
toolchain smoke test that proves the hybrid VS2022-compiler/XDK-linker image
boots and that exceptions, RTTI, string streams, ``std::thread``,
``thread_local`` and SEH work. It reports stages as full-screen colors:

- blue - ``main()`` reached (entry + modern CRT startup OK),
- orange - C++ exceptions, magenta - RTTI,
- cyan - string streams, white - ``std::thread``,
- brown - ``thread_local``, purple - plain SEH,
- green - everything passed,
- red - a check returned a wrong result.

A hang or crash freezes the screen on the stage color.

Launcher
--------

``-Dxbox_launcher=true`` builds ``XboxLauncher.cpp``: a ``default.xbe`` that
looks like the old Java launcher and lists the game XBEs found in the version
folders beside it, starting the selected one. A launched title sees its own
folder as ``D:``.

Autopilot
---------

``-Dxbox_autopilot=true`` (``XBOX_AUTOPILOT``) compiles the scripted test hooks
(``XboxAutotest243``, ``XboxAutotest245`` and the ``D:\`` text files they read:
``autopilot.txt``, ``autochest.txt``, ``autocycle``, ``autoseq.txt``,
``autoexit.txt``). They replay controller sequences and drive world
load/join/leave cycles without a person at the console. Never deploy an
autopilot XBE.

xemu vs. the console
--------------------

xemu is the quick loop, but it hides real-hardware problems:

- it executes SSE2, the Pentium III does not (the port pins the CRT to x87 and
  patches SSE2 moves);
- it may report more CPU features than the real chip;
- it gives more memory unless the title is limited to 64 MB;
- timing and I/O differ.

Test on hardware for anything touching memory, CPU feature dispatch or
performance. The build produces ``bin/<subdir>/iso/`` for the console and
``OptiCraft.iso`` for xemu; copy over FTP with the game closed (a running
``.xbe`` cannot be replaced).
