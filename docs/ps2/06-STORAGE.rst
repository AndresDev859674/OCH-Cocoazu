Storage
=======

Two independent storage problems: finding the game data, and picking where
saves go. ``src/ps2/storage`` handles both, with the generic ``PlatformStorage``
facade in front (``pak://`` paths go to the mounted asset pak, everything else
to ``Ps2SaveFileSystem``).

Asset location
--------------

``Ps2AssetLocator`` (``src/ps2/storage/assets``) resolves the ``data/`` root.
``INSTALL_FOLDER`` is ``OptiCraftHeritage``; it is still tried by name on every
device, but the locator also accepts an explicit path from the launch
arguments and scans for any folder containing the probe asset, so the install
folder may be renamed.

``Source`` values: ``Override`` (explicit path), ``LaunchDevice`` (device the
ELF was launched from), ``UsbMass``, ``HardDisk`` (``PS2_SUPPORT_HDD`` must be
enabled), ``Disc``, ``Host`` (``host:``).

``Ps2Assets`` is the facade used by the game:
``init(argc, argv)``, ``initComplete``, ``available``, ``dataDir``,
``source``/``sourceName``, ``installDir`` (the folder holding ``data/``,
also the default save root), ``assetDir``, ``resourcesDir``, ``resolve``/
``resolveExisting``, ``fileSize``, ``loadAsset``/``loadFile`` (aligned DMA
reads). Diagnostics collected during resolution are kept in
``Ps2AssetLocator::diagnosticLogs()``.

Disc installs are read-only: nothing is written there (see the boot log path
rule in ``01-BOOT-AND-MAIN.rst``).

Mass storage
------------

``Ps2Storage`` probes USB mass storage (``probeMassStorage(includeUnits)``,
``massAvailable``, ``massRoot``), tracks whether IOP/newlib file services are
initialized (``setFileIoReady``/``fileIoReady``, because static initializers may
probe assets before USB exists) and provides aligned whole-file reads for
DMA-oriented consumers. ``Ps2UsbDrivers`` loads the USB driver modules when the
launcher left none.

Save location
-------------

``Ps2SaveStorage`` selects one target:

- ``MemoryCard`` - ``mc0:`` or ``mc1:`` (``Ps2MemoryCard::port()``, chosen on
  the prompt; ``rootPath()`` returns the active slot, ``detectCards`` reports
  both slots, ``getFreeBytes`` queries space).
- ``MassStorage`` - the install directory when it is on writable USB/HDD,
  otherwise ``mass:/OptiCraftHeritage``.
- ``Disabled`` - no saves (``nosave:``).

``rootFor(target)`` returns a target's root without switching to it (the world
importer uses it to place a world on USB before making that device active).

At boot ``Ps2SaveSetup::selectStorage()`` shows the saves prompt
(``SavesPromptPS2``: Memory Card or mass storage). For the Memory Card it
initializes the card, offers formatting when it is present but unformatted,
and falls back to mass storage/disabled when unusable. It also repaints both
gsKit buffers black at the end so a stale boot frame cannot flicker over the
game menu.

The low-level pieces are ``Ps2MemoryCardFileSystem`` (libmc file API),
``MassSavePS2`` and ``McSavePS2`` (the two save transports) and
``Ps2MemoryCard`` (slot, formatting, free space). ``Ps2SaveStorage::root()``
is what ``ClientPlatformPolicy::minecraftDirectory`` returns, so
``mods.txt``, options and worlds all live under the selected root.

Java shims
----------

``src/ps2/java/File_ps2.cpp`` and ``Runtime_ps2.cpp`` provide the Java-style
``File`` and ``Runtime`` behavior the ported code expects on top of these
paths. ``Resource_ps2.cpp`` maps resource lookups to the asset roots.
