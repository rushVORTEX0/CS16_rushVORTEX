#!/usr/bin/env python3
"""
Pure-Python generator for the modern dark tactical menu background TGA.
Outputs uncompressed 24-bit top-left TGA at cstrike/gfx/shell/bg_enhanced.tga.
"""

import math
import os
import struct

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT_PATH = os.path.join(ROOT_DIR, "cstrike", "gfx", "shell", "bg_enhanced.tga")

W = 1280
H = 720


def clamp255(v):
    iv = int(round(v))
    if iv < 0:
        return 0
    if iv > 255:
        return 255
    return iv


def main():
    os.makedirs(os.path.dirname(OUT_PATH), exist_ok=True)
    # Uncompressed true-color TGA, 24-bit, origin top-left (descriptor 0x20)
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, W, H, 24, 0x20)
    data = bytearray(W * H * 3)

    idx = 0
    for y in range(H):
        v = y / float(H - 1)
        # Precompute subtle scanline attenuation
        scan = 0.96 if (y % 4 == 0) else 1.0
        for x in range(W):
            u = x / float(W - 1)

            # Deep gunmetal / midnight-navy base diagonal gradient
            base_r = 8.0 + 11.0 * u + 4.0 * (1.0 - v)
            base_g = 12.0 + 16.0 * u + 7.0 * (1.0 - v)
            base_b = 19.0 + 24.0 * u + 11.0 * (1.0 - v)

            # Warm tactical amber horizon glow on right-center
            dx_a = (u - 0.74) * 1.45
            dy_a = (v - 0.56) * 1.85
            dist_a = dx_a * dx_a + dy_a * dy_a
            glow_a = math.exp(-dist_a * 4.2)

            # Cool steel-cyan ambient glow upper-right
            dx_c = (u - 0.86) * 1.35
            dy_c = (v - 0.16) * 1.65
            dist_c = dx_c * dx_c + dy_c * dy_c
            glow_c = math.exp(-dist_c * 3.8)

            r = base_r + glow_a * 92.0 + glow_c * 14.0
            g = base_g + glow_a * 54.0 + glow_c * 38.0
            b = base_b + glow_a * 12.0 + glow_c * 64.0

            # Subtle tactical blueprint grid & diagonal accents on right half
            if u > 0.25:
                mask = min(1.0, (u - 0.25) / 0.35)
                if (x % 64 == 0) or (y % 64 == 0):
                    r += 7.0 * mask
                    g += 10.0 * mask
                    b += 14.0 * mask
                # Diagonal geometric accent stripes
                d1 = abs((u * 1.0 + v * 0.55) - 1.18)
                d2 = abs((u * 1.0 + v * 0.55) - 1.215)
                if d1 < 0.0025:
                    r += 95.0 * mask
                    g += 62.0 * mask
                    b += 14.0 * mask
                elif d2 < 0.0018:
                    r += 34.0 * mask
                    g += 52.0 * mask
                    b += 74.0 * mask
                # Soft tactical crosshair/reticle rings on right focal point
                rx = (u - 0.72) * (W / float(H))
                ry = v - 0.52
                rr = math.sqrt(rx * rx + ry * ry)
                if abs(rr - 0.24) < 0.0022 or abs(rr - 0.34) < 0.0015:
                    r += 42.0 * mask
                    g += 32.0 * mask
                    b += 18.0 * mask
                if (abs(rx) < 0.0014 and 0.19 < abs(ry) < 0.39) or (abs(ry) < 0.0014 and 0.19 < abs(rx) < 0.39):
                    r += 38.0 * mask
                    g += 30.0 * mask
                    b += 18.0 * mask

            # Dark vignette on left edge (behind sidebar) and top/bottom corners
            left_fade = 1.0 - 0.38 * math.exp(-u * 5.2)
            vig = 1.0 - 0.26 * ((u - 0.55) ** 2 + (v - 0.5) ** 2)
            mult = scan * left_fade * max(0.62, vig)

            # Subtle deterministic dither to prevent banding
            dith = (((x * 13 + y * 7) & 7) - 3.5) * 0.18

            # BGR byte order for TGA
            data[idx] = clamp255(b * mult + dith)
            data[idx + 1] = clamp255(g * mult + dith)
            data[idx + 2] = clamp255(r * mult + dith)
            idx += 3

    with open(OUT_PATH, "wb") as f:
        f.write(header)
        f.write(data)
    print(f"OK generated {OUT_PATH} ({W}x{H}, {os.path.getsize(OUT_PATH)} bytes)")


if __name__ == "__main__":
    main()
