#!/usr/bin/env python3
"""
CS16_rushVORTEX Agent / Character Model Pack Generator.
Creates playable T & CT character models in a single shared folder:
  - cstrike/models/skins/agents/
Includes:
  - All 8 classic/original CS 1.6 default agents (from player_backup_orig)
  - 6 Pro/Tactical editions of the classic CS 1.6 agents
  - All 9 high-detail Anime & CSO tactical characters
  - 12 stylized color editions (preserving realistic faces/skin tones)
Total: 35 distinct playable character models usable on ANY T or CT slot!
"""

import os
import shutil
import struct

THIS_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.abspath(os.path.join(THIS_DIR, "..", ".."))
PLAYER_DIR = os.path.join(ROOT_DIR, "cstrike", "models", "player")
ORIG_PLAYER_DIR = os.path.join(ROOT_DIR, "cstrike", "models", "player_backup_orig")
OUT_AGENTS = os.path.join(ROOT_DIR, "cstrike", "models", "skins", "agents")
OLD_T = os.path.join(ROOT_DIR, "cstrike", "models", "skins", "agents_t")
OLD_CT = os.path.join(ROOT_DIR, "cstrike", "models", "skins", "agents_ct")


def clamp255(v):
    iv = int(round(v))
    return 0 if iv < 0 else (255 if iv > 255 else iv)


def recolor_outfit_mdl(src_path, dst_path, tint_rgb, dark_scale=0.65, sat_boost=1.25):
    """Recolor clothing/body palettes in-place while keeping face/head textures untouched."""
    data = bytearray(open(src_path, "rb").read())
    magic, version = struct.unpack_from("<4si", data, 0)
    assert magic == b"IDST" and version == 10, f"Invalid MDL: {src_path}"

    numtex, texidx = struct.unpack_from("<2i", data, 180)
    tr, tg, tb = tint_rgb

    for i in range(numtex):
        off = texidx + i * 80
        tname = data[off:off + 64].split(b"\x00")[0].decode("latin1", "ignore").lower()
        # Preserve face / head / ears textures so characters stay realistic!
        if any(k in tname for k in ("head", "face", "ear")):
            continue

        flags, w, h, tidx = struct.unpack_from("<4i", data, off + 64)
        pal_off = tidx + w * h
        for c in range(256):
            po = pal_off + c * 3
            r = data[po] / 255.0
            g = data[po + 1] / 255.0
            b = data[po + 2] / 255.0
            luma = 0.299 * r + 0.587 * g + 0.114 * b

            # Preserve natural skin-tone pixels inside combined body/face sheets
            is_skin = (r > 0.45 and g > 0.28 and b > 0.18 and r > g > b and (r - b) > 0.10 and (r - g) < 0.35)
            if is_skin:
                continue

            if luma < 0.22:
                nr = r * dark_scale
                ng = g * dark_scale
                nb = b * dark_scale
            else:
                nr = (luma * tr) * sat_boost
                ng = (luma * tg) * sat_boost
                nb = (luma * tb) * sat_boost
            data[po]     = clamp255(nr * 255.0)
            data[po + 1] = clamp255(ng * 255.0)
            data[po + 2] = clamp255(nb * 255.0)

    with open(dst_path, "wb") as f:
        f.write(data)


def main():
    os.makedirs(OUT_AGENTS, exist_ok=True)
    # Clean up old duplicated folders to save ~75 MB
    for old_dir in (OLD_T, OLD_CT):
        if os.path.isdir(old_dir):
            shutil.rmtree(old_dir, ignore_errors=True)

    # 1. Classic / Original CS 1.6 default agents (8 models)
    classic_agents = [
        ("classic_phoenix",     "terror"),
        ("classic_elite_crew",  "leet"),
        ("classic_arctic",      "arctic"),
        ("classic_guerilla",    "guerilla"),
        ("classic_seal_team_6", "urban"),
        ("classic_gsg9",        "gsg9"),
        ("classic_sas",         "sas"),
        ("classic_gign",        "gign"),
    ]

    # 2. Classic CS 1.6 Pro / Tactical Editions (6 models)
    classic_variants = [
        ("classic_phoenix_crimson", "terror", (1.20, 0.22, 0.20)),
        ("classic_elite_gold",      "leet",   (1.12, 0.84, 0.24)),
        ("classic_arctic_cyber",    "arctic", (0.20, 0.88, 1.15)),
        ("classic_sas_stealth",     "sas",    (0.32, 0.36, 0.44)),
        ("classic_gign_cobalt",     "gign",   (0.20, 0.56, 1.22)),
        ("classic_seal_emerald",    "urban",  (0.18, 1.05, 0.56)),
    ]

    # 3. Custom Anime & CSO Tactical characters (9 models)
    custom_agents = [
        ("itachi",        "terror"),
        ("kakashi",       "arctic"),
        ("kisame",        "leet"),
        ("gaara",         "guerilla"),
        ("yuri_classic",  "gign"),
        ("tactical_ct",   "urban"),
        ("tactical_ops",  "sas"),
        ("elite_recon",   "gsg9"),
        ("vip_executive", "vip"),
    ]

    # 4. Stylized Custom Character Editions (12 models)
    custom_variants = [
        ("itachi_crimson_gold",   "terror",   (1.15, 0.28, 0.22)),
        ("itachi_shadow_purple",  "terror",   (0.76, 0.26, 1.18)),
        ("kakashi_shadow_cyber",  "arctic",   (0.20, 0.78, 1.10)),
        ("kakashi_anbu_white",    "arctic",   (1.05, 1.08, 1.12)),
        ("kisame_abyss_blue",     "leet",     (0.18, 0.52, 1.18)),
        ("gaara_desert_gold",     "guerilla", (1.16, 0.82, 0.32)),
        ("yuri_neon_violet",      "gign",     (0.75, 0.32, 1.15)),
        ("yuri_cyber_pink",       "gign",     (1.18, 0.28, 0.74)),
        ("tactical_ct_emerald",   "urban",    (0.18, 1.05, 0.58)),
        ("tactical_ct_crimson",   "urban",    (1.15, 0.24, 0.24)),
        ("tactical_ops_amber",    "sas",      (1.12, 0.76, 0.18)),
        ("vip_obsidian_gold",     "vip",      (0.95, 0.74, 0.25)),
    ]

    total = 0
    for agent_id, src_folder in classic_agents:
        src = os.path.join(ORIG_PLAYER_DIR, src_folder, f"{src_folder}.mdl")
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(OUT_AGENTS, f"{agent_id}.mdl"))
            total += 1

    for agent_id, src_folder, tint in classic_variants:
        src = os.path.join(ORIG_PLAYER_DIR, src_folder, f"{src_folder}.mdl")
        if os.path.exists(src):
            recolor_outfit_mdl(src, os.path.join(OUT_AGENTS, f"{agent_id}.mdl"), tint)
            total += 1

    for agent_id, src_folder in custom_agents:
        src = os.path.join(PLAYER_DIR, src_folder, f"{src_folder}.mdl")
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(OUT_AGENTS, f"{agent_id}.mdl"))
            total += 1

    for agent_id, src_folder, tint in custom_variants:
        src = os.path.join(PLAYER_DIR, src_folder, f"{src_folder}.mdl")
        if os.path.exists(src):
            recolor_outfit_mdl(src, os.path.join(OUT_AGENTS, f"{agent_id}.mdl"), tint)
            total += 1

    print(f"DONE! Generated {total} unique agent models in {OUT_AGENTS}.")


if __name__ == "__main__":
    main()
