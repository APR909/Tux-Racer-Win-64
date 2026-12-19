# Linux and macOS builds (system dependencies)

These are native builds of the same Revamp source and game data as Windows.
They are **not self-contained**: install the dependencies below before launch.
The builds and artifacts are produced by the [Linux and macOS workflow](../.github/workflows/unix-source-build.yml). Download the artifact matching your CPU architecture. GitHub artifacts may expire.

## Linux x86-64

The CI binary is built on Ubuntu 24.04 and targets compatible x86-64 Linux
systems, not every distribution or older version. Install SDL2, SDL2_mixer with
OGG support, Tcl 8.6, OpenGL and GLU; on Ubuntu 24.04:

```sh
sudo apt install libsdl2-2.0-0 libsdl2-mixer-2.0-0 libtcl8.6 libgl1 libglu1-mesa
```

Extract the artifact once, then in its folder restore executable permissions
(GitHub artifact ZIPs do not preserve Unix modes) and launch:

```sh
chmod +x Play-TuxRacer tuxracer
./Play-TuxRacer
```

A graphical desktop and a working OpenGL driver are required.

## macOS

Select the Intel or Apple Silicon artifact. The unsigned application requires dependencies installed for the same CPU
architecture. For Apple Silicon, install Homebrew and run:

```sh
brew install sdl2 sdl2_mixer tcl-tk@8
```

For Intel, install [MacPorts](https://www.macports.org/install.php) and run:

```sh
sudo port install libsdl2 libsdl2_mixer tcl
```

Library versions can change: the CI-built app may require the same
library versions used by its build. If macOS cannot find a library, build the
app locally following the steps below. After extracting, restore permissions:

```sh
chmod +x 'Tux Racer Revamp.app/Contents/MacOS/'{TuxRacer,tuxracer-game}
open 'Tux Racer Revamp.app'
```

The app is unsigned and not notarized; macOS Gatekeeper may block it. Review
Apple's instructions for opening an app from an unidentified developer; do not
run software you do not trust. No claim of notarization or universal binary is
made. A working macOS OpenGL implementation is required.

## Build from source

Install CMake 3.24+, Ninja, a C/C++ compiler, SDL2, SDL2_mixer, Tcl 8.6,
OpenGL and GLU development files. On Ubuntu install `libsdl2-dev`,
`libsdl2-mixer-dev`, `tcl-dev`, `libgl1-mesa-dev`, `libglu1-mesa-dev`,
`cmake` and `ninja-build`. On Apple Silicon macOS install `cmake ninja sdl2
sdl2_mixer tcl-tk@8` via Homebrew and Xcode command-line tools. On Intel macOS,
install `cmake ninja libsdl2 libsdl2_mixer tcl` via MacPorts.

```sh
# On Apple Silicon macOS only:
export CMAKE_PREFIX_PATH="$(brew --prefix tcl-tk@8):$(brew --prefix)"
# On Intel macOS instead: export CMAKE_PREFIX_PATH=/opt/local
cmake -S engine -B engine/build/native -G Ninja -DCMAKE_BUILD_TYPE=Release -DTUXRACER_MODS=OFF
cmake --build engine/build/native --parallel
# Choose linux or macos. The destination must not exist.
bash engine/scripts/stage-unix.sh linux engine/build/native/tuxracer data package
```

Use `macos` in the last command to stage an app on macOS. Start the Linux game
with `package/Play-TuxRacer`, or open `package/Tux Racer Revamp.app` on macOS.
The launcher sets the working directory so it also works when started elsewhere.
Settings and saves use `~/.tuxracer/` on both platforms, not Windows `config/`.
Back up that directory before testing. The Linux/macOS builds have not been
validated for gameplay, graphics, sound, or all graphics drivers by CI.
