Build
=====

The PS2 branch is ``meson/ps2/meson.build`` (the port of ``cmake/ps2.cmake``)
plus ``scripts/meson/gen_cross.py --target ps2`` for the cross file. The entry
script is ``build_scripts/build_ps2.py`` (``build_ps2_debug.py`` for debug,
``clean_ps2.py`` to remove the directory).

Configure
---------

``build_ps2.py`` writes ``build/ps2-release/ps2-cross.ini`` and runs::

    meson setup build/ps2-release --buildtype=release \
        --cross-file build/ps2-release/ps2-cross.ini -Dplatform=ps2
    meson compile -C build/ps2-release

PS2SDK root resolution: ``-Dps2dev_root=``, else ``$PS2DEV``, else
``/usr/local/ps2dev``. ``$PS2SDK`` overrides ``<ps2dev>/ps2sdk``. The toolchain
is ``ee-gcc``/``ee-g++`` (binaries prefixed ``mips64r5900el-ps2-elf-`` in newer
PS2SDK installs; ``dvp-as`` is searched under ``<ps2dev>/dvp/bin`` and
``<ps2dev>/bin``).

Options
-------

All ``ps2_*`` options are in ``meson.options``: ``ps2_ntsc_mode``,
``ps2_enable_vu1_terrain``, ``ps2_enable_vu0_mesh_finalize``,
``ps2_enable_perspective_textures``, ``ps2_enable_psmt8``,
``ps2_merge_water_tops``, ``ps2_render_stats``,
``ps2_optimization_validation``, ``ps2_remote_debug``,
``ps2_enable_sound``, ``ps2_enable_network``, ``ps2_netlog_host``,
``ps2_static_ip``/``_mask``/``_gateway``/``_dns``, ``mc_log_sync_writes``,
``mc_log_commit_every``, ``ps2_output_dir`` (default ``bin/ps2``),
``ps2dev_root``.

Constraints enforced at configure time:

- ``ps2_netlog_host`` and ``ps2_static_ip`` require
  ``ps2_enable_network``.
- ``ps2_remote_debug`` cannot be used with ``buildtype=release`` (it needs
  symbols).
- ``ps2_optimization_validation`` warns without ``mc_log_level >= 1``.
- ``ps2_netlog_host`` bumps the effective log level to at least 1.

Defines
-------

``-D_EE``, ``-DPS2_PLATFORM``, ``-DNO_EGL``, ``-DOPTICRAFT_NATIVE17``,
``-DMC_LOG_LEVEL``, ``-DOPTICRAFT_MSA_CLIENT_ID``, ``-DNO_NETWORK`` or
``-DPS2_ENABLE_NETWORK=1``, plus the option-driven defines:
``PS2_NTSC_MODE``, ``PS2_ENABLE_VU1_TERRAIN``,
``PS2_ENABLE_VU0_MESH_FINALIZE``, ``PS2_ENABLE_PERSPECTIVE_TEXTURES``,
``PS2_ENABLE_PSMT8``, ``PS2_RENDER_STATS``, ``PS2_OPTIMIZATION_VALIDATION``,
``PS2_MERGE_WATER_TOPS``, ``PS2_REMOTE_DEBUG``, ``MC_LOG_SYNC_WRITES``,
``MC_LOG_COMMIT_EVERY``, ``NO_SOUND``, ``PS2_NETLOG_HOST``,
``PS2_WRAP_NETMAN`` and the static-IP byte arrays. Networking without remote
debug also defines ``PLATFORM_CONSOLE_TLS=1`` and the console mbedTLS config.

Compilation
-----------

- ``-mno-check-zero-division -fno-math-errno -fno-trapping-math`` and
  ``--param l1-cache-size=8 --param l1-cache-line-size=64
  --param l2-cache-size=0`` describe the R5900's 8 KB data cache and lack of
  an L2.
- Release/minsize add ``-O2 -fno-ident -fno-asynchronous-unwind-tables
  -ffunction-sections -fdata-sections``; remote-debug builds force ``-O2 -g``.
- Sources are split into static libraries by group: ``ps2_main``,
  ``ps2_strict`` (with ``-ffp-contract=off``), ``ps2_minizip``
  (``-DUSE_FILE32API``), ``ps2_usbdrv`` (with the IRX directory and a hash of
  the IRX files as a build dependency) and ``ps2_errno`` (``-fno-lto``).
- VU microcode: ``dvp-as`` assembles ``Ps2Vu1Terrain.vsm`` and
  ``Ps2Vu0MeshFinalize.vsm`` into objects linked into the ELF. Missing
  ``dvp-as`` turns the corresponding option into a warning and keeps the CPU
  fallback.

Link
----

- Linker script from ``scripts/meson/ps2_linkfile.py`` (release variant uses
  exception-safe copy when ``--gc-sections`` is active).
- ``-flto=1 -flto-partition=none``; release adds ``-s``,
  ``-Wl,-zmax-page-size=128`` and ``-Wl,--gc-sections``.
- ``--wrap`` for the IOP locks and services: fileIO (``fio*``), audsrv,
  ps2ip sockets, memory card (``mc*``), keyboard/mouse, module loading; with
  networking (non-remote-debug) also ``NetManRpcNetIFXmit``, ``NetManRpcIoctl``
  and ``ip4_input``. The wrappers are what ``Ps2LibcLocks`` and the IOP
  bookkeeping hook into.
- Libraries in order: ``gskit dmakit dma graph patches pad mc vux kbd mouse``,
  ``audsrv`` when sound, ``z``, then ``ps2ip netman`` (or ``ps2ips`` under
  remote debug), ``kernel`` and ``c``.

Post-link and staging
---------------------

``ps2_postlink.py`` runs after the ELF link (``ps2-postlink`` target):
validates the ELF (``ps2_validate_elf.py``), optionally strips
(``--strip`` in release), writes the linked/packaged size reports, stages the
ELF into ``<ps2_output_dir>/usb/MCBETA`` and packages the runtime IOP modules
(``audsrv``; ``ps2dev9 netman smap`` or ``ps2ips``; ``usbd ps2kbd ps2mouse``).

Game data staging is intentionally on demand because it is slow::

    ninja -C build/ps2-release ps2-data

(``ps2_stage_data.py``, with the manifest from ``ps2_resource_manifest.py``).
