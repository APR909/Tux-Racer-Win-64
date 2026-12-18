# Windows source-build comparison

The code under `engine/` was copied from the source archive provided by the
project owner. Archive SHA-256:
`ceb09c0ad18a1a18837881a949b8e7710056a4b2ad8ebcd76853f1307588ce5c`.

The ZIP itself and its duplicate data assets are not checked into this
repository. `engine/` contains the source, CMake files, selected build scripts,
license files, and relevant original build and modification notes. The build
uses this repository's `data/` tree, including its course metadata fixes. This
is not an exact recreation of the archive's complete data tree.

The source says it is based on tuxracer-modern 0.1.9 (upstream `ed6e71a`).
The exact revision used for the bundled executable is unverified. In particular,
the supplied source includes a mod registry whose characteristic strings and
symbols are not found in the original executable. Compiling with mods disabled
disables example mods, not the registry, and does not make these sources an
exact match.

## Build and comparison workflow

`.github/workflows/windows-source-build.yml` builds a **comparison candidate**
on `windows-2022` using MSYS2 UCRT64, the supplied CMake files, and
`TUXRACER_MODS=OFF`. GCC is passed `-Wno-error=incompatible-pointer-types`
to allow the legacy Tcl callback code to compile with current GCC while retaining
warnings; these warnings require future source fixes. It copies current game data into a temporary build input,
stages a separate package and uploads `windows-source-comparison` as a GitHub
Actions artifact. It never replaces the checked-in original executable.
The artifact includes:

- the candidate executable and staged runtime files;
- SHA-256, size and PE architecture comparison with the original;
- original and candidate direct DLL import lists;
- the repository commit, compiler, CMake and installed MSYS2 package versions.

The import lists are evidence for comparison, not proof that every transitive or
dynamically loaded DLL is present. The staging script is supplied source; it
does not fail for every missing dependency. The artifact is **not a tested
release**. Check its licensing before distributing it.

For manual comparison, download the artifact from the workflow run and extract
its package to a **new writable folder**. Keep it separate from the original
installation and back up saves. On Windows 11, test startup, menus, audio,
courses and settings/saves using `docs/TESTING.md`, and compare behavior with
the known-working original. A GUI session and manual testing are needed; the CI
workflow does not launch or play the game.

## Reproducibility limitations

This is a repeatable build procedure and evidence collection, **not yet a
bit-for-bit reproducible build**. MSYS2 packages and GitHub-hosted runner images
are not pinned to immutable versions; the build is native GCC, whereas the
original appears to have used llvm-mingw. The exact original source and build
flags are unknown. Different hashes are expected and alone do not prove a
functional difference. To achieve stronger reproducibility, archive/pin the
exact original toolchain and dependencies, confirm the source revision and
flags, control timestamps/build paths, and compare two clean builds with the
same inputs. Do not treat an identical or different hash as a gameplay test.

## Windows application identity

The source-build package uses `TuxRacerWin.exe`, a window title beginning
`Tux Racer Win`, and Windows version resources identifying its product and file
description as `Tux Racer Win`. This gives operating-system tools and graphics
software distinct metadata from the bundled original `tuxracer.exe`, which is
not renamed or modified. The build scripts, staged README, comparison workflow,
and Windows metadata check all use the source-build filename.

NVIDIA controls application detection, supported-game databases and driver
profile names. Neither the executable name nor Windows metadata guarantees that
NVIDIA App will detect this game or display that name, or provide game-specific
optimizations. After extracting a fresh package, launch `TuxRacerWin.exe`, then
try a games rescan or manually select that executable if the installed NVIDIA
software offers it. Old cached entries and existing application profiles may
need user attention. Renaming can also cause existing per-executable driver
settings or shortcuts to stop applying; do not remove the original installation.
This identification needs testing on a real NVIDIA-equipped Windows system.
