#!/usr/bin/env python3
"""
Pure-Python Glove Texture Pack + 3D Glove Preview MDL Generator for CS 1.6 Xash3D.
Generates 24 distinct glove TGA pairs (48 files) in cstrike/gfx/gloves/ AND
24 valid StudioMDL v10 3D preview models in cstrike/models/skins/gloves/
(based on v_knife.mdl with glove & finger textures baked in for live 3D menu preview).
"""

import math
import os
import struct

ROOT_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
SRC_MDL = os.path.join(ROOT_DIR, "cstrike", "models", "v_ak47.mdl")
PREVIEW_SRC_MDL = os.path.join(ROOT_DIR, "cstrike", "models", "v_knife.mdl")
OUT_TGA_DIR = os.path.join(ROOT_DIR, "cstrike", "gfx", "gloves")
OUT_MDL_DIR = os.path.join(ROOT_DIR, "cstrike", "models", "skins", "gloves")

BAYER4 = [
    [0, 8, 2, 10],
    [12, 4, 14, 6],
    [3, 11, 1, 9],
    [15, 7, 13, 5],
]


def clamp(v, lo=0.0, hi=1.0):
    if v < lo:
        return lo
    if v > hi:
        return hi
    return v


def clamp255(v):
    iv = int(round(v))
    if iv < 0:
        return 0
    if iv > 255:
        return 255
    return iv


def hex_rgb(h):
    h = h.lstrip("#")
    return (int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0)


def lerp(a, b, t):
    return a + (b - a) * t


def lerp_rgb(c0, c1, t):
    t = clamp(t)
    return (lerp(c0[0], c1[0], t), lerp(c0[1], c1[1], t), lerp(c0[2], c1[2], t))


def grad_rgb(stops, t):
    t = clamp(t)
    n = len(stops) - 1
    pos = t * n
    i = int(pos)
    if i >= n:
        return stops[-1]
    return lerp_rgb(stops[i], stops[i + 1], pos - i)


def shade(rgb, luma, ambient=0.28, boost=1.24):
    f = ambient + (1.0 - ambient) * (luma * boost)
    if f > 1.25:
        s = (f - 1.25) * 0.45
        return (
            clamp(rgb[0] + (1.0 - rgb[0]) * s),
            clamp(rgb[1] + (1.0 - rgb[1]) * s),
            clamp(rgb[2] + (1.0 - rgb[2]) * s),
        )
    return (clamp(rgb[0] * f), clamp(rgb[1] * f), clamp(rgb[2] * f))


def extract_mdl_textures(data):
    numtex, texidx = struct.unpack_from("<2i", data, 180)
    out = {}
    for i in range(numtex):
        off = texidx + i * 80
        name = data[off:off + 64].split(b"\x00")[0].decode("latin1", "ignore").lower()
        flags, w, h, idx = struct.unpack_from("<4i", data, off + 64)
        pix = data[idx:idx + w * h]
        pal = data[idx + w * h:idx + w * h + 768]
        pal_luma = [
            0.299 * (pal[k * 3] / 255.0)
            + 0.587 * (pal[k * 3 + 1] / 255.0)
            + 0.114 * (pal[k * 3 + 2] / 255.0)
            for k in range(256)
        ]
        raw = [pal_luma[p] for p in pix]
        srt = sorted(raw)
        lo = srt[int(len(srt) * 0.04)]
        hi = srt[int(len(srt) * 0.96)]
        span = max(0.08, hi - lo)
        lumas = [clamp(0.12 + 0.88 * ((v - lo) / span)) for v in raw]
        out[name] = (off, w, h, idx, lumas)
    return out


def write_tga_24(path, w, h, rgb_pixels):
    hdr = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 24, 0x20)
    buf = bytearray(w * h * 3)
    j = 0
    for r, g, b in rgb_pixels:
        buf[j] = clamp255(b * 255.0)
        buf[j + 1] = clamp255(g * 255.0)
        buf[j + 2] = clamp255(r * 255.0)
        j += 3
    with open(path, "wb") as f:
        f.write(hdr)
        f.write(buf)
    expected = 18 + w * h * 3
    assert os.path.getsize(path) == expected, f"Bad TGA size: {path}"


def quantize_rgb_to_256(w, h, rgb_pixels):
    """Fast 6x7x6 (252) + 4 grayscale = 256 color palette with Bayer dithering."""
    pal = []
    # 6 x 7 x 6 = 252 uniform colors
    for ri in range(6):
        r = int(round(ri * 255.0 / 5.0))
        for gi in range(7):
            g = int(round(gi * 255.0 / 6.0))
            for bi in range(6):
                b = int(round(bi * 255.0 / 5.0))
                pal.append((r, g, b))
    for k in (16, 64, 128, 224):
        pal.append((k, k, k))

    # Build palette bytes
    pal_bytes = bytearray(768)
    for i, (r, g, b) in enumerate(pal):
        pal_bytes[i * 3] = r
        pal_bytes[i * 3 + 1] = g
        pal_bytes[i * 3 + 2] = b

    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        for x in range(w):
            d = (BAYER4[y & 3][x & 3] / 15.0 - 0.5) * 0.10
            r, g, b = rgb_pixels[idx]
            ri = min(5, max(0, int(round(clamp(r + d) * 5.0))))
            gi = min(6, max(0, int(round(clamp(g + d) * 6.0))))
            bi = min(5, max(0, int(round(clamp(b + d) * 5.0))))
            out[idx] = ri * 42 + gi * 6 + bi
            idx += 1
    return bytes(out), bytes(pal_bytes)


