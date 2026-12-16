# Installing the BennuGD64 Libretro core

For a shared build, install the `bennugd_libretro` library and its `.info` file
in your RetroArch core and core info directories. Load the core in RetroArch
and open a `.dcb` or `.dat` game.

For a static build, link `bennugd_libretro.a` into a RetroArch build for the same
platform. The WebAssembly archive targets an Emscripten build of RetroArch.

Keep each game and its assets together in a directory that RetroArch can access.
