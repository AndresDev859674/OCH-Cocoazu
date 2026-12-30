# Port of external/SDL_net/CMakeLists.txt for the configuration this project
# uses: a static SDL2_net (BUILD_SHARED_LIBS=OFF, SDL2NET_SAMPLES=OFF) linked
# against the SDL2 static target from ../SDL2/meson.build.
#
# SDL_net is fetched at configure time (scripts/meson/fetch_deps.py), so this
# file is copied into its checkout as external/SDL_net/meson.build.
sdl2net_args = [
  '-DBUILD_SDL',
  '-DSDL_BUILD_MAJOR_VERSION=2',
  '-DSDL_BUILD_MINOR_VERSION=5',
  '-DSDL_BUILD_MICRO_VERSION=0',
]
sdl2net_deps = [sdl2_dep]
if host_machine.system() == 'windows'
  sdl2net_args += '-D_WINSOCK_DEPRECATED_NO_WARNINGS'
  sdl2net_deps += [cc.find_library('ws2_32'), cc.find_library('iphlpapi')]
  if cpp.get_id() == 'msvc'
    sdl2net_args += ['/W3', '/wd4244']
  endif
endif

sdl2_net_static = static_library('SDL2_net',
  'src/SDLnet.c',
  'src/SDLnetselect.c',
  'src/SDLnetTCP.c',
  'src/SDLnetUDP.c',
  c_args: sdl2net_args,
  include_directories: include_directories('include', 'src'),
  dependencies: sdl2net_deps,
  pic: true,
)

sdl2_net_dep = declare_dependency(
  include_directories: include_directories('include'),
  link_with: sdl2_net_static,
  dependencies: sdl2net_deps,
)
