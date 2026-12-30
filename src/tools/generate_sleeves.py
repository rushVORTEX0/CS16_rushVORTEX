#!/usr/bin/env python3
"""
CS16_rushVORTEX Realistic Arm / Sleeve Skin Generator (v2 - Anatomical Base).
Extracts the REAL original view_skin.BMP from v_knife.mdl so every sleeve and
tattoo preserves genuine CS 1.6 muscle shading, wrist contours, and natural
lighting instead of looking flat or artificial.
"""

import math
import os
import struct

THIS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.abspath(os.path.join(THIS_DIR, "..", ".."))
OUT_TGA = os.path.join(ROOT_DIR, "cstrike", "gfx", "sleeves")
OUT_MDL = os.path.join(ROOT_DIR, "cstrike", "models", "skins", "sleeves")
BASE_KNIFE = os.path.join(ROOT_DIR, "cstrike", "models", "v_knife.mdl")


def clamp(v):
    iv = int(round(v))
    return 0 if iv < 0 else (255 if iv > 255 else iv)


def hash2(x, y):
    n = (x * 374761393 + y * 668265263) ^ (x * 1274126177)
    n = (n ^ (n >> 13)) * 1274126177
    return ((n ^ (n >> 16)) & 0xFFFF) / 65535.0


def smooth_noise(x, y, scale):
    fx = x / float(scale)
    fy = y / float(scale)
    ix = int(math.floor(fx))
    iy = int(math.floor(fy))
    tx = fx - ix
    ty = fy - iy
    tx = tx * tx * (3.0 - 2.0 * tx)
    ty = ty * ty * (3.0 - 2.0 * ty)
    v00 = hash2(ix, iy)
    v10 = hash2(ix + 1, iy)
    v01 = hash2(ix, iy + 1)
    v11 = hash2(ix + 1, iy + 1)
    a = v00 + (v10 - v00) * tx
    b = v01 + (v11 - v01) * tx
    return a + (b - a) * ty


def fbm(x, y, base_scale=28.0):
    v = 0.0
    amp = 0.55
    s = base_scale
    for _ in range(3):
        v += smooth_noise(x, y, s) * amp
        s *= 0.5
        amp *= 0.5
    return v / 0.9625


def extract_original_view_skin(mdl_bytes):
    """Return (w, h, rgb_list) of the real view_skin.BMP inside v_knife.mdl."""
    numtex, texidx = struct.unpack_from("<2i", mdl_bytes, 180)
    for i in range(numtex):
        off = texidx + i * 80
        tname = mdl_bytes[off:off + 64].split(b"\x00")[0].decode("latin1", "ignore").lower()
        if tname.startswith("view_skin"):
            flags, w, h, tidx = struct.unpack_from("<4i", mdl_bytes, off + 64)
            pal_off = tidx + w * h
            pal = mdl_bytes[pal_off:pal_off + 768]
            rgb = bytearray(w * h * 3)
            for p in range(w * h):
                ci = mdl_bytes[tidx + p] * 3
                rgb[p * 3]     = pal[ci]
                rgb[p * 3 + 1] = pal[ci + 1]
                rgb[p * 3 + 2] = pal[ci + 2]
            return w, h, rgb
    raise RuntimeError("view_skin texture not found in v_knife.mdl")


def write_tga(path, w, h, rgb_bytes):
    header = struct.pack("<BBBHHBHHHHBB", 0, 0, 2, 0, 0, 0, 0, 0, w, h, 24, 0x20)
    bgr = bytearray(w * h * 3)
    for i in range(w * h):
        bgr[i * 3]     = rgb_bytes[i * 3 + 2]
        bgr[i * 3 + 1] = rgb_bytes[i * 3 + 1]
        bgr[i * 3 + 2] = rgb_bytes[i * 3]
    with open(path, "wb") as f:
        f.write(header)
        f.write(bgr)


