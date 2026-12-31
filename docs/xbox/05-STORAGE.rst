Storage
=======

The Xbox has several fixed drives and no POSIX layer. ``src/xbox/storage``
implements the shared ``PosixFileSystem`` API with XAPI calls, and
``src/xbox/system`` decides which drive is which.

Drives
------

- ``D:`` - the game/disc drive. The game reads assets from here
  (``assets.pak``, ``data\``, ``texturepacks\``). ``XboxGameDrive::
  mapToImageFolder()`` relinks ``D:`` to the folder of the running XBE at
  startup, so a launcher that starts ``D:\1.7.10\OptiCraft.xbe`` still gives the
  title its own folder as ``D:``.
- ``T:`` - the title's data drive, mapped by XAPI to
  ``E:\TDATA\<title id>``. Worlds, options and statistics live here.
- ``Z:`` - the title's utility/cache partition, used when ``T:`` cannot be
  written.
- ``U:`` - user data (memory units), reachable through XAPI.
- ``E:`` - the main hard-disk data partition (where ``T:`` physically lives).

``XboxWritableRoot::get()`` picks ``"T:"`` or ``"Z:"`` on first call;
``ClientPlatformPolicy_XBOX::minecraftDirectory`` is
``<writable>/.minecraft``, and the file browser roots are that directory,
``<writable>/`` and ``D:/``.

File system
-----------

``XboxFileSystem.cpp`` provides the ``PosixFileSystem`` functions
(``exists``, ``mkdirs``, ``removeFile``, ``renameFile``, ``readFile``,
``writeFile``, ``listDirs``, ``listPathEntries``, ...) with XAPI:

- paths arrive with ``/`` separators and are converted to XAPI's ``\``;
- a bare ``"D:"`` becomes ``"D:\"``; trailing separators are stripped
  (``FindFirstFile`` rejects them);
- attributes come from ``FindFirstFile``; the 2003 XDK headers predate
  ``INVALID_FILE_ATTRIBUTES``, so it is defined locally.

``PlatformStorage`` (Xbox backend) routes ``pak://`` paths to the mounted
``assets.pak`` and everything else to this file system. ``src/xbox/java/
File_xbox.cpp``, ``Resource_xbox.cpp`` and ``Runtime_xbox.cpp`` are the
Java-style shims on top.

Data layout
-----------

Game read-only data (disc or install folder)::

    D:\
      default.xbe  OptiCraft.xbe  OptiCraft_720p.xbe  OptiCraft_exp.xbe ...
      assets.pak          (optional packed assets/resources)
      newfeatures.pak     (content from newer versions)
      data\assets\        (when not packed)
      data\resources\
      texturepacks\

Writable title data::

    T:\.minecraft\
      options.txt  mods.txt  servers.dat
      mods\  saves\  skins\  stats\  texturepacks\

The launcher layout keeps one folder per game version next to
``default.xbe`` (``D:\1.2.5\``, ``D:\1.5.2\``, ...), each with its own XBEs and
data; ``version.txt`` optionally describes a folder.

Asset pak
---------

``assets.pak`` is read by ``AssetPak``/``PakArchive`` (see
``12-GAME-DATA.rst``). If present next to the executable it is preferred over
loose files; a missing key falls back to the loose tree.

Saves
-----

``SaveFormatOld``/``SaveHandler`` write worlds under the ``.minecraft`` folder
on the writable drive, in the same McRegion/Anvil format as the other
platforms. The save converter uses a ``saves/`` subdirectory
(``saveConverterUsesSavesSubdirectory`` true on Xbox).
