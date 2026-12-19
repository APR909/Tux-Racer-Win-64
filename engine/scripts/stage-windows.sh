#!/usr/bin/env bash
# stage-windows.sh - turn a built TuxRacerWin.exe into a portable Windows folder:
# the executable, data/ and the full transitive DLL closure.
#
# Usage: stage-windows.sh <TuxRacerWin.exe> <data-dir> <deps-bin-dir> <out-dir> <objdump> <launcher.exe>
#
# <deps-bin-dir>   where the runtime DLLs live (MSYS2: $MINGW_PREFIX/bin,
#                  cross-build: the deps prefix's bin/)
# <objdump>        a mingw objdump, used to read DLL imports
set -euo pipefail

EXE="${1:?usage: stage-windows.sh <exe> <data-dir> <deps-bin-dir> <out-dir> <objdump> <launcher.exe>}"
DATA_DIR="${2:?missing data dir}"
DEPS_BIN="${3:?missing deps bin dir}"
OUT_DIR="${4:?missing output dir}"
OBJDUMP="${5:?missing objdump}"
LAUNCHER="${6:?missing launcher executable}"

# Never recursively remove a caller-supplied path. This also prevents including
# stale DLLs or personal state in a package assembled by an earlier build.
if [ -e "$OUT_DIR" ] || [ -L "$OUT_DIR" ]; then
    echo "error: output already exists: $OUT_DIR (choose a fresh directory)" >&2
    exit 1
fi
[ -f "$EXE" ] && [ -f "$LAUNCHER" ] && [ -d "$DATA_DIR" ] && [ -d "$DEPS_BIN" ] || {
    echo "error: missing executable, data directory, or dependency directory" >&2; exit 1;
}
echo ">> staging into $OUT_DIR"
mkdir -p "$OUT_DIR/runtime"
cp "$LAUNCHER" "$OUT_DIR/TuxRacerWin.exe"
cp "$EXE" "$OUT_DIR/runtime/TuxRacerWin.exe"
cp -r "$DATA_DIR" "$OUT_DIR/data"

# Windows 10+ system imports need not be bundled. Everything else must be
# present in the dependency directory, including transitive imports. This
# checks ordinary PE imports, not DLLs loaded dynamically at runtime.
is_windows_system_dll() {
    case "$1" in
        api-ms-win-*.dll|ext-ms-win-*.dll|kernel32.dll|kernelbase.dll|ntdll.dll|netapi32.dll|netutils.dll|samlib.dll|wintrust.dll|cryptbase.dll|sspicli.dll|uxtheme.dll|propsys.dll|mmdevapi.dll|dxgi.dll|d3d11.dll|d3d9.dll|dsound.dll|dinput8.dll|dbghelp.dll|wtsapi32.dll|oleacc.dll|msimg32.dll|user32.dll|gdi32.dll|gdi32full.dll|win32u.dll|advapi32.dll|ole32.dll|oleaut32.dll|combase.dll|shell32.dll|shlwapi.dll|shcore.dll|comdlg32.dll|comctl32.dll|rpcrt4.dll|secur32.dll|crypt32.dll|bcrypt.dll|bcryptprimitives.dll|ncrypt.dll|userenv.dll|ws2_32.dll|wsock32.dll|iphlpapi.dll|dnsapi.dll|winhttp.dll|wininet.dll|wldap32.dll|normaliz.dll|version.dll|winmm.dll|winspool.drv|imm32.dll|dwmapi.dll|setupapi.dll|cfgmgr32.dll|hid.dll|psapi.dll|avrt.dll|powrprof.dll|opengl32.dll|glu32.dll|msvcrt.dll|ucrtbase.dll|msvcp_win.dll) return 0 ;;
        *) return 1 ;;
    esac
}

copied=0
queue=("$OUT_DIR/TuxRacerWin.exe" "$OUT_DIR/runtime/TuxRacerWin.exe")
declare -A seen=()
while [ ${#queue[@]} -gt 0 ]; do
    item="${queue[0]}"
    queue=("${queue[@]:1}")
    if ! imports=$("$OBJDUMP" -p "$item" 2>&1); then
        echo "error: cannot inspect imports of $item: $imports" >&2
        exit 1
    fi
    dlls=$(printf '%s\n' "$imports" | sed -n 's/^[[:space:]]*DLL Name:[[:space:]]*\([^[:space:]]*\).*$/\1/p')
    while IFS= read -r dll; do
        [ -z "$dll" ] && continue
        lc="$(printf '%s' "$dll" | tr '[:upper:]' '[:lower:]')"
        [ -n "${seen[$lc]:-}" ] && continue
        seen[$lc]=1
        if [ "$item" = "$OUT_DIR/TuxRacerWin.exe" ]; then
            if is_windows_system_dll "$lc"; then continue; fi
            echo "error: launcher requires a non-system DLL: $dll" >&2
            exit 1
        fi
        src="$DEPS_BIN/$dll"
        if [ ! -f "$src" ]; then
            # PE imports are case-insensitive even on a cross-build host.
            src=$(find "$DEPS_BIN" -maxdepth 1 -type f -iname "$dll" -print -quit)
        fi
        if [ -z "$src" ] || [ ! -f "$src" ]; then
            if is_windows_system_dll "$lc"; then continue; fi
            echo "error: missing non-system import $dll required by $item" >&2
            exit 1
        fi
        cp "$src" "$OUT_DIR/runtime/$dll"
        copied=$((copied + 1))
        queue+=("$OUT_DIR/runtime/$dll")
    done <<< "$dlls"
done

echo ">> copied $copied bundled DLLs"

cat > "$OUT_DIR/README.txt" <<'EOF'
Tux Racer Win (based on tuxracer-modern) - 64-bit Windows build
==================================================

Run TuxRacerWin.exe to play.

The launcher is in this folder. The game executable and its DLLs are in
runtime/; keep this folder and data/ next to the launcher. Options and
player saves are stored in config/ next to the launcher. Windows system
components are still required.
Copy the whole folder anywhere you like.

Requires 64-bit Windows 10 or later with a working OpenGL driver.

License: GNU GPL v2 (see COPYING). Tux Racer (C) 1999-2001 Jasmin F. Patry
and the Tux Racer team; this build comes from the tuxracer-modern project.
EOF

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cp "$ROOT/COPYING" "$OUT_DIR/COPYING" 2>/dev/null || true

echo ">> done: $OUT_DIR ($(du -sh "$OUT_DIR" | cut -f1))"
