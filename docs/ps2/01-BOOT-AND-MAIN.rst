Boot and main
=============

Entry point
-----------

``src/ps2/main_ps2.cpp`` is the ELF entry point (compiled only with
``PS2_PLATFORM``)::

    int main(int argc, char* argv[])
    {
        if (!Ps2Bootstrap::initialize(argc, argv))
            return 1;
        ps2NetLogInit();            // UDP log, no-op unless built with PS2_NETLOG_HOST
        Minecraft::start(&username, &auth);
        Ps2Bootstrap::finishGame();
    }

``Minecraft::start`` never returns in a normal session; ``finishGame`` logs the
error and halts (``ps2HaltBlack``) instead of returning to the loader.

Bootstrap sequence
------------------

``Ps2Bootstrap::initialize`` (``src/ps2/system/Ps2Bootstrap.cpp``) runs, in
order:

1. ``ChangeThreadPriority(GetThreadId(), Ps2ThreadPriority::kMain)`` - the EE
   kernel has no time slicing and starts ``main`` at priority 0 while the
   frame loop busy-waits on vsync, so worker threads (the music stream) could
   only run inside IOP RPC windows. Lowering ``main`` lets workers preempt it.
2. ``Ps2LibcLocks::initialize()`` - newlib lock hooks for the multi-threaded
   runtime.
3. ``Ps2EarlyCrash::install()`` - installed before anything can throw; without
   it an escaped exception aborts silently (indistinguishable from a freeze).
4. ``ps2_dbg_init_memory()`` and the ``"[PS2] main() reached"`` log line.
5. ``Ps2Iop::initFileServices()`` - fileio/fileXio style IOP services.
6. ``Ps2Graphics::initialize()`` - GS/gsKit and VU setup; logs resolution and
   the size of the current GS texture context.
7. ``Ps2Input::initialize()`` then ``waitUntilReady()`` - pad initialization.
8. ``Ps2UsbDrivers::ensureForLaunch(argc, argv)`` - reloads USB mass-storage
   modules when the ELF was launched from ``mass:`` by a loader (OPL APPS)
   that reset the IOP without leaving a USB driver.
9. ``Ps2Assets::init(argc, argv)`` - locates ``data/``. If nothing is found the
   boot halts with ``ps2HaltNoData``.
10. ``Ps2Graphics::applyVideoPreference(installDir)`` - switches to 480p when
    ``video480p.txt`` exists in the install directory (see below).
11. Opens ``debug.log`` in the install directory, unless the install is on a
    read-only disc; in that case (or on failure) it falls back to ``mass:/``.
    A disc-booted install is never written to: some CD/DVD IOP drivers hang
    the SIF RPC instead of returning an error.
12. ``Ps2SaveSetup::selectStorage()`` - chooses Memory Card or mass storage.

Video mode
----------

``Ps2Graphics`` starts in the safe interlaced SD mode, which every cable
displays. ``progressivePreference()`` reads ``video480p.txt`` from the install
directory; ``setProgressivePreference(bool)`` writes it and
``applyVideoPreference`` applies it at boot. 480p requires component/D-terminal
output, so deleting the file from the USB stick is the escape hatch for a
black screen. The GS height is 448 (NTSC interlace), 512 (PAL) or 480 (480p);
``Ps2Graphics::height()`` reports the live value and is what
``ClientPlatformPolicy::initialHeight`` returns.

Boot screen
-----------

``src/ps2/boot`` draws the startup presentation before the game UI exists:
``Ps2BootScreen`` (sequence and timing), ``Ps2BootRenderer`` (GS drawing) and
``Ps2BootText`` (text). ``SavesPromptPS2`` asks which save device to use when
more than one is available. The boot screen runs before assets are used for
the game proper, so it only relies on the GS context and the pad.

Launch and install layout
-------------------------

The conventional install folder is ``OptiCraftHeritage`` on any readable
device (``mass:/OptiCraftHeritage/`` for USB, the disc, ``host:``, HDD). The
locator (``06-STORAGE.rst``) also accepts an explicit path from the launch
arguments, the device the ELF was launched from, and any folder holding the
probe asset, so the folder can be renamed.

Logging
-------

``McLog`` writes ``debug.log`` (session file) into the install directory or
``mass:/``. ``mc_log_level`` (Meson option) sets verbosity. With
``PS2_NETLOG_HOST`` defined, ``ps2NetLogInit`` mirrors every line as a UDP
datagram to that host on port 9999 (requires networking).
