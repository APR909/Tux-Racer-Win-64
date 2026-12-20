#!/usr/bin/env python3
"""Create faithful, loudness-matched Vorbis masters of the five original themes.

The Joseph Toscano .it files and their rendered WAVs are never modified. The
new OGG masters add headroom, a subtle low/presence lift, and context-aware
loudness matching; the game falls back to the original WAV and then .it file.
Requires FFmpeg built with libvorbis (or imageio-ffmpeg installed for its
portable FFmpeg binary). Pass ``--check`` to validate existing output files.
"""
from __future__ import annotations

import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
MUSIC = ROOT / "data" / "music"
# Keep the contextual mix intentional: options remains softer than races, while
# both original race themes line up with the newer race loops.
TRACKS = {
    "start1-jt": -17.5,
    "options1-jt": -20.5,
    "race1-jt": -15.5,
    "race2-jt": -15.5,
    "wonrace1-jt": -16.5,
}
TRUE_PEAK_DBTP = -2.0
VORBIS_QUALITY = "7"


def find_ffmpeg() -> str:
    override = os.environ.get("FFMPEG")
    executable = override or shutil.which("ffmpeg")
    if executable:
        return executable
    try:
        import imageio_ffmpeg  # type: ignore[import-not-found]
    except ImportError as exc:
        raise RuntimeError(
            "FFmpeg was not found; install FFmpeg with libvorbis or imageio-ffmpeg"
        ) from exc
    return imageio_ffmpeg.get_ffmpeg_exe()


def run(command: list[str]) -> subprocess.CompletedProcess[str]:
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        detail = result.stderr.strip()[-4000:]
        raise RuntimeError(f"FFmpeg failed ({result.returncode}):\n{detail}")
    return result


def measured_stats(ffmpeg: str, source: Path, target_lufs: float) -> dict[str, str]:
    # Leave 6 dB of internal headroom before EQ so the filters cannot clip on
    # the near-full-scale samples in the rendered tracker WAVs. The second pass
    # compensates this pre-gain and applies linear loudness normalization.
    pre_eq = (
        "volume=-6dB,"
        "highpass=f=28:p=2,"
        "equalizer=f=140:t=q:w=0.65:g=0.7,"
        "equalizer=f=5200:t=q:w=0.8:g=0.8"
    )
    analysis = run([
        ffmpeg, "-hide_banner", "-nostats", "-i", str(source),
        "-af",
        f"{pre_eq},loudnorm=I={target_lufs}:TP={TRUE_PEAK_DBTP}:"
        "LRA=18:print_format=json",
        "-f", "null", "-",
    ])
    blocks = re.findall(r'\{\s*"input_i".*?\}', analysis.stderr, re.DOTALL)
    if not blocks:
        raise RuntimeError(f"FFmpeg did not return loudness measurements for {source.name}")
    stats = json.loads(blocks[-1])
    required = ("input_i", "input_tp", "input_lra", "input_thresh", "target_offset")
    if any(stats.get(key) in (None, "-inf", "inf", "nan") for key in required):
        raise RuntimeError(f"Invalid loudness measurements for {source.name}: {stats}")
    stats["pre_eq"] = pre_eq
    return stats


def render(ffmpeg: str, basename: str, target_lufs: float) -> Path:
    source = MUSIC / f"{basename}.wav"
    if not source.is_file():
        raise FileNotFoundError(f"Missing source render: {source}")
    stats = measured_stats(ffmpeg, source, target_lufs)
    output = MUSIC / f"{basename}-remastered.ogg"
    with tempfile.NamedTemporaryFile(
        prefix=f".{basename}-", suffix=".ogg", dir=MUSIC, delete=False
    ) as handle:
        temporary = Path(handle.name)
    try:
        loudnorm = (
            f"loudnorm=I={target_lufs}:TP={TRUE_PEAK_DBTP}:LRA=18:"
            f"measured_I={stats['input_i']}:"
            f"measured_TP={stats['input_tp']}:"
            f"measured_LRA={stats['input_lra']}:"
            f"measured_thresh={stats['input_thresh']}:"
            f"offset={stats['target_offset']}:linear=true:print_format=summary"
        )
        run([
            ffmpeg, "-hide_banner", "-y", "-i", str(source),
            "-map_metadata", "-1", "-vn",
            "-af", f"{stats['pre_eq']},{loudnorm}",
            "-ar", "44100", "-ac", "2",
            "-c:a", "libvorbis", "-q:a", VORBIS_QUALITY,
            str(temporary),
        ])
        if temporary.stat().st_size < 4096:
            raise RuntimeError(f"FFmpeg output is unexpectedly small: {temporary}")
        temporary.replace(output)
    finally:
        temporary.unlink(missing_ok=True)
    return output


def validate(ffmpeg: str) -> None:
    for basename, target in TRACKS.items():
        path = MUSIC / f"{basename}-remastered.ogg"
        if not path.is_file():
            raise FileNotFoundError(f"Missing remaster: {path}")
        if path.stat().st_size < 4096:
            raise RuntimeError(f"Remaster is unexpectedly small: {path}")
        with path.open("rb") as handle:
            if handle.read(4) != b"OggS":
                raise RuntimeError(f"Not an Ogg bitstream: {path}")
        run([
            ffmpeg, "-hide_banner", "-v", "error", "-i", str(path),
            "-f", "null", "-",
        ])
        # Verify the loudness target and true-peak ceiling from a fresh decode.
        analysis = run([
            ffmpeg, "-hide_banner", "-nostats", "-i", str(path),
            "-af", f"loudnorm=I={target}:TP={TRUE_PEAK_DBTP}:LRA=18:print_format=json",
            "-f", "null", "-",
        ])
        blocks = re.findall(r'\{\s*"input_i".*?\}', analysis.stderr, re.DOTALL)
        if not blocks:
            raise RuntimeError(f"No validation measurements for {path.name}")
        stats = json.loads(blocks[-1])
        actual_lufs = float(stats["input_i"])
        actual_peak = float(stats["input_tp"])
        if abs(actual_lufs - target) > 0.15 or actual_peak > TRUE_PEAK_DBTP + 0.15:
            raise RuntimeError(
                f"Validation failed for {path.name}: {actual_lufs:.2f} LUFS, "
                f"{actual_peak:.2f} dBTP (target {target:.2f} LUFS, "
                f"ceiling {TRUE_PEAK_DBTP:.2f} dBTP)"
            )
        source = MUSIC / f"{basename}.wav"
        if path.stat().st_size >= source.stat().st_size:
            raise RuntimeError(f"Remaster is not smaller than its WAV fallback: {path.name}")
        print(
            f"{path.name}: decoded, {actual_lufs:.2f} LUFS, "
            f"{actual_peak:.2f} dBTP, {path.stat().st_size:,} bytes"
        )


def main() -> int:
    try:
        check_only = "--check" in sys.argv[1:]
        extra = [arg for arg in sys.argv[1:] if arg != "--check"]
        if extra:
            raise ValueError(f"Unknown arguments: {' '.join(extra)}")
        ffmpeg = find_ffmpeg()
        print(f"Using {ffmpeg}")
        if check_only:
            validate(ffmpeg)
        else:
            for basename, target in TRACKS.items():
                output = render(ffmpeg, basename, target)
                print(f"{output.name}: target {target:.1f} LUFS, peak ceiling {TRUE_PEAK_DBTP:.1f} dBTP, {output.stat().st_size:,} bytes")
            validate(ffmpeg)
    except (OSError, RuntimeError, ValueError, json.JSONDecodeError, KeyError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
