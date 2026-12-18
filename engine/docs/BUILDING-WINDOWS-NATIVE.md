# Building natively on Windows (MSYS2)

This is the **native** Windows route: GCC on Windows, compiling on Windows, no
cross-compiler. It is the recommended way to work on the code day to day, and it
is the same source that the Linux cross-build (`docs/BUILDING-WINDOWS.md`) uses.

Verified: 64-bit build played natively on Windows 11 x64.

---

## 1. Install MSYS2 and the toolchain

1. Install [MSYS2](https://www.msys2.org/) (defaults are fine).
2. Open the **MSYS2 UCRT64** shell from the Start menu. (Not "MSYS2 MSYS" —
   that one produces Linux-style binaries that will not run outside MSYS2.)

```sh
pacman -Syu --noconfirm          # update; if it asks, close the window and reopen
pacman -S --needed --noconfirm \
    mingw-w64-ucrt-x86_64-gcc \
    mingw-w64-ucrt-x86_64-cmake \
    mingw-w64-ucrt-x86_64-ninja \
    mingw-w64-ucrt-x86_64-SDL2 \
    mingw-w64-ucrt-x86_64-SDL2_mixer \
    mingw-w64-ucrt-x86_64-tcl \
    git
```

Notes:

* Only the Tcl **core** is needed — do not install Tk, the game never uses it
  (`cmake/FindTclCore.cmake` deliberately ignores Tk).
* `MINGW64` instead of `UCRT64` also works (the preset reads `$MINGW_PREFIX`);
  just keep one environment consistent, do not mix DLLs between them.
* Tcl 8.6 from MSYS2 is what has been tested (`tcl86.dll`).

## 2. Build

From the same UCRT64 shell, in the repository root:

```sh
git clone <your-repo-url> tuxracer-modern
cd tuxracer-modern
./scripts/build-msys2.sh
```

That script:

1. checks `MSYSTEM` / `MINGW_PREFIX` and the three dependencies, with a
   copy-pasteable `pacman` line if something is missing;
2. configures with the `windows-msys2` preset (`CMakePresets.json`, Ninja,
   Release, `CMAKE_PREFIX_PATH=$MINGW_PREFIX`);
3. builds `TuxRacerWin.exe`;
4. stages a portable folder via `scripts/stage-windows.sh`:

```
build/windows-msys2/package/
    TuxRacerWin.exe
    SDL2.dll  SDL2_mixer.dll  tcl86.dll  libvorbis-0.dll ...
    data/     (courses, textures, models-as-Tcl, sounds, music)
    COPYING  README.txt
```

Run it directly: `build/windows-msys2/package/TuxRacerWin.exe`.
Options are saved to `package/config/options.txt`, so the folder stays portable —
zip it and hand it to anyone.

### Plain CMake instead of the script

```sh
cmake --preset windows-msys2
cmake --build --preset windows-msys2
```

### Options

| CMake option | Default | Meaning |
|---|---|---|
| `TUXRACER_MODS` | `ON` | compile the `mods/` overlay (see `docs/MODDING.md`) |
| `TUXRACER_WINDOWS_CONSOLE` | `OFF` | attach a console window so `stderr` log lines are visible |
| `TUXRACER_WARNINGS` | `ON` | `-Wall -Wextra` |

For debugging the game is much friendlier with a console:

```sh
cmake --preset windows-msys2 -DTUXRACER_WINDOWS_CONSOLE=ON
cmake --build --preset windows-msys2
```

## 3. Troubleshooting

| Symptom | Cause / fix |
|---|---|
| `CMake Error: Could NOT find SDL2 (missing: SDL2_DIR)` | you are in the wrong MSYS2 shell (e.g. MSYS instead of UCRT64), or the package is missing — `pacman -S mingw-w64-ucrt-x86_64-SDL2` |
| `Could NOT find TclCore` | `pacman -S mingw-w64-ucrt-x86_64-tcl`; if you use a non-MSYS2 Tcl, pass `-DTCL_INCLUDE_PATH=... -DTCL_LIBRARY=...` |
| exe starts and exits immediately | usually a missing DLL: run it from the staged `package/` folder, or rebuild with `TUXRACER_WINDOWS_CONSOLE=ON` and read the message |
| `undefined reference to WinMain` | you are building without `SDL2::SDL2main`; the shipped `CMakeLists.txt` adds it for `WIN32`, so make sure `CMAKE_SYSTEM_NAME` is Windows (native MSYS2 does this) |
| Game runs but there is no sound | check the log; the game only warns and continues if SDL_mixer cannot open a device |

## 4. What is Windows-specific in the tree

| Place | Why |
|---|---|
| `src/tuxracer.h` | platform detection: `_WIN32` → `WIN32` + `windows.h`, MinGW-flavoured POSIX headers |
| `CMakeLists.txt` (`elseif(WIN32)`) | `SDL2::SDL2main`, GUI subsystem, GLU |
| `src/file_util.c`, `src/game_config.c`, `src/os_util.c`, `src/tcl_util.c` | pre-existing Win32 code paths (`FindFirstFile`, `config/options.txt`, `GetVersionEx`, Tcl std channels) that are now actually compiled again |
| `cmake/toolchain-mingw64.cmake` | only used by the Linux cross-build, not by this native route |
