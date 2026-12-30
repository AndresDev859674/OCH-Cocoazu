Storage
=======

The Wii uses libfat for SD/USB storage. ``src/wii/system/WiiEarlyStorage``
mounts it, ``Resource_wii.cpp`` and ``File_wii.cpp`` map the game's resource
and Java-file abstractions onto it, and ``PlatformStorage`` (Wii backend)
routes ``pak://`` paths to the mounted asset pak and everything else to the
POSIX file system libfat provides.

Mounting and install discovery
------------------------------

``wiiEnsureStorage()`` (in ``WiiEarlyStorage.cpp``) tries to mount the
devices in order: ``sd``, ``usb``, ``usb2``..``usb4``, ``carda``, ``cardb``.
USB mounting is retried (4 attempts, 500 ms apart) because the port can take a
moment to appear. It then searches for the install directory
``/apps/OptiCraft`` on each mounted device and probes it with
``/data/assets/font.txt``. An install packed with ``scripts/make_pak.py``
ships ``assets.pak`` beside ``data/`` (and may have no loose
``data/assets``), so ``/assets.pak`` also counts as a valid install.

``wiiGetAppDir()`` returns the chosen root; ``wiiHasGameData()`` says whether
it is usable. The expected layout is ``sd:/apps/OptiCraft`` or
``usb:/apps/OptiCraft`` with ``data/assets``, ``data/resources`` and/or
``assets.pak``.

Game data directory
-------------------

``ClientPlatformPolicy_WII::minecraftDirectory`` is
``<exe dir>/.minecraft``; the file browser roots are that directory plus
``sd:/``, ``usb:/`` and the other mounted devices. Saves use the ``saves/``
subdirectory (``saveConverterUsesSavesSubdirectory`` true).

Resource access
---------------

``Resource_wii.cpp`` implements ``Resource::getResource``: a DOL is loaded
whole into MEM1, so the ~10 MB of assets are not embedded - they stay on the
SD/USB install and can be replaced without rebuilding. Requests come as
``/terrain.png``-style paths; the leading slash is dropped and the rest is
resolved under ``<app>/data/assets`` through ``GameResources``. It calls
``wiiEnsureStorage()`` first because it runs from static initializers before
``main``.

``File_wii.cpp`` implements ``java/File`` over libfat with two deliberate
differences from the desktop version:

1. no ``realpath()`` - libfat paths carry a device prefix (``sd:/apps/...``)
   and realpath would either fail or rewrite them into something libfat no
   longer recognizes;
2. no ``/proc/self/exe`` and no ``$HOME`` - the install directory is fixed
   and comes from ``GameResources::getExeDir()``.

Storage facade
--------------

``src/platform/storage/StorageBackend_WII.cpp`` implements
``PlatformStorage``: ``exists``, ``mkdirs``, ``removeFile``, ``renameFile``,
``readFile``, ``readFileRange``, ``writeFile``, ``appendFile``,
``writeStreaming``, ``listDirs``, ``listPathEntries``, ``join``. Paths
starting with ``pak://`` are served read-only from ``assets.pak``
(``PakStorage``/``AssetPak``/``PakArchive``/``PakFile``), so a world shipped
inside the pak - the legacy tutorial - opens through the same save-format code
as one on the SD card.
