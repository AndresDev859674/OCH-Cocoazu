Getting started
===============

This document covers the toolchains, the configuration step, the build
scripts and the runtime layout needed to build and run each target.

Host requirements
-----------------

Common
~~~~~~

- A C++17 compiler. Desktop builds are tested with ``clang``/``clang++``;
  ``gcc`` also works, and the consoles use their SDK compilers
  (``ee-gcc``/``ee-g++`` for PS2, ``powerpc-eabi-gcc``/``g++`` for Wii,
  MSVC/clang-cl for Xbox).
- Meson ``>= 1.3.0`` and Ninja.
- Python 3. The build helpers under ``scripts/meson/`` and the entry scripts
  under ``build_scripts/`` are Python.

Desktop (Linux)
~~~~~~~~~~~~~~~

The only vendored windowing/audio dependency is SDL2 (see
``external/SDL2``), but it is configured against the system libraries it can
find: X11 or Wayland, ``xkbcommon``, ALSA and PulseAudio, plus OpenGL. A
typical Debian/Ubuntu set is::

    sudo apt install build-essential ninja-build python3 \
        libgl1-mesa-dev libx11-dev libxext-dev libxrandr-dev libxi-dev \
        libxcursor-dev libxinerama-dev libxfixes-dev libxss-dev \
        libxkbcommon-dev libasound2-dev libpulse-dev wayland-protocols \
        libwayland-dev

glad, zlib, mbedtls and SDL_net are vendored and built from ``external/``.

PlayStation 2
~~~~~~~~~~~~~

PS2SDK installed at ``$PS2DEV`` (or ``/usr/local/ps2dev``), with
``ee-gcc``/``ee-g++`` on the path. The option ``-Dps2dev_root=`` overrides the
location.

Nintendo Wii
~~~~~~~~~~~~

devkitPPC and libogc (``powerpc-eabi-*`` toolchain, ``$DEVKITPRO``).

Original Xbox
~~~~~~~~~~~~~

The Xbox Development Kit (XDK 5849) plus a MASM assembler path that works on
the host: ``llvm-ml``, ``uasm`` or ``jwasm``, natively or under Wine. The XDK
root is passed with ``-Dxbox_xdk_root=`` or ``$XBOX_XDK_ROOT``. See
``scripts/meson/gen_cross.py`` and ``docs/XBOX_PORT.md``.

Quick start: desktop
--------------------

Through the entry scripts::

    python3 build_scripts/build_linux.py         # release, build/linux-release
    python3 build_scripts/build_linux_debug.py   # debug
    python3 build_scripts/build_macos.py         # macOS

Or manually::

    CC=clang CXX=clang++ meson setup build -Dplatform=pc --buildtype=release
    ninja -C build

The executable is staged to ``bin/<Configuration>/OptiCraft``, where the
configuration is ``Debug``, ``Release``, ``RelWithDebInfo`` or
``MinSizeRel``, matching the Meson build type
(``scripts/meson/stage_binary.py``).

Quick start: consoles
---------------------

Every console script generates its cross file first with
``scripts/meson/gen_cross.py`` and then configures the matching build
directory::

    python3 build_scripts/build_ps2.py            # build/ps2-release
    python3 build_scripts/build_wii.py            # build/wii-release
    python3 build_scripts/build_xbox.py           # build/xbox-release
    python3 build_scripts/build_xbox_public.py    # public preset
    python3 build_scripts/build_xbox_release_exp.py  # experimental async chunk I/O
    python3 build_scripts/build_wii_bringup.py    # toolchain smoke test
    python3 build_scripts/build_xbox_bringup.py   # toolchain smoke test

The matching ``clean_*.py`` scripts remove the build directory.

Runtime data
------------

The game reads ``assets/`` (textures, sounds, language files) and
``resources/`` (audio assets, skins, extra data). Lookups are centralized in
``GameResources`` / ``PlatformResources``:

- On PC the base directory is the directory of the executable
  (``SDL_GetBasePath``), so ``assets/`` and ``resources/`` (or a packed
  ``assets.pak``) must sit next to the staged binary.
- On consoles the same names are resolved inside the platform install
  directory (``mass:/OptiCraftHeritage/`` on PS2, ``apps/OptiCraft/`` on Wii,
  the title/disc layout on Xbox), optionally from the mounted ``assets.pak``
  (``platform/storage/AssetPak``).

Key Meson options
-----------------

Options live in ``meson.options``; the lowercase names mirror the old CMake
cache variables.

- ``platform`` - ``auto``/``pc``/``ps2``/``wii``/``xbox``.
- ``mc_log_level`` - diagnostic verbosity 0-3.
- ``pc_legacy_build`` - 32-bit low-end PC renderer/profile.
- ``opticraft_native17`` - speak 1.7.10 natively (default on).
- ``opticraft_msa_client_id`` - Microsoft login client id.
- ``opticraft_discord_client_id`` - Discord Rich Presence application id.
- ``ps2_*`` - PS2 video, VU, sound, network and output options.
- ``wii_*`` - Wii video, sound, network and memory-profile options.
- ``xbox_*`` - Xbox sound, network, title, memory and async-I/O options.

Example::

    meson configure build -Dmc_log_level=2 -Dopticraft_native17=false
    ninja -C build

Tests
-----

Meson registers the unit tests that exist in the tree (``tests/``)::

    meson test -C build --print-errorlogs

A test whose source is not present in the package is skipped at configure
time, not failed.

Troubleshooting
---------------

``ninja: warning: premature end of file; recovering``
    Corrupt Ninja metadata, usually from overlapping configure/build runs.
    Remove ``build/.ninja_deps`` and ``build/.ninja_log`` and re-run
    ``meson setup --reconfigure build``.

New source file is not compiled
    The source list is computed at configure time by
    ``scripts/meson/select_sources.py`` (it walks the source trees). Re-run
    ``meson setup --reconfigure build`` after adding or removing files.

Slow rebuilds despite ccache
    Same cause: the file set is regenerated when the build file is
    regenerated. Avoid running two Ninja invocations against one build
    directory.

Unsupported host
    The desktop branch accepts Windows, Linux and the BSD/macOS family
    (``meson.build`` errors otherwise).