def build_preview_mdl(base_mdl_bytes, dst_path, rgb_bytes, sw, sh):
    """Bake realistic sleeve texture into a copy of v_knife.mdl with an adaptive palette."""
    data = bytearray(base_mdl_bytes)
    numtex, texidx = struct.unpack_from("<2i", data, 180)
    for i in range(numtex):
        off = texidx + i * 80
        tname = data[off:off + 64].split(b"\x00")[0].decode("latin1", "ignore").lower()
        if tname.startswith("view_skin"):
            flags, w, h, tidx = struct.unpack_from("<4i", data, off + 64)
            pal_off = tidx + w * h

            # Build clean 6x6x6 cube + 40 skin/grey tones
            pal = bytearray(256 * 3)
            c = 0
            for r6 in range(6):
                for g6 in range(6):
                    for b6 in range(6):
                        pal[c * 3]     = int(r6 * 51)
                        pal[c * 3 + 1] = int(g6 * 51)
                        pal[c * 3 + 2] = int(b6 * 51)
                        c += 1
            for k in range(40):
                gv = int(k * 255 / 39)
                pal[(216 + k) * 3]     = gv
                pal[(216 + k) * 3 + 1] = gv
                pal[(216 + k) * 3 + 2] = gv
            data[pal_off:pal_off + 768] = pal

            for py in range(h):
                sy = (py * sh) // h
                for px in range(w):
                    sx = (px * sw) // w
                    si = (sy * sw + sx) * 3
                    rr = rgb_bytes[si]
                    gg = rgb_bytes[si + 1]
                    bb = rgb_bytes[si + 2]
                    # Check if near-grey for smoother shading using the 40-step grey ramp
                    if abs(rr - gg) < 12 and abs(gg - bb) < 12 and abs(rr - bb) < 12:
                        gidx = 216 + (int((rr + gg + bb) / 3) * 39 // 255)
                        data[tidx + py * w + px] = gidx
                    else:
                        idx6 = (rr * 5 // 255) * 36 + (gg * 5 // 255) * 6 + (bb * 5 // 255)
                        data[tidx + py * w + px] = idx6
            break
    with open(dst_path, "wb") as f:
        f.write(data)


def render_realistic_sleeve(style, w, h, orig_rgb):
    out = bytearray(w * h * 3)

    # Precompute average luminance of original arm so lighting transfer stays natural
    total_l = 0.0
    for i in range(w * h):
        total_l += (0.299 * orig_rgb[i * 3] + 0.587 * orig_rgb[i * 3 + 1] + 0.114 * orig_rgb[i * 3 + 2]) / 255.0
    avg_l = max(0.25, total_l / (w * h))

    for y in range(h):
        ny = y / float(h)
        for x in range(w):
            nx = x / float(w)
            idx = (y * w + x) * 3
            or_ = orig_rgb[idx] / 255.0
            og_ = orig_rgb[idx + 1] / 255.0
            ob_ = orig_rgb[idx + 2] / 255.0

            # Real anatomical lighting factor derived from original arm texture
            luma = 0.299 * or_ + 0.587 * og_ + 0.114 * ob_
            anat_light = max(0.32, min(1.38, luma / avg_l))

            # Subtle ripstop woven cloth micro-texture
            ripstop = 1.0 + (0.045 if (x % 6 == 0 or y % 6 == 0) else 0.0) - (0.03 if ((x + y) % 2 == 0) else 0.0)
            fold = 0.90 + 0.20 * fbm(x, y * 1.4, 34.0)
            # Subtle stitched seam along the arm
            seam = 0.72 if (abs(x - w // 2) <= 1 or abs(x - w // 2) == 4 and (y % 6 < 3)) else 1.0
            # Wrist cuff edge near bottom
            cuff = 0.80 if (y > h - 18 and y < h - 14) else 1.0

            # --- REALISTIC TATTOOS ON REAL ORIGINAL SKIN ---
            if style == "blackwork_tattoo":
                n1 = fbm(x * 1.1, y * 1.1, 22.0)
                n2 = fbm(x * 2.4 + 41, y * 2.4 + 17, 14.0)
                ink = 1.0 if (abs(n1 - 0.5) < 0.085 or (n1 > 0.58 and n2 > 0.56)) else 0.0
                # Soften ink edges slightly & multiply onto real skin
                if ink > 0.0:
                    r = or_ * 0.26 + 0.04
                    g = og_ * 0.29 + 0.05
                    b = ob_ * 0.34 + 0.07
                else:
                    r, g, b = or_, og_, ob_

            elif style == "irezumi_dragon_tattoo":
                # Japanese sleeve tattoo: charcoal scales + muted vermilion accents on real skin
                n1 = fbm(x, y, 26.0)
                wave = math.sin(nx * 20.0 + n1 * 5.0)
                if wave > 0.55 and n1 > 0.45:
                    # Muted traditional crimson ink
                    r = or_ * 0.78 + 0.14
                    g = og_ * 0.26
                    b = ob_ * 0.24
                elif abs(wave) < 0.18 or n1 < 0.36:
                    # Charcoal sumi ink
                    r = or_ * 0.28 + 0.03
                    g = og_ * 0.31 + 0.04
                    b = ob_ * 0.35 + 0.05
                else:
                    r, g, b = or_, og_, ob_

            elif style == "sakura_ink_tattoo":
                n1 = fbm(x, y, 30.0)
                branch = abs(math.sin(nx * 9.0 + ny * 5.0 + n1 * 2.5)) < 0.07
                blossom = fbm(x * 3.0 + 19, y * 3.0 + 7, 12.0) > 0.71
                if blossom:
                    r = or_ * 0.92 + 0.12
                    g = og_ * 0.52 + 0.06
                    b = ob_ * 0.66 + 0.10
                elif branch:
                    r = or_ * 0.28
                    g = og_ * 0.25
                    b = ob_ * 0.26
                else:
                    r, g, b = or_, og_, ob_

            elif style == "nordic_rune_tattoo":
                # Clean dark slate bands + geometric runes on real skin
                band = (y % 44 < 6) or (abs((x % 32) - 16) < 2 and (y % 44) < 26) or (abs((x % 32) - (y % 32)) < 2 and (y % 44) < 26)
                if band:
                    r = or_ * 0.24 + 0.03
                    g = og_ * 0.28 + 0.04
                    b = ob_ * 0.34 + 0.06
                else:
                    r, g, b = or_, og_, ob_

            # --- REALISTIC MILITARY & TACTICAL COMBAT SLEEVES ---
            elif style == "black_combat_sleeve":
                br, bg, bb = 0.15, 0.16, 0.18
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "olive_drab_tactical":
                br, bg, bb = 0.28, 0.32, 0.22
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "coyote_tan_tactical":
                br, bg, bb = 0.54, 0.45, 0.33
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "navy_seal_tactical":
                br, bg, bb = 0.14, 0.20, 0.31
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "multicam_tactical":
                n1 = fbm(x, y, 28.0)
                n2 = fbm(x + 73, y + 31, 16.0)
                if n1 > 0.62:
                    br, bg, bb = 0.56, 0.50, 0.37  # Tan
                elif n1 > 0.46:
                    br, bg, bb = 0.34, 0.38, 0.25  # Olive
                elif n2 > 0.55:
                    br, bg, bb = 0.27, 0.23, 0.17  # Brown
                else:
                    br, bg, bb = 0.43, 0.41, 0.30  # Khaki
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "urban_night_camo":
                n1 = fbm(x, y, 26.0)
                if n1 > 0.62:
                    br, bg, bb = 0.30, 0.33, 0.38
                elif n1 > 0.42:
                    br, bg, bb = 0.19, 0.21, 0.25
                else:
                    br, bg, bb = 0.11, 0.12, 0.15
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "alpine_winter_camo":
                n1 = fbm(x, y, 30.0)
                if n1 > 0.58:
                    br, bg, bb = 0.78, 0.81, 0.85
                elif n1 > 0.38:
                    br, bg, bb = 0.58, 0.63, 0.70
                else:
                    br, bg, bb = 0.36, 0.40, 0.46
                f = anat_light * ripstop * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            elif style == "carbon_kevlar_sleeve":
                # Subtle micro diagonal carbon twill with realistic matte specular
                twill = 0.90 + 0.18 * (((x + y) % 6 < 3) ^ ((x - y) % 6 < 3))
                br, bg, bb = 0.14 * twill, 0.15 * twill, 0.17 * twill
                f = anat_light * fold * seam * cuff
                r, g, b = br * f, bg * f, bb * f

            # --- PRO ESPORTS COMPRESSION SLEEVES (MATTE CHARCOAL + CRISP PIPING) ---
            elif style in ("pro_obsidian_gold", "pro_crimson_ops", "pro_cobalt_ops", "pro_emerald_ops"):
                # Dark athletic compression fabric with real arm shading + sleek side stripe
                is_piping = (abs(x - w // 2) >= 2 and abs(x - w // 2) <= 5) or (y > h - 22 and y < h - 16)
                if is_piping:
                    if style == "pro_obsidian_gold":
                        br, bg, bb = 0.82, 0.62, 0.18
                    elif style == "pro_crimson_ops":
                        br, bg, bb = 0.78, 0.16, 0.18
                    elif style == "pro_cobalt_ops":
                        br, bg, bb = 0.18, 0.48, 0.86
                    else:
                        br, bg, bb = 0.16, 0.72, 0.42
                else:
                    br, bg, bb = 0.14, 0.15, 0.18
                f = anat_light * ripstop * fold
                r, g, b = br * f, bg * f, bb * f

            else:
                r, g, b = or_, og_, ob_

            out[idx]     = clamp(r * 255.0)
            out[idx + 1] = clamp(g * 255.0)
            out[idx + 2] = clamp(b * 255.0)

    return out


def main():
    os.makedirs(OUT_TGA, exist_ok=True)
    os.makedirs(OUT_MDL, exist_ok=True)

    # Clean out old artificial sleeves first
    for folder in (OUT_TGA, OUT_MDL):
        for fn in os.listdir(folder):
            if fn.endswith((".tga", ".mdl")):
                os.remove(os.path.join(folder, fn))

    base_bytes = open(BASE_KNIFE, "rb").read()
    w, h, orig_rgb = extract_original_view_skin(base_bytes)

    styles = [
        # Realistic Tattoos on real skin
        "blackwork_tattoo",
        "irezumi_dragon_tattoo",
        "sakura_ink_tattoo",
        "nordic_rune_tattoo",
        # Realistic Military & Tactical Sleeves
        "black_combat_sleeve",
        "olive_drab_tactical",
        "coyote_tan_tactical",
        "navy_seal_tactical",
        "multicam_tactical",
        "urban_night_camo",
        "alpine_winter_camo",
        "carbon_kevlar_sleeve",
        # Pro Esports Compression Sleeves
        "pro_obsidian_gold",
        "pro_crimson_ops",
        "pro_cobalt_ops",
        "pro_emerald_ops",
    ]

    for s in styles:
        rgb = render_realistic_sleeve(s, w, h, orig_rgb)
        write_tga(os.path.join(OUT_TGA, f"{s}.tga"), w, h, rgb)
        build_preview_mdl(base_bytes, os.path.join(OUT_MDL, f"{s}.mdl"), rgb, w, h)

    print(f"DONE! Generated {len(styles)} realistic anatomical sleeve/tattoo skins.")


if __name__ == "__main__":
    main()
