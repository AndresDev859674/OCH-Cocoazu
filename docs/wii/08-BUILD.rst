Build
=====

The Wii branch is ``meson/wii/meson.build`` (the port of ``cmake/wii.cmake``)
plus ``scripts/meson/gen_cross.py --target wii`` for the cross file. The entry
script is ``build_scripts/build_wii.py`` (``build_wii_debug.py``,
``build_wii_bringup.py``, ``clean_wii.py``/``clean_wii_debug.py``/
``clean_wii_bringup.py``).

Configure
---------

``build_wii.py`` writes ``build/wii-release/wii-cross.ini`` and runs::

    meson setup build/wii-release --buildtype=release \
        --cross-file build/wii-release/wii-cross.ini -Dplatform=wii
    meson compile -C build/wii-release

devkitPro resolution: ``$DEVKITPRO``, else ``/opt/devkitpro`` or
``C:/devkitPro`` if they contain ``devkitPPC``. The cross file sets the
``powerpc-eabi-*`` binaries, the machine flags
(``-DHW_RVL -mrvl -mcpu=750 -meabi -mhard-float``), host machine
``system = 'wii'``, ``cpu_family = 'ppc'``, ``cpu = 'powerpc750'``,
``endian = 'big'``, ``needs_exe_wrapper = true`` and the devkitPro paths as
properties.

Options
-------

``wii_bringup`` (build only the toolchain smoke test), ``wii_enable_sound``,
``wii_enable_network``, ``wii_widescreen``, ``wii_oom_error_screen``,
``wii_deflicker``, ``wii_texture_rgb5a3``, ``wii_gc_sections``,
``wii_console_low``, ``wii_bounded_world`` (default true), ``wii_log_level``
(compatibility alias for ``mc_log_level``). Shared: ``platform``,
``mc_log_level``, ``opticraft_native17``, ``opticraft_msa_client_id``.

Defines
-------

``-DHW_RVL -DWII_PLATFORM -DGEKKO``, ``-DOPTICRAFT_NATIVE17``,
``-DMC_LOG_LEVEL``, ``-DWII_DEFLICKER``, ``-DWII_TEXTURE_RGB5A3``,
``-DWII_OOM_ERROR_SCREEN``, ``-DNO_NETWORK`` or ``-DWII_ENABLE_NETWORK=1``,
``-DWII_WIDESCREEN``, ``-DPLATFORM_CONSOLE_LOW=1``,
``-DPLATFORM_BOUNDED_WORLD=0`` (only when bounded world is disabled),
``-DNO_SOUND`` and ``-DNDEBUG`` for release-like build types.

Compilation
-----------

- ``-fno-math-errno -fno-trapping-math``, ``-frtti`` for C++ (the game uses
  RTTI: ``dynamic_cast`` on screens and saves).
- ``-O2`` in release, ``-Os`` in minsize; ``-ffunction-sections
  -fdata-sections`` with ``wii_gc_sections``.
- Includes: ``src``, ``src/pc``, ``src/wii``, ``external/stb``,
  ``external/zlib/contrib/minizip``, ``libogc/include``,
  ``portlibs/wii/include``, ``portlibs/ppc/include``.
- Sources are grouped into ``wii_main``, ``wii_strict``
  (``-ffp-contract=off``) and ``wii_minizip`` (``-DUSE_FILE32API``) static
  libraries.

Link
----

- ``-Wl,-Map,<build>/OptiCraft.map``; ``-s`` in release; ``-Wl,--gc-sections``
  with ``wii_gc_sections``.
- Library dirs: ``libogc/lib/wii``, ``portlibs/wii/lib``, ``portlibs/ppc/lib``.
- Libraries: ``z`` and ``wiikeyboard`` (not for bringup), ``fat``,
  ``asnd`` when sound, ``wiiuse bte ogc m``. zlib must be installed as a
  devkitPro portlib (``ppc-zlib``) or the configure step errors.

Post-link and staging
---------------------

``wii_postlink.py`` (``wii-postlink`` target): reads the ELF
(``powerpc-eabi-readelf``), converts it to a DOL with ``elf2dol`` when
available, embeds the project version, and stages the result into
``bin/wii/sd/apps/OptiCraft``.

Data staging is on demand::

    ninja -C build/wii-release wii-data

which copies ``data/assets`` and ``data/resources`` into the app directory.

Bring-up
--------

``-Dwii_bringup=true`` builds only ``src/wii/tools/WiiBringup.cpp`` and
``src/wii/system/WiiConsole.cpp`` - a minimal toolchain/video/console smoke
test without the game or the portlibs.