def make_glove_gen(primary, secondary, trim, pattern="weave"):
    c1 = hex_rgb(primary)
    c2 = hex_rgb(secondary)
    ct = hex_rgb(trim)

    def gen(w, h, lumas, is_finger):
        out = []
        for y in range(h):
            v = y / max(1, h - 1)
            for x in range(w):
                u = x / max(1, w - 1)
                l = lumas[y * w + x]
                if pattern == "weave":
                    weave = 0.92 if ((x + y) & 1) else 1.07
                    if is_finger:
                        col = lerp_rgb(c1, c2, clamp(v * 1.15 - 0.1)) if v < 0.70 else ct
                    else:
                        d = u * 0.8 + v * 0.5
                        if d < 0.42:
                            col = c1
                        elif d < 0.49:
                            col = ct
                        elif d < 0.83:
                            col = lerp_rgb(c2, c1, 0.22 * math.sin(u * 12.0))
                        else:
                            col = ct
                    l = clamp(l * weave)
                elif pattern == "diagonal":
                    diag = ((x + y) // 6) & 1
                    stripe = (u * 6.0 - v * 4.0) % 1.0
                    if is_finger:
                        col = c1 if (v < 0.65 and diag == 0) else (c2 if v < 0.35 else ct)
                    else:
                        if stripe < 0.14 or stripe > 0.88:
                            col = ct
                        else:
                            col = c1 if diag == 0 else c2
                elif pattern == "hex":
                    hx = ((x // 4) + (y // 4)) & 1
                    band = abs(math.sin((u * 3.0 + v * 2.0) * math.pi))
                    if is_finger:
                        col = c1 if v < 0.68 else ct
                    else:
                        if band < 0.12:
                            col = c2
                        elif v > 0.80:
                            col = ct
                        else:
                            col = c1 if hx else lerp_rgb(c1, ct, 0.35)
                elif pattern == "carbon":
                    wv = ((x + y) // 2 + ((x - y) // 4)) & 1
                    if is_finger:
                        col = c2 if (0.40 < v < 0.54) else (c1 if wv == 0 else ct)
                    else:
                        d = (u * 0.7 + v * 0.35) % 1.0
                        if (0.14 < d < 0.22) or (0.68 < d < 0.75):
                            col = c2
                        else:
                            col = c1 if wv == 0 else lerp_rgb(c1, ct, 0.45)
                elif pattern == "web":
                    dx = u - 0.5
                    dy = v - 0.5
                    r = math.sqrt(dx * dx + dy * dy)
                    ang = math.atan2(dy, dx)
                    is_w = abs(math.sin(ang * 6.0)) < 0.055 or abs((r * 8.0) % 1.0 - 0.5) < 0.05
                    if is_finger:
                        col = c2 if (0.35 < v < 0.45) else (c1 if v < 0.74 else ct)
                    else:
                        col = c2 if is_w else lerp_rgb(c1, ct, clamp(r * 1.1))
                elif pattern == "scales":
                    sc = abs(math.sin((u * 14.0 + v * 8.0) * math.pi))
                    if is_finger:
                        col = ct if v > 0.72 else (c1 if sc > 0.35 else c2)
                    else:
                        col = ct if (v > 0.76 or u > 0.88) else (c1 if sc > 0.30 else c2)
                elif pattern == "fade":
                    t = clamp(u * 0.78 + v * 0.32 - 0.05)
                    col = grad_rgb([c1, c2, ct], t) if not (is_finger and v > 0.78) else hex_rgb("#161922")
                elif pattern == "tiger":
                    stripe = math.sin((u * 8.5 + 0.38 * math.sin(v * 6.0) + v * 2.5) * math.pi)
                    if is_finger:
                        col = ct if (abs(stripe) < 0.25 or v > 0.76) else c1
                    else:
                        col = ct if abs(stripe) < 0.28 else lerp_rgb(c1, c2, clamp(l))
                elif pattern == "wraps":
                    band = (u * 5.0 + v * 2.8) % 1.0
                    if band < 0.12:
                        col = ct
                    elif band < 0.52:
                        col = c1
                    else:
                        col = c2
                else:
                    col = c1
                out.append(shade(col, l, ambient=0.28, boost=1.24))
        return out
    return gen


GLOVES = [
    ("sport_vice",             make_glove_gen("#FF2A9D", "#00E5FF", "#1E222B", "weave")),
    ("sport_pandora",          make_glove_gen("#6C2BFF", "#A66BFF", "#161621", "hex")),
    ("sport_hedge_maze",       make_glove_gen("#0FA968", "#E6F4EC", "#0B291B", "hex")),
    ("sport_superconductor",   make_glove_gen("#808A9B", "#2EC8FF", "#1B2029", "weave")),
    ("sport_omega",            make_glove_gen("#1A1D24", "#FFAA1A", "#0D0F14", "carbon")),
    ("sport_slingshot",        make_glove_gen("#D92332", "#E8E2DC", "#1D1A1C", "weave")),
    ("sport_nocts",            make_glove_gen("#16181F", "#2A2E38", "#0A0B0F", "scales")),
    ("crimson_kimono",         make_glove_gen("#C81426", "#EE2838", "#14151A", "diagonal")),
    ("emerald_web",            make_glove_gen("#074E31", "#2CF5A2", "#0C1612", "web")),
    ("specialist_fade",        make_glove_gen("#FFE14D", "#FF2A85", "#27A8FF", "fade")),
    ("specialist_marble_fade", make_glove_gen("#E61E2A", "#FFD62E", "#1A56FF", "fade")),
    ("specialist_tiger_strike",make_glove_gen("#F26419", "#F6E7CB", "#1C1614", "tiger")),
    ("specialist_crimson_web", make_glove_gen("#8C0818", "#E02430", "#140406", "web")),
    ("gold_tactical",          make_glove_gen("#171A21", "#EAB32E", "#0C0E12", "carbon")),
    ("driver_king_snake",      make_glove_gen("#E9EEF4", "#C8D2DE", "#16191F", "scales")),
    ("driver_imperial_plaid",  make_glove_gen("#5D1E96", "#C9A0FF", "#1D1029", "diagonal")),
    ("driver_snow_leopard",    make_glove_gen("#EDF1F6", "#BFC6D1", "#23252A", "tiger")),
    ("driver_black_tie",       make_glove_gen("#14161B", "#EEF2F7", "#090A0D", "weave")),
    ("carbon_slate",           make_glove_gen("#1A1E26", "#6E7C91", "#2B3240", "carbon")),
    ("moto_spearmint",         make_glove_gen("#38E8B5", "#EBF3F0", "#222B28", "diagonal")),
    ("moto_polygon",           make_glove_gen("#1342A8", "#3AA8FF", "#0E1A33", "hex")),
    ("moto_finish_line",       make_glove_gen("#E7ECF2", "#1A1D24", "#28E090", "diagonal")),
    ("hand_wraps_cobalt",      make_glove_gen("#1658E8", "#00D4FF", "#0D1A33", "wraps")),
    ("hand_wraps_slaughter",   make_glove_gen("#B80D24", "#FF3850", "#1F060A", "wraps")),
]


def main():
    os.makedirs(OUT_TGA_DIR, exist_ok=True)
    os.makedirs(OUT_MDL_DIR, exist_ok=True)

    src_data = open(SRC_MDL, "rb").read()
    src_tex = extract_mdl_textures(src_data)
    g_info = next(v for k, v in src_tex.items() if k.startswith("view_glove"))
    f_info = next(v for k, v in src_tex.items() if k.startswith("view_finger"))
    gw, gh, glumas = g_info[1], g_info[2], g_info[4]
    fw, fh, flumas = f_info[1], f_info[2], f_info[4]

    preview_base = open(PREVIEW_SRC_MDL, "rb").read()
    ptex = extract_mdl_textures(preview_base)
    pg_info = next(v for k, v in ptex.items() if k.startswith("view_glove"))
    pf_info = next(v for k, v in ptex.items() if k.startswith("view_finger"))

    for name, fn in GLOVES:
        gpix = fn(gw, gh, glumas, False)
        fpix = fn(fw, fh, flumas, True)
        write_tga_24(os.path.join(OUT_TGA_DIR, f"{name}_glove.tga"), gw, gh, gpix)
        write_tga_24(os.path.join(OUT_TGA_DIR, f"{name}_finger.tga"), fw, fh, fpix)

        # Build matching 3D preview MDL (v_knife.mdl with baked glove/finger textures)
        mdl_buf = bytearray(preview_base)
        g_bytes, g_pal = quantize_rgb_to_256(gw, gh, gpix)
        f_bytes, f_pal = quantize_rgb_to_256(fw, fh, fpix)
        if pg_info[1] == gw and pg_info[2] == gh:
            gidx = pg_info[3]
            mdl_buf[gidx:gidx + gw * gh] = g_bytes
            mdl_buf[gidx + gw * gh:gidx + gw * gh + 768] = g_pal
        if pf_info[1] == fw and pf_info[2] == fh:
            fidx = pf_info[3]
            mdl_buf[fidx:fidx + fw * fh] = f_bytes
            mdl_buf[fidx + fw * fh:fidx + fw * fh + 768] = f_pal

        mdl_path = os.path.join(OUT_MDL_DIR, f"{name}.mdl")
        with open(mdl_path, "wb") as f:
            f.write(mdl_buf)
        assert os.path.getsize(mdl_path) == len(preview_base)
        magic, ver = struct.unpack_from("<4si", mdl_buf, 0)
        assert magic == b"IDST" and ver == 10

    print(f"DONE! Generated {len(GLOVES) * 2} glove TGAs + {len(GLOVES)} 3D preview MDLs.")


if __name__ == "__main__":
    main()
