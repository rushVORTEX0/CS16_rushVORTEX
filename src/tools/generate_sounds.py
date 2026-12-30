#!/usr/bin/env python3
"""
Pure-Python Tactical Sound Pack Generator for CS 1.6 Enhanced (by rushVORTEX).
Generates 3 crisp 44100 Hz 16-bit mono PCM WAV files in cstrike/sound/rushvortex/:
  - hs_dink.wav   : sharp metallic CS2-style helmet headshot ping
  - kill_tick.wav : warm clean kill confirmation tick/chime
  - ace_chord.wav : triumphant rising 5K ACE synth chord
"""

import math
import os
import struct
import wave

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT_DIR = os.path.join(ROOT_DIR, "cstrike", "sound", "rushvortex")
SR = 44100


def write_wav(path, samples, peak=0.75):
    max_abs = max((abs(s) for s in samples), default=1.0)
    if max_abs < 1e-6:
        max_abs = 1.0
    scale = (peak * 32767.0) / max_abs
    pcm = bytearray(len(samples) * 2)
    for i, s in enumerate(samples):
        v = int(round(s * scale))
        if v < -32767:
            v = -32767
        elif v > 32767:
            v = 32767
        struct.pack_into("<h", pcm, i * 2, v)
    with wave.open(path, "wb") as wf:
        wf.setnchannels(1)
        wf.setsampwidth(2)
        wf.setframerate(SR)
        wf.writeframes(pcm)
    assert os.path.getsize(path) > 44, f"Bad WAV: {path}"


def gen_hs_dink():
    dur = 0.16
    n = int(SR * dur)
    out = []
    for i in range(n):
        t = i / float(SR)
        # Fast attack click
        attack = min(1.0, t / 0.0015)
        # Crisp metallic helmet partials
        ping = (
            0.55 * math.sin(2.0 * math.pi * 2680.0 * t) * math.exp(-t * 28.0)
            + 0.35 * math.sin(2.0 * math.pi * 4120.0 * t) * math.exp(-t * 36.0)
            + 0.22 * math.sin(2.0 * math.pi * 5850.0 * t) * math.exp(-t * 48.0)
        )
        # Tight punchy impact body
        thump = 0.48 * math.sin(2.0 * math.pi * (340.0 * math.exp(-t * 14.0)) * t) * math.exp(-t * 55.0)
        out.append(attack * (ping + thump))
    return out


def gen_kill_tick():
    dur = 0.11
    n = int(SR * dur)
    out = []
    for i in range(n):
        t = i / float(SR)
        attack = min(1.0, t / 0.002)
        tone = (
            0.70 * math.sin(2.0 * math.pi * 980.0 * t) * math.exp(-t * 42.0)
            + 0.35 * math.sin(2.0 * math.pi * 1470.0 * t) * math.exp(-t * 52.0)
        )
        out.append(attack * tone)
    return out


def gen_ace_chord():
    dur = 0.56
    n = int(SR * dur)
    notes = [
        (0.00, 523.25),   # C5
        (0.06, 659.25),   # E5
        (0.12, 783.99),   # G5
        (0.18, 1046.50),  # C6
    ]
    out = [0.0] * n
    for start_t, freq in notes:
        s_idx = int(start_t * SR)
        for i in range(s_idx, n):
            t = (i - s_idx) / float(SR)
            env = min(1.0, t / 0.008) * math.exp(-t * 5.8)
            val = (
                0.70 * math.sin(2.0 * math.pi * freq * t)
                + 0.22 * math.sin(2.0 * math.pi * (freq * 2.0) * t) * math.exp(-t * 9.0)
            )
            out[i] += env * val
    return out


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    files = [
        ("hs_dink.wav", gen_hs_dink(), 0.78),
        ("kill_tick.wav", gen_kill_tick(), 0.65),
        ("ace_chord.wav", gen_ace_chord(), 0.74),
    ]
    for name, samples, peak in files:
        p = os.path.join(OUT_DIR, name)
        write_wav(p, samples, peak=peak)
        print(f"OK {p} ({os.path.getsize(p)} bytes)")


if __name__ == "__main__":
    main()
