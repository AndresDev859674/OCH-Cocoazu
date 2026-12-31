Game data
=========

The game data (textures, sounds, music, languages, skins, console UI art) is
Mojang's plus project-made extras. It is **not** in this repository, and
neither is the Xbox Development Kit. At runtime the game reads a data tree
next to the executable, optionally packed into ``assets.pak``.

Runtime layout
--------------

The executable's directory is the base. On PC it is the staged
``bin/<Configuration>/`` folder; on consoles it is the install directory
(``mass:/OptiCraftHeritage/`` on PS2, ``apps/OptiCraft/`` on Wii, the title or
disc folder on Xbox).

::

    assets/            textures, languages, legacy UI art, skins
    resources/         sounds, music, streaming audio
    assets.pak         optional packed form of the above
    newfeatures.pak    content from newer Minecraft versions
    .minecraft/        (PC) options.txt, mods/, saves/, skins/
    mods/              installed .ochpack mods
    mods.txt           enabled/disabled mod state

``assets/`` holds ``terrain.png``, ``gui/``, ``mob/``, ``armor/``, ``item/``,
``environment/``, ``misc/``, ``art/``, ``achievement/``, ``font/``,
``particles.png``, ``blocks164.png``, ``ctm.png``, ``lang/``, ``legacy/``
(console menus), ``skins/`` and ``chococraft/``.

``resources/`` holds ``sound/``, ``newsound/``, ``sound3/``, ``sound1165/``,
``music/``, ``newmusic/``, ``streaming/``, ``legacy/`` and ``pe/`` audio.

Resource resolution
-------------------

``GameResources`` (``src/net/minecraft/src/core``) is the single entry point:

- ``getExeDir()`` - the install/base directory.
- ``getAssetsDir()`` / ``getAudioResourcesDir()`` - the ``assets/`` and
  ``resources/`` roots.
- ``resolve(mcPath)`` - resolves a Minecraft-style path (``/terrain.png``)
  and may answer with a ``pak://`` key when the pak holds it.
- ``open``/``openPath`` - an ``istream`` for a loose file or a pak entry.

``PlatformResources`` maps those roots per platform. ``AssetPak``
(``src/platform/storage``) mounts ``assets.pak`` from the base directory; the
readers that used to open the resolved path ask the pak instead when
``isPakPath`` says so. A missing pak, or a key it does not hold, falls through
to the loose tree, so a partial pak is valid.

``assets.pak`` format
---------------------

Written by ``scripts/make_pak.py`` and read by ``PakArchive``
(``src/platform/storage/PakArchive.h``): one uncompressed file, all integers
big-endian ``u32``:

- 32-byte header: ``MCPK`` magic, version 1, entry count, table offset,
  names offset, names byte count, data alignment, reserved.
- table: ``entryCount`` x 16 bytes (hash, name offset, data offset, size),
  sorted by (hash, name).
- names: NUL-terminated keys, relative to the packed ``data/`` directory
  (``assets/gui/items.png``), matched case-insensitively.
- data: each entry aligned to ``dataAlign``.

The reader keeps the file open, bisects the in-memory table and reads entries
with a seek, instead of walking the FAT directory chain per file (IOP on PS2,
libfat on Wii). Streaming readers above 256 KB open the pak path themselves
and use the entry's data offset.

``newfeatures.pak``
-------------------

A second pak with the blocks, items and textures added by later Minecraft
versions. ``NewFeatures`` (``src/net/minecraft/src/features``) searches for it
next to the executable/install and, on Xbox, ``D:/newfeatures.pak``. Without
it, the newer blocks fall back to missing textures and the newer mobs are not
drawn.

Data generation
---------------

The data is built in layers, one Minecraft version at a time, from the
official client jars and a launcher's asset folder. The scripts live in
``scripts/``; the jars and launcher assets are external.

Base layer (1.2.5)::

    python -I scripts/build_base_data.py --jar <1.2.5 jar> --assets <launcher assets> --out data

It verifies the jar and every sound against Mojang's SHA-1 and adds the
project art from ``resources/base_extras/``.

Later layers (scripts in ``scripts/port152``, ``port164``, ``port1710``) put
the newer textures into the 256x256 atlas cells (rewriting
``render/Texture152Atlas.h``), build ``blocks164.png``, add horses, leads,
language names, and finally the 1.7.10 textures and names. The full command
sequence is in each script's ``--help`` and in the history of the branches
the layers were built on. A data tree of the current version is what the
build consumes.

Other generators:

- ``scripts/make_night_panorama.py`` - the night main-menu background.
- ``tools/make_newfeatures_pak.py`` - ``newfeatures.pak`` from
  ``resources/newfeatures``.
- ``tools/make_recipes_263.py``, ``tools/make_structures_1165.py`` -
  recipe and structure tables.
- ``tools/nether1165/sounds_1165.py`` - downloads and verifies the newer
  Nether mob/block sounds into ``data/resources/sound1165``.
- ``tools/pcm_sfx/make_pcm_pak.py`` (+ ``pcm_sfx.cpp``) - converts the short
  sounds to decoded PCM when packing (decoding OGG during play caused 40-80 ms
  hitches). Build ``pcm_sfx`` with the platform compiler first.
- ``scripts/update_button_assets.py`` - regenerates the PS2 button sheet from
  ``resources/buttons_ps2.png``.
- ``scripts/update_skins_assets.py`` - the bundled skins.
- ``scripts/xbox/make_button_atlas.py``, ``make_crafting_icons.py``,
  ``make_crafting_groups.py`` - Xbox UI atlases and tables.

Pak tools: ``scripts/make_pak.py`` (pack), ``scripts/unpack_pak.py``
(unpack), ``scripts/pak_add.py`` (add entries), ``scripts/pak_tool_gui.py``
(GUI).

Audio formats
-------------

- Ogg Vorbis for music and long sounds (streamed from ``resources/`` or the
  pak).
- PCM WAV for short effects (``pcm_sfx``).
- PS2 ADPCM: 16-byte header, 16-byte blocks, 28 samples per block, played on
  SPU2 voices through audsrv (see ``docs/ps2/08-AUDIO.rst``).

Texture and resource packs
--------------------------

Texture packs are ``.zip`` files (or folders) installed under the game's
``texturepacks`` directory; ``.ochpack`` packages are installed under
``mods/`` and can carry assets too. ``TexturePackList``/``RenderEngine`` read
them on top of the base assets; a pack missing a texture falls back to the
base tree or the pak.

Build-time staging
------------------

The build only stages what the target needs:

- PS2: ``ninja -C build/ps2-release ps2-data`` (``scripts/meson/ps2_stage_data.py``,
  resource manifest in ``ps2_resource_manifest.py``) into ``bin/ps2/usb/MCBETA``.
- Wii: ``ninja -C build/wii-release wii-data`` copies ``data/assets`` and
  ``data/resources`` into ``bin/wii/sd/apps/OptiCraft``.
- Xbox: ``scripts/meson/xbox_stage_data.py`` uses ``-Dxbox_data_dir=`` (the
  data folder) and ``-Dxbox_assets_pak=`` (optional prebuilt pak), staging at
  the disc root.

PC does not stage data: point the executable's directory at an existing
``data/`` tree (or symlink ``assets``/``resources``).
