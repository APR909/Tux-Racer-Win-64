# Building Tux Racer Modern for Windows

Status: **64-bit Windows cross-build and package staging verified.** The current
revision has not been launched or played in this environment; Windows and Wine
runtime checks remain outstanding. The native Windows and Wine reports in the
historical section below refer to earlier builds and do not verify this revision.

The game is a plain Win32/OpenGL (Win32 + GLU) program, so no MSVC-specific code
is needed. Windows-specific port fixes are summarized in [Port changes](#port-changes).

---

## 1. Get a Windows toolchain

Any MinGW-w64 based compiler works. The verified setup is
[llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (clang + lld + mingw-w64
UCRT headers and import libraries, self-contained and relocatable):

```sh
# Linux x86-64 host; use the msvcrt/ucrt .zip for a Windows host
curl -LO https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64.tar.xz
tar xf llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64.tar.xz
export TUXRACER_MINGW_TOOLCHAIN=$PWD/llvm-mingw-20261215-ucrt-ubuntu-22.04-x86_64
```

## 2. Get the Windows dependencies

The build needs Windows builds (headers, DLL import libraries **and** DLLs) of:

| Dependency  | Notes |
|-------------|-------|
| SDL2        | version 2.x |
| SDL2_mixer  | any 2.x with OGG/Vorbis enabled for the original music |
| Tcl         | 8.6 (`tcl86.dll` + `libtcl86.dll.a`); Tcl *core* only, no Tk needed |
| OpenGL, GLU | provided by the toolchain (`-lopengl32 -lglu32`, i.e. the system `opengl32.dll` / `GLU32.dll`) |

The simplest source of these binaries is the MSYS2 package repository; download
the `mingw-w64-clang-x86_64-*` packages (`SDL2`, `SDL2_mixer`, `tcl`, plus their
dependencies) from <https://repo.msys2.org/mingw/clang64/> and extract them into
one prefix — the packages already use the `clang64/{bin,include,lib}` layout:

```sh
mkdir -p deps && cd deps
for pkg in SDL2 SDL2_mixer tcl; do
  # (resolve dependencies too — e.g. libvorbis, libogg, libFLAC, mpg123, opusfile, libxmp)
  ...
done
# result:  deps/clang64/{bin,include,lib}
export TUXRACER_MINGW_DEPS=$PWD/clang64
```

Building SDL2/SDL2_mixer from source with the same toolchain works as well; if
you only need the original game's audio you can configure SDL2_mixer with just
`-DSDL2MIXER_VORBIS=ON` to keep the DLL set small.

## 3. Build and stage a runnable folder

```sh
export TUXRACER_MINGW_TOOLCHAIN=/path/to/llvm-mingw
export TUXRACER_MINGW_DEPS=/path/to/deps/clang64

./scripts/build-windows.sh            # -> build-windows/package/
```

The script configures CMake with `cmake/toolchain-mingw64.cmake`, builds
`TuxRacerWin.exe`, then copies the executable, the whole `data/` tree and the
transitive closure of the DLL imports into `build-windows/package/`, which is a
self-contained, portable game folder:

```
package/
  TuxRacerWin.exe
  SDL2.dll  SDL2_mixer.dll  tcl86.dll  libvorbis-0.dll  ...
  data/            (courses, textures, sounds, music, Tcl scripts)
  config/          (created on first save: options.txt)
  COPYING  README.txt
```

Zip that folder to distribute it. `Requires 64-bit Windows 10+` and a working
OpenGL driver; no installer, no registry use.

### Build options

| CMake option | Default | Meaning |
|---|---|---|
| `TUXRACER_WINDOWS_CONSOLE` | `OFF` | `ON` keeps a console window attached (useful for debugging output) |
| `TUXRACER_WARNINGS` | `ON` | normal `-Wall -Wextra` warning set |

The executable is built as a Windows GUI-subsystem binary (`WIN32_EXECUTABLE`),
linked against `SDL2::SDL2main` so SDL supplies `WinMain`.

## Port changes

1. **`src/tuxracer.h` – platform detection.** The original header classified
   every non-MSVC/MetroWerks compiler as "Unix compatible", which made MinGW
   builds `#include <pwd.h>` and `<sys/utsname.h>` (neither exists in
   MinGW-w64) and skip `WIN32` handling entirely. A `COMPILER_IS_MINGW` case was
   added: `_WIN32` now defines `WIN32`, includes `windows.h` (with
   `WIN32_LEAN_AND_MEAN` / `NOMINMAX`), and pulls only the POSIX-ish headers
   MinGW actually ships (`unistd.h`, `dirent.h`, `sys/time.h`). All the existing
   Win32 code paths in `file_util.c`, `game_config.c`, `os_util.c` and
   `tcl_util.c` are therefore used again on Windows.
2. **`CMakeLists.txt`** – link `SDL2::SDL2main` and set the GUI subsystem on
   Windows; otherwise the link fails with `undefined symbol: WinMain`.

Two pre-existing defects were also fixed because they are real bugs the Windows
compiler reported:

3. **`src/phys_sim.c`** – `unclamped_nml_f` was read (`plyr->normal_force`) even
   when Tux was not touching the surface, i.e. an uninitialized read. It is now
   zero-initialized, so the "no contact" case yields a zero normal force.
4. **`src/os_util.c`** – `DWORD` values (Windows version/build numbers) were
   printed with `%d`; they are now printed with `%lu` and cast to
   `unsigned long`.
5. **`src/main.c`** – Windows data-directory discovery now recognizes `\` in
   `argv[0]` as a path separator. This lets a direct launch find data beside the
   executable when the working directory differs. The portable launcher instead
   starts the game from the package root, where `data/` is located.

## Runtime notes

* Options are written to `config/options.txt` relative to the working directory.
  The portable launcher uses the package root as the game's working directory,
  so settings and saves stay beside the launcher.
* Windows defaults `data_dir` to `.`. Startup probes `data/` in the working
  directory and beside `argv[0]`; in the portable package the launcher's working
  directory makes the root-level `data/` discoverable.
* The current package's menu, rendering, audio and gameplay behavior still need
  an interactive Windows smoke test. See `docs/TESTING.md`; historical upstream
  reports below are not evidence for this revision.

## Historical upstream verification

The following records checks from the upstream source archive before the
Tux Racer Win rename and later remaster changes. They do not verify the current
build; retest it on Windows.

| Check | Result |
|---|---|
| Clean cross-build from scratch | ✅ no errors, no Windows-specific warnings left |
| Previous `tuxracer.exe` loads, DLL closure complete | ✅ (also with only the files in `package/`) |
| Tcl interpreter + course/event data loading | ✅ menus, event/cup select, course previews |
| Race runs (physics, terrain, sky, HUD, Tux, herring, snow) | ✅ `docs/images/windows-race.png` |
| Portable config save on exit | ✅ `config/options.txt` created next to the exe |
| Audio | ✅ on Windows 11; ⚠️ warning only in the Wine test environment (no sound device) |
| **Played natively on Windows 11 x64** | ✅ confirmed working (no Wine) |
