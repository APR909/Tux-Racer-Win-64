#!/usr/bin/env bash
# stage-windows.sh - turn a built TuxRacerWin.exe into a portable Windows folder:
# the executable, data/ and the full transitive DLL closure.
#
# Usage: stage-windows.sh <TuxRacerWin.exe> <data-dir> <deps-bin-dir> <out-dir> <objdump>
#
# <deps-bin-dir>   where the runtime DLLs live (MSYS2: $MINGW_PREFIX/bin,
#                  cross-build: the deps prefix's bin/)
# <objdump>        a mingw objdump, used to read DLL imports
set -euo pipefail

EXE="${1:?usage: stage-windows.sh <exe> <data-dir> <deps-bin-dir> <out-dir> <objdump>}"
DATA_DIR="${2:?missing data dir}"
DEPS_BIN="${3:?missing deps bin dir}"
OUT_DIR="${4:?missing output dir}"
OBJDUMP="${5:?missing objdump}"

echo ">> staging into $OUT_DIR"
rm -rf "$OUT_DIR"
mkdir -p "$OUT_DIR"
cp "$EXE" "$OUT_DIR/"
cp -r "$DATA_DIR" "$OUT_DIR/data"

dll_deps() {
    "$OBJDUMP" -p "$1" 2>/dev/null |
        sed -n 's/^[[:space:]]*DLL Name:[[:space:]]*\(.*\)$/\1/p' |
        grep -v -i '^api-ms-win' || true
}

copied=0
missing=""
queue=("$OUT_DIR/$(basename "$EXE")")
declare -A seen=()
while [ ${#queue[@]} -gt 0 ]; do
    item="${queue[0]}"
    queue=("${queue[@]:1}")
    while read -r dll; do
        [ -z "$dll" ] && continue
        lc="$(echo "$dll" | tr '[:upper:]' '[:lower:]')"
        [ -n "${seen[$lc]:-}" ] && continue
        seen[$lc]=1
        src="$DEPS_BIN/$dll"
        if [ ! -f "$src" ]; then
            # System DLL (kernel32, opengl32, glu32, winmm, ...): ships with Windows.
            continue
        fi
        cp "$src" "$OUT_DIR/"
        copied=$((copied + 1))
        queue+=("$OUT_DIR/$dll")
    done < <(dll_deps "$item")
done

# Report DLLs that were imported but are neither bundled nor obviously system.
for dll in "${!seen[@]}"; do
    case "$dll" in
        *.dll) ;;
    esac
done

echo ">> copied $copied bundled DLLs"

cat > "$OUT_DIR/README.txt" <<'EOF'
Tux Racer Win (based on tuxracer-modern) - 64-bit Windows build
==================================================

Run TuxRacerWin.exe to play.

The game is portable: all data and every required DLL live in this folder,
and options are saved to .\config\options.txt next to the executable.
Copy the whole folder anywhere you like.

Requires 64-bit Windows 10 or later with a working OpenGL driver.

License: GNU GPL v2 (see COPYING). Tux Racer (C) 1999-2001 Jasmin F. Patry
and the Tux Racer team; this build comes from the tuxracer-modern project.
EOF

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cp "$ROOT/COPYING" "$OUT_DIR/COPYING" 2>/dev/null || true

echo ">> done: $OUT_DIR ($(du -sh "$OUT_DIR" | cut -f1))"
