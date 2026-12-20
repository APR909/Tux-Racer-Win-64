#!/usr/bin/env bash
# Cross-compile tuxracer-modern for 64-bit Windows from Linux and stage a
# runnable folder (exe + data/ + every DLL it needs).
#
# For a *native* Windows build, use scripts/build-msys2.sh from an MSYS2 shell
# instead (see docs/BUILDING-WINDOWS-NATIVE.md).
#
# Requirements (see docs/BUILDING-WINDOWS.md):
#   * llvm-mingw toolchain  -> TUXRACER_MINGW_TOOLCHAIN
#         e.g. llvm-mingw-<ver>-ucrt-ubuntu-22.04-x86_64
#   * Windows SDL2, SDL2_mixer, Tcl (headers + DLL import libs + DLLs)
#         -> TUXRACER_MINGW_DEPS   (MSYS2 clang64 / ucrt64 prefix layout)
#
# Usage:  ./scripts/build-windows.sh [build-dir]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="${1:-$ROOT/build/windows-cross}"
STAGE_DIR="$BUILD_DIR/package"

: "${TUXRACER_MINGW_TOOLCHAIN:?set TUXRACER_MINGW_TOOLCHAIN to the llvm-mingw root}"
: "${TUXRACER_MINGW_DEPS:?set TUXRACER_MINGW_DEPS to the Windows deps prefix}"

TRIPLET=x86_64-w64-mingw32
export PATH="$TUXRACER_MINGW_TOOLCHAIN/bin:$PATH"

cmake -S "$ROOT" -B "$BUILD_DIR" \
    -DCMAKE_TOOLCHAIN_FILE="$ROOT/cmake/toolchain-mingw64.cmake" \
    -DCMAKE_BUILD_TYPE=Release
cmake --build "$BUILD_DIR" -j"$(nproc)"

"$ROOT/scripts/stage-windows.sh" \
    "$BUILD_DIR/TuxRacerWin.exe" \
    "$BUILD_DIR/data" \
    "$TUXRACER_MINGW_DEPS/bin" \
    "$STAGE_DIR" \
    "$TUXRACER_MINGW_TOOLCHAIN/bin/${TRIPLET}-objdump" \
    "$BUILD_DIR/launcher/TuxRacerWin.exe"
