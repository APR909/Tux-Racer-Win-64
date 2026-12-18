#!/usr/bin/env bash
# Stage a native system-dependency build. Existing destination is never removed.
set -euo pipefail
if [ "$#" -ne 4 ]; then
  echo "Usage: $0 linux|macos GAME DATA NEW_DESTINATION" >&2; exit 2
fi
platform=$1; game=$2; data=$3; dest=$4
[ -f "$game" ] && [ -f "$data/tuxracer_init.tcl" ] || { echo 'Game or data missing' >&2; exit 1; }
[ ! -e "$dest" ] || { echo "Destination already exists: $dest" >&2; exit 1; }
root=$(cd "$(dirname "$0")/.." && pwd -P)
case "$platform" in
  linux)
    mkdir -p "$dest"
    cp "$game" "$dest/tuxracer"
    cp "$root/unix/tuxracer-launch" "$dest/Play-TuxRacer"
    cp -R "$data" "$dest/data"
    chmod 755 "$dest/tuxracer" "$dest/Play-TuxRacer"
    ;;
  macos)
    app="$dest/Tux Racer Revamp.app/Contents"
    mkdir -p "$app/MacOS" "$app/Resources"
    cp "$game" "$app/MacOS/tuxracer-game"
    cp "$root/unix/macos-launch" "$app/MacOS/TuxRacer"
    cp "$root/unix/Info.plist" "$app/Info.plist"
    cp -R "$data" "$app/Resources/data"
    chmod 755 "$app/MacOS/tuxracer-game" "$app/MacOS/TuxRacer"
    ;;
  *) echo "Unknown platform: $platform" >&2; exit 2 ;;
esac
