#!/usr/bin/env python3
"""Generate a seamless, soft-crunch snow-slide loop without external samples.

The sound is a blend of filtered periodic noise and sparse granular swishes.
Its seed and sample-by-sample filter state are deterministic, so regenerating
it produces the same 4-second 44.1 kHz stereo PCM WAV.
"""
from __future__ import annotations

from array import array
import math
from pathlib import Path
import random
import sys
import wave

SAMPLE_RATE = 44_100
DURATION_SECONDS = 4
FRAME_COUNT = SAMPLE_RATE * DURATION_SECONDS
SEED = 20261217
TARGET_RMS = 0.036
MAX_PEAK = 0.42
OUTPUT = Path(__file__).resolve().parents[1] / "data" / "sounds" / "tux_snow_slide.wav"


def periodic_lowpass(samples: list[float], cutoff_hz: float) -> list[float]:
    """Apply a one-pole low-pass with a periodic steady-state boundary."""
    alpha = math.exp(-2.0 * math.pi * cutoff_hz / SAMPLE_RATE)
    beta = 1.0 - alpha
    state = 0.0
    for sample in samples:
        state = alpha * state + beta * sample
    wrap_factor = alpha ** len(samples)
    state /= 1.0 - wrap_factor

    filtered = []
    for sample in samples:
        state = alpha * state + beta * sample
        filtered.append(state)
    return filtered


def band_noise(rng: random.Random, low_hz: float, high_hz: float) -> list[float]:
    source = [rng.uniform(-1.0, 1.0) for _ in range(FRAME_COUNT)]
    low = periodic_lowpass(source, low_hz)
    high = periodic_lowpass(source, high_hz)
    del source
    output = [upper - lower for upper, lower in zip(high, low)]
    del high, low

    mean = sum(output) / FRAME_COUNT
    for i, sample in enumerate(output):
        output[i] = sample - mean
    rms = math.sqrt(sum(sample * sample for sample in output) / FRAME_COUNT)
    if rms <= 0.0:
        raise RuntimeError("Generated an empty noise band")
    return [sample / rms for sample in output]


def make_grain_gate(rng: random.Random) -> list[float]:
    """Make a looping envelope for tiny, irregular snow-crystal crunches."""
    gate = [0.12] * FRAME_COUNT
    grain_count = DURATION_SECONDS * 48
    for _ in range(grain_count):
        center = rng.randrange(FRAME_COUNT)
        sigma = rng.uniform(0.0015, 0.0040) * SAMPLE_RATE
        radius = int(3.0 * sigma)
        strength = rng.uniform(0.25, 0.62)
        for offset in range(-radius, radius + 1):
            pulse = strength * math.exp(-0.5 * (offset / sigma) ** 2)
            gate[(center + offset) % FRAME_COUNT] += pulse

    return [min(value, 0.95) for value in gate]


def main() -> int:
    try:
        rng = random.Random(SEED)
        body = band_noise(rng, 110.0, 1_800.0)
        hiss = band_noise(rng, 650.0, 6_200.0)
        grains = band_noise(rng, 2_000.0, 9_500.0)
        gate = make_grain_gate(rng)

        left: list[float] = []
        right: list[float] = []
        for i in range(FRAME_COUNT):
            breath = (
                0.91
                + 0.055 * math.sin(2.0 * math.pi * 2.0 * i / FRAME_COUNT)
                + 0.035 * math.sin(2.0 * math.pi * 5.0 * i / FRAME_COUNT + 0.7)
            )
            left.append(
                breath * (0.58 * body[i] + 0.28 * hiss[i] + 0.28 * grains[i] * gate[i])
            )
            right_hiss = hiss[(i + FRAME_COUNT // 3) % FRAME_COUNT]
            right_grain = grains[(i + FRAME_COUNT // 5) % FRAME_COUNT]
            right.append(
                breath * (0.58 * body[i] + 0.28 * right_hiss + 0.28 * right_grain * gate[i])
            )

        rms = math.sqrt(
            (sum(sample * sample for sample in left) +
             sum(sample * sample for sample in right)) / (2 * FRAME_COUNT)
        )
        peak = max(max(abs(sample) for sample in left), max(abs(sample) for sample in right))
        scale = min(TARGET_RMS / rms, MAX_PEAK / peak)
        boundary_peak = max(abs(left[0] - left[-1]), abs(right[0] - right[-1])) * scale

        interleaved = array("h")
        for l_sample, r_sample in zip(left, right):
            interleaved.append(round(max(-0.9999, min(0.9999, l_sample * scale)) * 32767))
            interleaved.append(round(max(-0.9999, min(0.9999, r_sample * scale)) * 32767))
        if sys.byteorder != "little":
            interleaved.byteswap()

        OUTPUT.parent.mkdir(parents=True, exist_ok=True)
        with wave.open(str(OUTPUT), "wb") as wav:
            wav.setnchannels(2)
            wav.setsampwidth(2)
            wav.setframerate(SAMPLE_RATE)
            wav.writeframes(interleaved.tobytes())

        quantized_peak = max(abs(value) for value in interleaved) / 32768.0
        quantized_rms = math.sqrt(
            sum(value * value for value in interleaved) / len(interleaved)
        ) / 32768.0
        print(
            f"Wrote {OUTPUT}: {DURATION_SECONDS}s stereo PCM, "
            f"RMS {quantized_rms:.4f}, peak {quantized_peak:.4f}, "
            f"loop-boundary step {boundary_peak:.4f}"
        )
    except (OSError, RuntimeError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
