Boot and main
=============

Entry point
-----------

``src/wii/main_wii.cpp`` (compiled with ``WII_PLATFORM``) is the DOL entry
point::

    int main(int argc, char** argv)
    {
        if (!WiiBootstrap::initialize())
            return 1;

        jstring username = "Player";
        jstring auth = "-";
        Minecraft::start(&username, &auth);
        WiiBootstrap::shutdown();
        return 0;
    }

Bootstrap
---------

``WiiBootstrap::initialize`` (``src/wii/system/WiiBootstrap.cpp``):

1. ``wiiEnsureStorage()`` - mounts the device and finds the install.
2. ``wiiHasGameData()`` - probes ``data/assets/font.txt`` (or ``assets.pak``).
   On failure it shows an early-video text screen ("Assets couldn't be
   loaded", expected paths ``sd:/apps/OptiCraft``, ``usb:/apps/OptiCraft``)
   and waits for HOME.
3. Logs the app directory and calls ``lwjgl::Display::create()``, which runs
   ``wiigl_init(widescreen)``, ``WiiInput::initialize(width, height)`` and
   ``WiiSystemEvents::install()``.

``shutdown`` calls ``WiiInput::shutdown()`` and ``wiigl_shutdown()``.

Early init
----------

``WiiEarlyInit`` (``src/wii/WiiEarlyInit.*``) is the pre-game layer used
before ``Minecraft`` exists:

- ``WiiEarlyVideo`` - ``VIDEO_Init``, ``CONF_Init``, preferred mode,
  framebuffer allocation and ``console_init``. It also handles the 16:9
  aspect fix: when the console is set to 16:9, ``viWidth`` is expanded to 678
  and ``viXOrigin`` recomputed, removing pillarboxing.
- ``WiiEarlyLog`` - logging before the heap is ready.
- ``WiiEarlyStorage`` - libfat mounting and the app-directory search.
- ``WiiEarlyMemory`` - captures the initial heap arenas
  (``02-MEMORY.rst``).
- ``WiiConsole`` - text output on the early framebuffer.
- ``WiiEarlyCrash`` - early exception handler.
- ``WiiSystemEvents`` - installs the RESET/POWER/HOME callbacks.
  ``exitRequested()`` is polled by the display layer; ``clearExitRequest``
  resets it.

Video mode
----------

The video mode is not chosen by the application. ``VIDEO_GetPreferredMode``
reports what the console and cable are set to (NTSC 640x480, PAL 640x528,
progressive with component), so ``lwjgl::Display::setDisplayMode`` is
advisory. ``wiigl_width()``/``wiigl_height()`` read the live ``GXRModeObj``.
Widescreen defaults to the console's aspect ratio setting
(``CONF_GetAspectRatio``) unless ``wii_widescreen`` forces 16:9.

Close requests
--------------

There is no window: ``lwjgl::Display::isCloseRequested()`` maps to the
console's exit affordances (front-panel RESET/POWER, HOME on a Wii Remote),
delivered as libogc callbacks through ``WiiSystemEvents``.

Logging
-------

``MC_LOG_*`` with the level from ``mc_log_level`` (``wii_log_level`` is a
compatibility alias). The OOM screen (``wii_oom_error_screen``) shows heap
diagnostics from ``WiiHeap`` (``02-MEMORY.rst``). The crash handler is
``CrashHandler_wii.cpp``.
