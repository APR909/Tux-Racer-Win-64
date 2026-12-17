# Modifications log

Every deviation from upstream **tuxracer-modern v0.1.9** (`ed6e71a`), newest
last. Keep this file updated when touching code: it is the "what are we
modifying" ledger. Format: date, area, files, why.

Upstream files are only modified where a platform fix or a hook is unavoidable;
everything else lives in `mods/`.

---

## 2026-12-17 — Windows support (platform)

| Files | Change | Why |
|---|---|---|
| `src/tuxracer.h` | Added `COMPILER_IS_MINGW` platform case. `_WIN32` now defines `WIN32`, includes `windows.h` (`WIN32_LEAN_AND_MEAN`, `NOMINMAX`) and includes only the POSIX headers MinGW actually ships (`unistd.h`, `dirent.h`, `sys/time.h`) — not `pwd.h`/`sys/utsname.h`. | The header treated every non-MSVC compiler as "Unix", so MinGW builds failed on `pwd.h` and never compiled the existing Win32 code paths. |
| `CMakeLists.txt` | On `WIN32`: link `SDL2::SDL2main`, set `WIN32_EXECUTABLE`; new option `TUXRACER_WINDOWS_CONSOLE`. | Without `SDL2main` the link fails with `undefined symbol: WinMain`. |
| `src/phys_sim.c` | `unclamped_nml_f` is zero-initialised in `calc_net_force`. | Real bug found by the Windows compiler: when Tux was not touching the surface, `plyr->normal_force` was filled from an uninitialised vector. |
| `src/os_util.c` | Windows version/build `DWORD`s printed with `%lu` (+ casts) instead of `%d`. | `DWORD` is `unsigned long`; `%d` is undefined behaviour, and clang warned on Win64. |
| `cmake/toolchain-mingw64.cmake`, `scripts/build-windows.sh` (new) | Linux → Windows cross-build with llvm-mingw. | Lets the project be built and smoke-tested without a Windows machine. |
| `docs/BUILDING-WINDOWS.md` (new) | Cross-build documentation. | — |

Behavioural effect: none on macOS/Linux; on Windows the original (2001) Win32
code paths are used again — `FindFirstFile`-based file/dir handling,
`config\options.txt` next to the executable, `GetVersionEx` for the diagnostic
log, Tcl std channels to the Win32 console.

## 2026-12-17 — Build system consolidation

| Files | Change | Why |
|---|---|---|
| `cmake/FindTclCore.cmake` (new) | Finds `tcl.h` + the Tcl library and exposes `TuxRacer::TclCore`; no Tk required. | CMake's `FindTCL` demands Tk too, which fails on MSYS2 and in cross-builds; the game never uses Tk. |
| `CMakeLists.txt` | Uses `find_package(TclCore)` instead of `find_package(TCL)`; includes `cmake/` in `CMAKE_MODULE_PATH`. | Same. |
| `cmake/toolchain-mingw64.cmake` | Tk hint hack removed; only `TCL_INCLUDE_PATH`/`TCL_LIBRARY` are hinted. | No longer needed. |
| `CMakePresets.json` (new) | Presets: `windows-msys2` (native MinGW from an MSYS2 shell), `linux-native`, `windows-cross`. | One documented entry point per platform. |
| `scripts/stage-windows.sh` (new) | Shared staging: exe + `data/` + transitive DLL closure → portable folder. | Used by both the native and the cross build. |
| `scripts/build-msys2.sh` (new) | Native Windows build from MSYS2, with dependency checks and `pacman` hints. | The "native, not cross-compiled" route. |
| `scripts/build-windows.sh` | Now calls `stage-windows.sh`; default output moved to `build/windows-cross`. | De-duplication. |
| `docs/BUILDING-WINDOWS-NATIVE.md`, `docs/CODE-MAP.md` (new) | Native build docs; map of `src/` for "where do I change X". | — |

## 2026-12-17 — Mod overlay

| Files | Change | Why |
|---|---|---|
| `mods/tuxracer_mod.h`, `mods/mods.c`, `mods/example_mod.c` (new) | Mod registry with `init`/`shutdown`/`frame`/`mode_changed` callbacks, `tux_mod_list` Tcl command, self-registration via `TUXRACER_REGISTER_MOD()`, and a working example mod. | Gives us a place for our own code that is separate from upstream `src/`. |
| `src/main.c` | 3 hook lines (`[MOD HOOK]`): include, `tuxracer_mods_init( g_game.tcl_interp )` before the first mode, `tuxracer_mods_shutdown()` in `cleanup()`. | Overlay needs lifecycle callbacks. |
| `src/loop.c` | 3 hook lines (`[MOD HOOK]`): include, `tuxracer_mods_frame( g_game.time_step )` per frame, `tuxracer_mods_mode_changed( g_game.mode )` on mode switch. | Per-frame and mode-change callbacks. |
| `CMakeLists.txt` | New option `TUXRACER_MODS` (default `ON`); `mods/*.c` globbed into the target; `mods/mods.c` always compiled so the hooks link. | Adding a mod must not require touching the build. |
| `docs/MODDING.md` (new) | How the overlay works, hook points, writing mods, `TUXRACER_MODS=OFF`. | — |

Hook sites are greppable:

```sh
grep -rn "\[MOD HOOK\]" src/     # 6 hits, 2 files, all one-liners
```

## Upstream files touched — summary

```
src/tuxracer.h     platform detection (MinGW)
src/main.c         3 hooks
src/loop.c         3 hooks
src/phys_sim.c     uninitialised-read fix
src/os_util.c      printf format fix
CMakeLists.txt     Tcl core, mods, Windows link/subsystem
```

Nothing else in `src/` or `data/` has been modified.
