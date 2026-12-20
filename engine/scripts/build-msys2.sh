#!/usr/bin/env bash
# build-msys2.sh - build Tux Racer Modern natively on Windows from an
# MSYS2 shell, and stage a portable folder ready to zip.
#
# Run this from the *UCRT64* (or MINGW64) MSYS2 shell, not from a plain cmd.exe:
#
#     pacman -S --needed --noconfirm \
#         mingw-w64-ucrt-x86_64-{gcc,cmake,ninja,SDL2,SDL2_mixer,tcl,make,git}
#     ./scripts/build-msys2.sh
#
# Result: build/windows-msys2/package/ with TuxRacerWin.exe, data/ and all DLLs.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD_DIR="$ROOT/build/windows-msys2"
STAGE_DIR="$BUILD_DIR/package"

if [ -z "${MSYSTEM:-}" ]; then
    echo "error: MSYSTEM is not set - run this from an MSYS2 MINGW64/UCRT64 shell," >&2
    echo "       e.g. the 'MSYS2 UCRT64' shortcut or:  msys2_shell.cmd -ucrt64" >&2
    exit 1
fi

if [ -z "${MINGW_PREFIX:-}" ]; then
    echo "error: MINGW_PREFIX is not set - is this really an MSYS2 shell?" >&2
    exit 1
fi

echo ">> MSYS2 environment: $MSYSTEM ($MINGW_PREFIX)"

# Dependencies, with a readable message instead of a CMake error.
missing=()
for dep in SDL2 SDL2_mixer tcl; do
    ls "$MINGW_PREFIX"/include/SDL2/SDL.h >/dev/null 2>&1 || true
done
[ -f "$MINGW_PREFIX/include/SDL2/SDL.h" ]            || missing+=("mingw-w64-ucrt-x86_64-SDL2")
[ -f "$MINGW_PREFIX/include/SDL2/SDL_mixer.h" ]     || missing+=("mingw-w64-ucrt-x86_64-SDL2_mixer")
[ -f "$MINGW_PREFIX/include/tcl.h" ]                || missing+=("mingw-w64-ucrt-x86_64-tcl")
if [ ${#missing[@]} -gt 0 ]; then
    echo "error: missing dependencies. Install them with:" >&2
    echo "    pacman -S --needed --noconfirm ${missing[*]}" >&2
    exit 1
fi

cmake -S "$ROOT" -B "$BUILD_DIR" --preset windows-msys2 2>/dev/null || \
cmake -S "$ROOT" -B "$BUILD_DIR" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_PREFIX_PATH="$MINGW_PREFIX" \
    -DTCL_INCLUDE_PATH_HINTS="$MINGW_PREFIX/include" \
    -DTCL_LIBRARY_HINTS="$MINGW_PREFIX/lib"

cmake --build "$BUILD_DIR"

# objdump from the MSYS2 binutils, used to walk the DLL imports.
OBJDUMP="$MINGW_PREFIX/bin/objdump.exe"
[ -x "$OBJDUMP" ] || OBJDUMP="$(command -v objdump)"

"$ROOT/scripts/stage-windows.sh" \
    "$BUILD_DIR/TuxRacerWin.exe" \
    "$ROOT/data" \
    "$MINGW_PREFIX/bin" \
    "$STAGE_DIR" \
    "$OBJDUMP" \
    "$BUILD_DIR/launcher/TuxRacerWin.exe"

echo
echo ">> run it with:  $STAGE_DIR/TuxRacerWin.exe"
echo ">> zip it with:  cd '$BUILD_DIR' && 7z a tuxracer-windows-x64.zip package"
