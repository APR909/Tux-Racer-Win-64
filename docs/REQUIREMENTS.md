# Requirements and compatibility

## Windows Revamp (primary build)

- 64-bit Windows 10 or later on an x86-64 processor, with a working OpenGL
  driver supporting the game's legacy fixed-function rendering. Windows 11 is
  also in scope. These are intended requirements, not a guarantee for every
  graphics driver or Windows installation.
- A graphical display and keyboard or supported controller. Audio output is
  optional; sound can be disabled in the settings.
- Enough free space for both the downloaded ZIP and the extracted game. The
  current shared `data/` tree is approximately 150 MiB; the complete installed
  package and download require additional space. No measured minimum RAM,
  CPU speed or GPU model has been established.
- A writable extracted directory for `config/` settings and saves. Keep the root
  `TuxRacerWin.exe`, `runtime/` and `data/` together. The Windows Revamp package
  includes its runtime DLLs; a separate SDL or Tcl installation is not intended
  to be necessary. This does not rule out driver or system-runtime issues.

The remastered regional sky faces are 1024 × 1024. The engine scales textures
that exceed the graphics driver's maximum texture size down to that limit;
visual detail and performance depend on hardware and settings. Original course
visuals can be restored with the remaster options. The sky detail is partly
synthetic, not recovered native high-resolution imagery.

CI builds and checks the portable package but is not a Windows gameplay,
visual, audio, performance or compatibility test. The original `tuxracer.exe`
and its root DLLs are retained as a separate reference, not as the Revamp.

## Experimental Linux and macOS builds

Linux x86-64 is built on Ubuntu 24.04. Intel and Apple Silicon macOS builds are
built separately and are unsigned, not notarized, and depend on external
libraries. They are not guaranteed to run on every distribution, OS version,
architecture or library version. For installation, dependency names and source
build instructions, see [UNIX-PORTS.md](UNIX-PORTS.md).

## Building the Windows Revamp from source

The CI workflow uses Windows Server 2022 with an MSYS2 UCRT64 toolchain: GCC,
CMake, Ninja, SDL2, SDL2_mixer and Tcl. It stages the runtime DLL closure into
`runtime/` and runs automated checks. See
[the workflow](../.github/workflows/windows-source-build.yml) and
[SOURCE-COMPARISON.md](SOURCE-COMPARISON.md). Exact dependency versions are
recorded by the workflow per run and may change; source correspondence to the
original checked-in binary remains unverified.
