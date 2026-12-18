#!/usr/bin/env bash
# Exercise staging with fake PE imports, including transitive DLLs and failures.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/deps" "$tmp/data"
printf exe > "$tmp/TuxRacerWin.exe"
printf data > "$tmp/data/test.txt"
printf one > "$tmp/deps/First.dll"
printf two > "$tmp/deps/second.dll"
cat > "$tmp/objdump" <<'DUMP'
#!/usr/bin/env bash
case "$(basename "$2")" in
  TuxRacerWin.exe) printf ' DLL Name: FIRST.DLL\n DLL Name: KERNEL32.dll\n';;
  FIRST.DLL) printf ' DLL Name: second.dll\n';;
  second.dll) printf ' DLL Name: api-ms-win-core-test-l1-1-0.dll\n';;
  *) exit 1;;
esac
DUMP
chmod +x "$tmp/objdump"
bash "$root/engine/scripts/stage-windows.sh" "$tmp/TuxRacerWin.exe" "$tmp/data" "$tmp/deps" "$tmp/package" "$tmp/objdump"
[ -f "$tmp/package/FIRST.DLL" ] && [ -f "$tmp/package/second.dll" ] && [ -f "$tmp/package/data/test.txt" ] && [ -f "$tmp/package/COPYING" ]
printf preserved > "$tmp/package/keep.txt"
if bash "$root/engine/scripts/stage-windows.sh" "$tmp/TuxRacerWin.exe" "$tmp/data" "$tmp/deps" "$tmp/package" "$tmp/objdump"; then echo 'Existing output accepted' >&2; exit 1; fi
[ "$(cat "$tmp/package/keep.txt")" = preserved ]
rm "$tmp/deps/second.dll"
if bash "$root/engine/scripts/stage-windows.sh" "$tmp/TuxRacerWin.exe" "$tmp/data" "$tmp/deps" "$tmp/missing" "$tmp/objdump"; then echo 'Missing dependency accepted' >&2; exit 1; fi
if bash "$root/engine/scripts/stage-windows.sh" "$tmp/TuxRacerWin.exe" "$tmp/data" "$tmp/deps" "$tmp/bad-objdump" /bin/false; then echo 'Bad objdump accepted' >&2; exit 1; fi
echo 'Windows staging dependency, error and overwrite checks passed.'
