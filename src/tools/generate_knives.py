#!/usr/bin/env python3
"""
Pure-Python CS2 Knife 3D Model Sculptor & StudioMDL v10 Rebuilder.
Builds 6 real custom 3D knife geometries on top of CS 1.6's authentic hands/arms:
  - karambit    (curved tiger-claw blade + hollow 3D finger ring)
  - butterfly   (balisong blade + 2 articulated handles on bone[39]/bone[40])
  - m9_bayonet  (wide Bowie clip-point + 7 real sawback teeth + guard ring)
  - talon       (curved claw + 5 serrated spine notches + oversized finger ring)
  - skeleton    (spear-point kunai + real see-through center oval hole + rear ring)
  - stiletto    (slim handle + S-guard + articulated folding blade on bone[39])

Generates default + 24 vivid CS2 finishes for every knife type (150 MDLs total)
in cstrike/models/skins/knife_<type>/<finish>.mdl and a silhouette verification PNG.
"""

import math
import os
import struct
import sys
import zlib

THIS_DIR = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, THIS_DIR)
import generate_skins as gs

ROOT_DIR = os.path.abspath(os.path.join(THIS_DIR, "..", ".."))
MODELS_DIR = os.path.join(ROOT_DIR, "cstrike", "models")
DONOR_MDL = os.path.join(MODELS_DIR, "v_knife.mdl")
SKINS_DIR = os.path.join(MODELS_DIR, "skins")
SCRATCH_DIR = r"C:\Users\yufdm\.gemini\antigravity\brain\f6d477ae-554c-4900-99c0-c92ebea796bf\scratch"

TEX_W = 512
TEX_H = 256


def align4(buf):
    rem = len(buf) & 3
    if rem:
        buf.extend(b"\x00" * (4 - rem))


def v_sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def v_add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def v_cross(a, b):
    return (
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0],
    )


def v_norm(a):
    l = math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])
    if l < 1e-8:
        return (1.0, 0.0, 0.0)
    return (a[0] / l, a[1] / l, a[2] / l)


class MeshBuilder:
    """Builds watertight 3D triangle meshes with bone bindings & UV coordinates.
    Coordinate convention matches v_knife.mdl bone[38]:
      +Z = UP along blade, -Y = FORWARD (edge), +Y = BACKWARD (spine), +-X = blade thickness.
    """

    def __init__(self, bone_pivots=None):
        self.verts = []       # [(x, y, z, bone_idx), ...]
        self.norms = []       # [(nx, ny, nz, bone_idx), ...]
        self.tris = []        # [(v0, v1, v2, uv0, uv1, uv2, nidx), ...]
        self.raw_tris = []    # world/bone38 positions for silhouette preview
        self.bone_pivots = bone_pivots or {}

    def _to_bone_local(self, pt, bone):
        if bone in self.bone_pivots:
            p = self.bone_pivots[bone]
            return (pt[0] - p[0], pt[1] - p[1], pt[2] - p[2])
        return pt

    def _uv_for_pt(self, pt, uv_mode="blade"):
        # Map (Y, Z) cleanly onto [0.02..0.98] x [0.02..0.46] (blade) or [0.52..0.96] (handle)
        _, y, z = pt
        if uv_mode == "handle":
            u = gs.clamp((z + 2.5) / 6.5, 0.03, 0.97)
            v = gs.clamp(0.74 + y * 0.14, 0.52, 0.96)
        elif uv_mode == "trim":
            u = gs.clamp((z + 2.5) / 15.0, 0.03, 0.97)
            v = gs.clamp(0.90 + y * 0.04, 0.84, 0.97)
        elif uv_mode == "blade_rev":
            # Reverse-grip curved claws sweep from bolster (y~0, z~-1) to tip (y~-6.5, z~+1.8)
            u = gs.clamp((-y - 0.1) / 6.4, 0.03, 0.97)
            v = gs.clamp(0.26 - (z + 0.5) * 0.08, 0.03, 0.47)
        else:
            # Blade occupies top half of texture so skin gradients & patterns sweep dramatically
            u = gs.clamp((z - 2.2) / 11.2 + (-y) * 0.045, 0.03, 0.97)
            v = gs.clamp(0.24 + y * 0.038, 0.03, 0.47)
        return (int(u * (TEX_W - 1)), int(v * (TEX_H - 1)))

    def add_tri(self, p0, p1, p2, bone=38, uv_mode="blade", uv0=None, uv1=None, uv2=None):
        e1 = v_sub(p1, p0)
        e2 = v_sub(p2, p0)
        n = v_cross(e1, e2)
        if n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-10:
            return
        n = v_norm(n)
        # Bias blade/trim normals gently upward (+Z) so neither side ever goes pitch-black under single-sun GoldSrc lighting
        if uv_mode in ("blade", "blade_rev", "trim"):
            n = v_norm((n[0], n[1] - 0.20, n[2] + 0.45))

        lp0 = self._to_bone_local(p0, bone)
        lp1 = self._to_bone_local(p1, bone)
        lp2 = self._to_bone_local(p2, bone)

        i0 = len(self.verts); self.verts.append((lp0[0], lp0[1], lp0[2], bone))
        i1 = len(self.verts); self.verts.append((lp1[0], lp1[1], lp1[2], bone))
        i2 = len(self.verts); self.verts.append((lp2[0], lp2[1], lp2[2], bone))
        ni = len(self.norms); self.norms.append((n[0], n[1], n[2], bone))

        t0 = uv0 if uv0 is not None else self._uv_for_pt(p0, uv_mode)
        t1 = uv1 if uv1 is not None else self._uv_for_pt(p1, uv_mode)
        t2 = uv2 if uv2 is not None else self._uv_for_pt(p2, uv_mode)

        self.tris.append((i0, i1, i2, t0, t1, t2, ni))
        self.raw_tris.append((p0, p1, p2, bone, uv_mode))

    def add_quad(self, p0, p1, p2, p3, bone=38, uv_mode="blade"):
        self.add_tri(p0, p1, p2, bone=bone, uv_mode=uv_mode)
        self.add_tri(p0, p2, p3, bone=bone, uv_mode=uv_mode)

    def add_ring_torus(self, center, outer_r, inner_r, half_x, segs=18, bone=38, uv_mode="trim"):
        """Hollow 3D finger ring lying in the Y-Z plane (hole along X axis)."""
        cx, cy, cz = center
        for i in range(segs):
            a0 = (2.0 * math.pi * i) / segs
            a1 = (2.0 * math.pi * (i + 1)) / segs
            c0, s0 = math.cos(a0), math.sin(a0)
            c1, s1 = math.cos(a1), math.sin(a1)

            op0_r = (cx + half_x, cy + outer_r * c0, cz + outer_r * s0)
            op1_r = (cx + half_x, cy + outer_r * c1, cz + outer_r * s1)
            ip0_r = (cx + half_x, cy + inner_r * c0, cz + inner_r * s0)
            ip1_r = (cx + half_x, cy + inner_r * c1, cz + inner_r * s1)

            op0_l = (cx - half_x, cy + outer_r * c0, cz + outer_r * s0)
            op1_l = (cx - half_x, cy + outer_r * c1, cz + outer_r * s1)
            ip0_l = (cx - half_x, cy + inner_r * c0, cz + inner_r * s0)
            ip1_l = (cx - half_x, cy + inner_r * c1, cz + inner_r * s1)

            # Right face (+X)
            self.add_quad(ip0_r, op0_r, op1_r, ip1_r, bone=bone, uv_mode=uv_mode)
            # Left face (-X)
            self.add_quad(op0_l, ip0_l, ip1_l, op1_l, bone=bone, uv_mode=uv_mode)
            # Outer rim
            self.add_quad(op0_r, op0_l, op1_l, op1_r, bone=bone, uv_mode=uv_mode)
            # Inner bore
            self.add_quad(ip0_l, ip0_r, ip1_r, ip1_l, bone=bone, uv_mode=uv_mode)

    def add_box(self, x0, x1, y0, y1, z0, z1, bone=38, uv_mode="handle"):
        p000 = (x0, y0, z0); p100 = (x1, y0, z0)
        p010 = (x0, y1, z0); p110 = (x1, y1, z0)
        p001 = (x0, y0, z1); p101 = (x1, y0, z1)
        p011 = (x0, y1, z1); p111 = (x1, y1, z1)
        self.add_quad(p100, p110, p111, p101, bone=bone, uv_mode=uv_mode)  # +X
        self.add_quad(p010, p000, p001, p011, bone=bone, uv_mode=uv_mode)  # -X
        self.add_quad(p110, p010, p011, p111, bone=bone, uv_mode=uv_mode)  # +Y
        self.add_quad(p000, p100, p101, p001, bone=bone, uv_mode=uv_mode)  # -Y
        self.add_quad(p001, p101, p111, p011, bone=bone, uv_mode=uv_mode)  # +Z
        self.add_quad(p010, p110, p100, p000, bone=bone, uv_mode=uv_mode)  # -Z

    def add_extruded_blade_profile(self, spine_pts, edge_pts, half_thick, bone=38, uv_mode="blade", sharp_edge=True, cap_start=True):
        """Builds a beveled 3D blade lofted between matching spine_pts and edge_pts lists.
        Last point can converge to a single sharp tip!
        """
        n = len(spine_pts)
        assert n == len(edge_pts) and n >= 2

        for i in range(n - 1):
            s0 = spine_pts[i];   s1 = spine_pts[i + 1]
            e0 = edge_pts[i];    e1 = edge_pts[i + 1]
            ht0 = half_thick[i]; ht1 = half_thick[i + 1]
            et0 = 0.015 if sharp_edge else ht0
            et1 = 0.015 if sharp_edge else ht1

            # Mid-ridge line gives realistic hollow-grind / saber bevel shading!
            m0 = (0.0, s0[0] * 0.45 + e0[0] * 0.55, s0[1] * 0.45 + e0[1] * 0.55)
            m1 = (0.0, s1[0] * 0.45 + e1[0] * 0.55, s1[1] * 0.45 + e1[1] * 0.55)

            sr0 = (ht0, s0[0], s0[1]); sl0 = (-ht0, s0[0], s0[1])
            sr1 = (ht1, s1[0], s1[1]); sl1 = (-ht1, s1[0], s1[1])
            mr0 = (ht0 * 1.12, m0[1], m0[2]); ml0 = (-ht0 * 1.12, m0[1], m0[2])
            mr1 = (ht1 * 1.12, m1[1], m1[2]); ml1 = (-ht1 * 1.12, m1[1], m1[2])
            er0 = (et0, e0[0], e0[1]); el0 = (-et0, e0[0], e0[1])
            er1 = (et1, e1[0], e1[1]); el1 = (-et1, e1[0], e1[1])

            # Right side (+X) upper & lower bevels
            self.add_quad(sr0, sr1, mr1, mr0, bone=bone, uv_mode=uv_mode)
            self.add_quad(mr0, mr1, er1, er0, bone=bone, uv_mode=uv_mode)
            # Left side (-X) upper & lower bevels
            self.add_quad(sl0, ml0, ml1, sl1, bone=bone, uv_mode=uv_mode)
            self.add_quad(ml0, el0, el1, ml1, bone=bone, uv_mode=uv_mode)
            # Spine flat back
            self.add_quad(sl0, sl1, sr1, sr0, bone=bone, uv_mode=uv_mode)
            # Sharp edge seam
            self.add_quad(er0, er1, el1, el0, bone=bone, uv_mode=uv_mode)

        if cap_start:
            s0, e0, ht0 = spine_pts[0], edge_pts[0], half_thick[0]
            self.add_quad(
                (-ht0, s0[0], s0[1]), (ht0, s0[0], s0[1]),
                (ht0 * 0.5, e0[0], e0[1]), (-ht0 * 0.5, e0[0], e0[1]),
                bone=bone, uv_mode=uv_mode
            )

    def add_extruded_strip(self, outer_pts, inner_pts, half_thick, bone=38, uv_mode="handle", cap_ends=True):
        """Extrudes a rectangular cross-section ribbon between outer_pts and inner_pts."""
        n = len(outer_pts)
        for i in range(n - 1):
            o0, o1 = outer_pts[i], outer_pts[i + 1]
            n0, n1 = inner_pts[i], inner_pts[i + 1]
            hx0 = half_thick[i] if isinstance(half_thick, (list, tuple)) else half_thick
            hx1 = half_thick[i + 1] if isinstance(half_thick, (list, tuple)) else half_thick

            or0 = (hx0, o0[0], o0[1]); ol0 = (-hx0, o0[0], o0[1])
            or1 = (hx1, o1[0], o1[1]); ol1 = (-hx1, o1[0], o1[1])
            ir0 = (hx0, n0[0], n0[1]); il0 = (-hx0, n0[0], n0[1])
            ir1 = (hx1, n1[0], n1[1]); il1 = (-hx1, n1[0], n1[1])

            self.add_quad(or0, or1, ir1, ir0, bone=bone, uv_mode=uv_mode)
            self.add_quad(ol0, il0, il1, ol1, bone=bone, uv_mode=uv_mode)
            self.add_quad(ol0, ol1, or1, or0, bone=bone, uv_mode=uv_mode)
            self.add_quad(ir0, ir1, il1, il0, bone=bone, uv_mode=uv_mode)

        if cap_ends:
            hx0 = half_thick[0] if isinstance(half_thick, (list, tuple)) else half_thick
            hxe = half_thick[-1] if isinstance(half_thick, (list, tuple)) else half_thick
            self.add_quad((-hx0, outer_pts[0][0], outer_pts[0][1]), (hx0, outer_pts[0][0], outer_pts[0][1]),
                          (hx0, inner_pts[0][0], inner_pts[0][1]), (-hx0, inner_pts[0][0], inner_pts[0][1]),
                          bone=bone, uv_mode=uv_mode)
            self.add_quad((hxe, outer_pts[-1][0], outer_pts[-1][1]), (-hxe, outer_pts[-1][0], outer_pts[-1][1]),
                          (-hxe, inner_pts[-1][0], inner_pts[-1][1]), (hxe, inner_pts[-1][0], inner_pts[-1][1]),
                          bone=bone, uv_mode=uv_mode)

    def add_cylinder_z(self, cy, z0, z1, ry0, rx0, ry1, rx1, segs=12, bone=38, uv_mode="handle"):
        for i in range(segs):
            a0 = (2.0 * math.pi * i) / segs
            a1 = (2.0 * math.pi * (i + 1)) / segs
            p00 = (rx0 * math.cos(a0), cy + ry0 * math.sin(a0), z0)
            p10 = (rx0 * math.cos(a1), cy + ry0 * math.sin(a1), z0)
            p01 = (rx1 * math.cos(a0), cy + ry1 * math.sin(a0), z1)
            p11 = (rx1 * math.cos(a1), cy + ry1 * math.sin(a1), z1)
            self.add_quad(p00, p10, p11, p01, bone=bone, uv_mode=uv_mode)
            # Caps
            self.add_tri((0.0, cy, z0), p10, p00, bone=bone, uv_mode=uv_mode)
            self.add_tri((0.0, cy, z1), p01, p11, bone=bone, uv_mode=uv_mode)


# --- 6 Sculpted CS2 Knife Builders ---

def build_karambit():
    mb = MeshBuilder()
    # TRUE CS2 REVERSE GRIP aligned directly to CS 1.6 right-hand finger coordinates in bone[38]:
    #   Index finger passes cleanly through (0.0, -0.55, +2.00)
    #   Palm/curled fingers hold the grip from Z=+1.50 down to Z=-1.05
    #   Claw blade exits BOTTOM of fist (-Y forward/left toward crosshair) and hooks LEFT & UP!
    ring_center = (0.0, -0.55, 2.00)
    mb.add_ring_torus(center=ring_center, outer_r=1.05, inner_r=0.62, half_x=0.24, segs=22, bone=38, uv_mode="trim")

    # Ergonomic curved handle seated snugly inside the curled fingers
    h_outer = [
        (0.32, 1.48), (0.62, 0.85), (0.68, 0.15), (0.56, -0.55), (0.34, -1.10)
    ]
    h_inner = [
        (-0.55, 1.38), (-0.40, 0.72), (-0.36, 0.05), (-0.50, -0.60), (-0.76, -1.05)
    ]
    mb.add_extruded_strip(h_outer, h_inner, 0.34, bone=38, uv_mode="handle")
    # Bolster collar at bottom blade exit
    mb.add_box(-0.38, 0.38, -0.82, 0.36, -1.20, -0.82, bone=38, uv_mode="trim")

    # Iconic crescent Tiger-Claw blade sweeping forward-left (-Y) and UP (+Z) toward crosshair
    arc_cy, arc_cz = -2.25, 2.45
    spine_pts = []
    edge_pts = []
    ht = []
    steps = 18
    for i in range(steps + 1):
        t = i / steps
        ang = -0.96 - t * 1.98  # -55 deg -> -168 deg (convex outer bottom, concave razor upper edge)
        r_spine = 4.18 + 0.55 * math.sin(t * math.pi * 0.90)
        sy = arc_cy + r_spine * math.cos(ang)
        sz = arc_cz + r_spine * math.sin(ang)
        width = 1.55 * (1.0 - t ** 1.32) + 0.02
        r_edge = max(0.3, r_spine - width)
        ey = arc_cy + r_edge * math.cos(ang - 0.03)
        ez = arc_cz + r_edge * math.sin(ang - 0.03)
        if i == steps:
            ey, ez = sy, sz
        spine_pts.append((sy, sz))
        edge_pts.append((ey, ez))
        ht.append(0.22 * (1.0 - 0.75 * t) + 0.02)

    mb.add_extruded_blade_profile(spine_pts, edge_pts, ht, bone=38, uv_mode="blade_rev", sharp_edge=True)
    return mb, {39: (0.0, 0.0, 0.0), 40: (0.0, 0.0, 0.0)}


def build_butterfly():
    piv_a = (0.0, 0.34, 3.25)   # Safe handle pivot (+Y side)
    piv_b = (0.0, -0.34, 3.25)  # Bite handle pivot (-Y side)
    mb = MeshBuilder(bone_pivots={39: piv_a, 40: piv_b})

    # Slim machined blade tang & dual pivot horns (bone 38)
    mb.add_box(-0.20, 0.20, -0.68, 0.68, 2.95, 3.62, bone=38, uv_mode="trim")
    # 12-segment sleek CS2 Butterfly recurve blade (bone 38, Z = 3.58..11.80)
    spine_pts = [
        (0.52, 3.58), (0.60, 4.35), (0.66, 5.20), (0.62, 6.10),
        (0.56, 7.05), (0.50, 7.95), (0.42, 8.85), (0.30, 9.70),
        (0.16, 10.45), (-0.02, 11.15), (-0.22, 11.80)
    ]
    edge_pts = [
        (-0.50, 3.58), (-0.38, 4.35), (-0.44, 5.20), (-0.60, 6.10),
        (-0.70, 7.05), (-0.68, 7.95), (-0.60, 8.85), (-0.48, 9.70),
        (-0.36, 10.45), (-0.26, 11.15), (-0.22, 11.80)
    ]
    ht = [0.18, 0.18, 0.17, 0.17, 0.16, 0.15, 0.13, 0.11, 0.08, 0.05, 0.015]
    mb.add_extruded_blade_profile(spine_pts, edge_pts, ht, bone=38, uv_mode="blade", sharp_edge=True)

    # Compact machined pivot screw heads
    mb.add_box(-0.28, 0.28, 0.22, 0.46, 3.13, 3.37, bone=38, uv_mode="trim")
    mb.add_box(-0.28, 0.28, -0.46, -0.22, 3.13, 3.37, bone=38, uv_mode="trim")

    # Safe Handle (bone 39, slim ergonomic balisong channel tucked cleanly in palm)
    s_outer = [(0.56, 3.30), (0.64, 2.25), (0.62, 1.05), (0.56, -0.15), (0.48, -1.25), (0.38, -2.10)]
    s_inner = [(0.10, 3.30), (0.12, 2.25), (0.10, 1.05), (0.08, -0.15), (0.06, -1.25), (0.03, -2.10)]
    mb.add_extruded_strip(s_outer, s_inner, 0.24, bone=39, uv_mode="handle")
    mb.add_box(-0.27, 0.27, 0.08, 0.58, -2.20, -1.72, bone=39, uv_mode="trim")

    # Bite Handle (bone 40, slim ergonomic balisong channel)
    b_outer = [(-0.56, 3.30), (-0.64, 2.25), (-0.62, 1.05), (-0.56, -0.15), (-0.48, -1.25), (-0.38, -2.10)]
    b_inner = [(-0.10, 3.30), (-0.12, 2.25), (-0.10, 1.05), (-0.08, -0.15), (-0.06, -1.25), (-0.03, -2.10)]
    mb.add_extruded_strip(b_outer, b_inner, 0.24, bone=40, uv_mode="handle")
    mb.add_box(-0.27, 0.27, -0.58, -0.08, -2.20, -1.72, bone=40, uv_mode="trim")

    return mb, {39: piv_a, 40: piv_b}


def build_m9_bayonet():
    mb = MeshBuilder()
    # Tactical ribbed cylindrical handle + heavy pommel
    mb.add_cylinder_z(0.0, -2.10, -1.55, 0.72, 0.44, 0.68, 0.42, segs=12, bone=38, uv_mode="trim")
    for k in range(5):
        z0 = -1.50 + k * 0.90
        mb.add_cylinder_z(0.0, z0, z0 + 0.66, 0.66, 0.42, 0.66, 0.42, segs=12, bone=38, uv_mode="handle")
        mb.add_cylinder_z(0.0, z0 + 0.66, z0 + 0.90, 0.56, 0.36, 0.56, 0.36, segs=12, bone=38, uv_mode="trim")

    # Heavy steel crossguard + barrel muzzle ring on +Y side
    mb.add_box(-0.46, 0.46, -1.75, 1.65, 3.12, 3.68, bone=38, uv_mode="trim")
    mb.add_ring_torus(center=(0.0, 1.48, 3.40), outer_r=0.72, inner_r=0.42, half_x=0.26, segs=16, bone=38, uv_mode="trim")

    # Wide Bowie clip-point blade (Z = 3.65..13.05)
    spine_pts = [
        (0.82, 3.65), (0.86, 6.20), (0.86, 8.80), (0.82, 10.35), (0.18, 11.70), (-0.38, 13.05)
    ]
    edge_pts = [
        (-0.92, 3.65), (-0.98, 6.20), (-0.98, 8.80), (-0.94, 10.45), (-0.72, 11.80), (-0.38, 13.05)
    ]
    ht = [0.24, 0.24, 0.23, 0.20, 0.12, 0.02]
    mb.add_extruded_blade_profile(spine_pts, edge_pts, ht, bone=38, uv_mode="blade", sharp_edge=True)

    # 7 real 3D serrated sawback teeth along +Y spine
    for k in range(7):
        zb = 4.65 + k * 0.72
        zt = zb + 0.50
        p0 = (0.82, zb); p1 = (1.30, zb + 0.20); p2 = (0.82, zt)
        hx = 0.16
        mb.add_tri((hx, p0[0], p0[1]), (hx, p2[0], p2[1]), (hx, p1[0], p1[1]), bone=38, uv_mode="blade")
        mb.add_tri((-hx, p0[0], p0[1]), (-hx, p1[0], p1[1]), (-hx, p2[0], p2[1]), bone=38, uv_mode="blade")
        mb.add_quad((hx, p0[0], p0[1]), (hx, p1[0], p1[1]), (-hx, p1[0], p1[1]), (-hx, p0[0], p0[1]), bone=38, uv_mode="blade")
        mb.add_quad((hx, p1[0], p1[1]), (hx, p2[0], p2[1]), (-hx, p2[0], p2[1]), (-hx, p1[0], p1[1]), bone=38, uv_mode="blade")

    return mb, {39: (0.0, 0.0, 0.0), 40: (0.0, 0.0, 0.0)}


def build_talon():
    mb = MeshBuilder()
    # TRUE CS2 REVERSE GRIP aligned directly to CS 1.6 right-hand finger coordinates in bone[38]:
    ring_center = (0.0, -0.55, 2.00)
    mb.add_ring_torus(center=ring_center, outer_r=1.14, inner_r=0.66, half_x=0.25, segs=22, bone=38, uv_mode="trim")

    # Contoured ivory/polymer grip with finger choils inside the fist
    h_outer = [
        (0.36, 1.48), (0.68, 0.80), (0.74, 0.08), (0.62, -0.60), (0.38, -1.14)
    ]
    h_inner = [
        (-0.56, 1.38), (-0.42, 0.72), (-0.36, 0.02), (-0.52, -0.65), (-0.80, -1.08)
    ]
    mb.add_extruded_strip(h_outer, h_inner, 0.35, bone=38, uv_mode="handle")
    mb.add_box(-0.40, 0.40, -0.86, 0.40, -1.24, -0.85, bone=38, uv_mode="trim")

    # Wide aggressive reverse-grip crescent Talon claw curving forward-left & UP
    arc_cy, arc_cz = -2.40, 2.55
    spine_pts = []
    edge_pts = []
    ht = []
    steps = 18
    for i in range(steps + 1):
        t = i / steps
        ang = -0.95 - t * 2.02
        r_spine = 4.42 + 0.65 * math.sin(t * math.pi * 0.90)
        sy = arc_cy + r_spine * math.cos(ang)
        sz = arc_cz + r_spine * math.sin(ang)
        width = 1.78 * (1.0 - t ** 1.25) + 0.02
        r_edge = max(0.3, r_spine - width)
        ey = arc_cy + r_edge * math.cos(ang - 0.03)
        ez = arc_cz + r_edge * math.sin(ang - 0.03)
        if i == steps:
            ey, ez = sy, sz
        spine_pts.append((sy, sz))
        edge_pts.append((ey, ez))
        ht.append(0.23 * (1.0 - 0.72 * t) + 0.02)

    mb.add_extruded_blade_profile(spine_pts, edge_pts, ht, bone=38, uv_mode="blade_rev", sharp_edge=True)

    # 5 signature Talon serrated spine teeth projecting radially outward along lower convex spine
    for idx in [3, 5, 7, 9, 11]:
        sy, sz = spine_pts[idx]
        ny, nz = spine_pts[idx + 1]
        my, mz = 0.5 * (sy + ny), 0.5 * (sz + nz)
        oy, oz = my - arc_cy, mz - arc_cz
        ln = math.sqrt(oy * oy + oz * oz) + 1e-6
        oy, oz = oy / ln, oz / ln
        p0 = (sy, sz)
        p1 = (my + oy * 0.58, mz + oz * 0.58)
        p2 = (ny, nz)
        hx = 0.16
        mb.add_tri((hx, p0[0], p0[1]), (hx, p2[0], p2[1]), (hx, p1[0], p1[1]), bone=38, uv_mode="blade_rev")
        mb.add_tri((-hx, p0[0], p0[1]), (-hx, p1[0], p1[1]), (-hx, p2[0], p2[1]), bone=38, uv_mode="blade_rev")
        mb.add_quad((hx, p0[0], p0[1]), (hx, p1[0], p1[1]), (-hx, p1[0], p1[1]), (-hx, p0[0], p0[1]), bone=38, uv_mode="blade_rev")
        mb.add_quad((hx, p1[0], p1[1]), (hx, p2[0], p2[1]), (-hx, p2[0], p2[1]), (-hx, p1[0], p1[1]), bone=38, uv_mode="blade_rev")

    return mb, {39: (0.0, 0.0, 0.0), 40: (0.0, 0.0, 0.0)}


def build_skeleton():
    mb = MeshBuilder()
    # Rear hollow 3D finger ring (iconic Skeleton Knife tail ring!)
    mb.add_ring_torus(center=(0.0, 0.0, -1.55), outer_r=1.18, inner_r=0.72, half_x=0.22, segs=20, bone=38, uv_mode="trim")
    # Slim skeletonized grip tang
    g_outer = [(0.52, -0.45), (0.62, 1.15), (0.54, 2.65), (0.68, 3.35)]
    g_inner = [(-0.52, -0.45), (-0.62, 1.15), (-0.54, 2.65), (-0.68, 3.35)]
    mb.add_extruded_strip(g_outer, g_inner, 0.24, bone=38, uv_mode="handle")

    # Symmetrical spear-point kunai blade with REAL see-through oval cutout in center!
    # Built as two clean arched strips (spine-side wall + edge-side wall) meeting at base & tip!
    outer_r = []
    inner_r = []
    outer_l = []
    inner_l = []
    steps = 12
    for i in range(steps + 1):
        t = i / steps
        z = 3.35 + t * 8.65  # 3.35..12.0
        # Symmetrical leaf/kunai width profile
        w_out = 1.48 * math.sin(min(1.0, t * 0.88 + 0.12) * math.pi)
        if i == steps:
            w_out = 0.02
        elif i == 0:
            w_out = 0.72
        # Center oval hole spans t in [0.18..0.72]
        if 0.18 <= t <= 0.72:
            ht = (t - 0.18) / (0.72 - 0.18)
            w_in = 0.56 * math.sin(ht * math.pi)
        else:
            w_in = 0.0

        outer_r.append((w_out, z))
        inner_r.append((w_in, z))
        outer_l.append((-w_out, z))
        inner_l.append((-w_in, z))

    ht_arr = [0.22 * (1.0 - 0.75 * (i / steps)) + 0.02 for i in range(steps + 1)]
    mb.add_extruded_strip(outer_r, inner_r, ht_arr, bone=38, uv_mode="blade")
    mb.add_extruded_strip(inner_l, outer_l, ht_arr, bone=38, uv_mode="blade")
    return mb, {39: (0.0, 0.0, 0.0), 40: (0.0, 0.0, 0.0)}


def build_stiletto():
    piv_blade = (0.0, 0.0, 3.35)
    mb = MeshBuilder(bone_pivots={39: piv_blade})

    # Slim contoured Italian handle (bone 38)
    h_outer = [(0.50, -1.95), (0.60, -0.50), (0.58, 1.40), (0.52, 3.15)]
    h_inner = [(-0.50, -1.95), (-0.56, -0.50), (-0.56, 1.40), (-0.52, 3.15)]
    mb.add_extruded_strip(h_outer, h_inner, 0.28, bone=38, uv_mode="handle")
    mb.add_box(-0.32, 0.32, -0.54, 0.54, -2.25, -1.85, bone=38, uv_mode="trim")

    # Iconic S-curved Stiletto crossguard bolster (bone 38)
    mb.add_box(-0.34, 0.34, -1.45, 1.45, 3.12, 3.55, bone=38, uv_mode="trim")
    mb.add_box(-0.34, 0.34, 1.15, 1.60, 3.40, 3.92, bone=38, uv_mode="trim")
    mb.add_box(-0.34, 0.34, -1.60, -1.15, 2.75, 3.25, bone=38, uv_mode="trim")

    # Articulated slender needle-point dagger blade (bone 39, snaps open!)
    spine_pts = [(0.38, 3.35), (0.34, 6.20), (0.28, 9.00), (0.16, 11.15), (0.0, 12.60)]
    edge_pts  = [(-0.38, 3.35), (-0.34, 6.20), (-0.28, 9.00), (-0.16, 11.15), (0.0, 12.60)]
    ht = [0.18, 0.16, 0.13, 0.08, 0.015]
    mb.add_extruded_blade_profile(spine_pts, edge_pts, ht, bone=39, uv_mode="blade", sharp_edge=True)
    return mb, {39: piv_blade, 40: (0.0, 0.0, 0.0)}


KNIFE_BUILDERS = {
    "karambit":   build_karambit,
    "butterfly":  build_butterfly,
    "m9_bayonet": build_m9_bayonet,
    "talon":      build_talon,
    "skeleton":   build_skeleton,
    "stiletto":   build_stiletto,
}


# --- Procedural 256x256 Metallic Knife Luma + Factory Default Finish ---

def build_knife_base_luma():
    """High-detail 512x256 PBR-baked metallic knife luma map:
    - v < 0.50: Hollow-grind bevel, mirror razor edge, anisotropic brushed steel & fuller groove
    - 0.50..0.84: Carbon-fiber tactical handle with machined rivets
    - v >= 0.84: Machined gunmetal titanium bolster/ring/pivot trim
    """
    lumas = [0.5] * (TEX_W * TEX_H)
    for y in range(TEX_H):
        v = y / (TEX_H - 1)
        for x in range(TEX_W):
            u = x / (TEX_W - 1)
            if v < 0.50:
                # Mirror-polished razor cutting edge along v < 0.08
                edge_glint = max(0.0, 1.0 - v / 0.08) * 0.38
                # Recessed hollow-grind fuller groove along v = 0.26..0.34
                fuller = -0.22 * math.exp(-((v - 0.30) / 0.045) ** 2) * (1.0 if 0.08 < u < 0.82 else 0.0)
                # Primary bevel ridge highlight
                ridge = 0.24 * math.exp(-((v - 0.16) / 0.09) ** 2)
                # Fine anisotropic brushed steel grain
                brush = 0.055 * math.sin(u * 95.0 + v * 16.0) + 0.03 * math.sin(y * 1.9)
                # Subtle specular sweep along blade length
                sheen = 0.12 * math.sin(u * 6.5 + v * 4.0)
                lumas[y * TEX_W + x] = gs.clamp(0.44 + edge_glint + ridge + fuller + brush + sheen)
            elif v < 0.84:
                # Diagonal carbon-fiber weave on handles
                weave = 0.09 * ((((x // 3) + (y // 3)) & 1) - 0.5) + 0.05 * ((((x // 6) - (y // 6)) & 1) - 0.5)
                contour = 0.22 * (1.0 - abs(v - 0.67) * 3.2)
                lumas[y * TEX_W + x] = gs.clamp(0.28 + contour + weave)
            else:
                # Brushed titanium pivot/guard/ring trim
                lumas[y * TEX_W + x] = gs.clamp(0.50 + 0.26 * math.sin(u * 32.0 + v * 8.0))
    return lumas


KNIFE_HANDLE_ACCENTS = {
    "doppler_emerald":     "#76FF03",
    "gamma_doppler":       "#00FFA6",
    "doppler_sapphire":    "#00D4FF",
    "doppler_ruby":        "#FF2244",
    "doppler_black_pearl": "#9D4EDD",
    "fade":                "#FFB703",
    "marble_fade":         "#FF4D6D",
    "tiger_tooth":         "#FFC300",
    "lore":                "#F5C542",
    "slaughter":           "#E63946",
    "crimson_web":         "#D90429",
    "case_hardened":       "#38BDF8",
    "autotronic":          "#FF2A3C",
    "ultraviolet":         "#8B5CF6",
    "damascus_steel":      "#CBD5E1",
    "blue_steel":          "#64748B",
    "gold_arabesque":      "#FFD166",
    "printstream":         "#E2E8F0",
    "asiimov":             "#FF6B1A",
    "hyper_beast":         "#FF2E93",
    "neo_noir":            "#EC4899",
    "blaze":               "#FF7B00",
    "carbon_stealth":      "#F5A623",
    "whiteout":            "#E2E8F0",
}


def build_pro_knife_finish(sname, sfn, lumas):
    """Compose a realistic multi-material 512x256 CS2 knife texture:
    - Blade (v < 0.50): 160-color high-contrast metallic skin finish
    - Handles (0.50..0.84): Matte carbon-black titanium + glowing neon inlay stripe!
    - Trim (v >= 0.84): Brushed dark gunmetal steel
    """
    raw_px, raw_pal = sfn(TEX_W, TEX_H, lumas)

    # Extract 160 blade colors with metallic brightness floor so blades never look pitch black
    blade_pal = []
    for i in range(160):
        src_i = min(255, int(round(i * 255.0 / 159.0)))
        r = min(255, int(raw_pal[src_i * 3] * 1.18 + 18))
        g = min(255, int(raw_pal[src_i * 3 + 1] * 1.18 + 18))
        b = min(255, int(raw_pal[src_i * 3 + 2] * 1.18 + 20))
        blade_pal.append((r, g, b))

    # 48 matte carbon-black handle colors (indices 160..207)
    carbon_lo = gs.hex_rgb("#0B0E14")
    carbon_hi = gs.hex_rgb("#2C3545")
    handle_pal = []
    for i in range(48):
        t = i / 47.0
        rgb = gs.lerp_rgb(carbon_lo, carbon_hi, t)
        handle_pal.append((gs.clamp255(rgb[0] * 255), gs.clamp255(rgb[1] * 255), gs.clamp255(rgb[2] * 255)))

    # 32 glowing accent inlay colors for the handle channel (indices 208..239)
    acc_rgb = gs.hex_rgb(KNIFE_HANDLE_ACCENTS.get(sname, "#F5A623"))
    accent_pal = []
    for i in range(32):
        t = i / 31.0
        rgb = gs.shade_rgb(acc_rgb, 0.35 + 0.65 * t, ambient=0.35, boost=1.25)
        accent_pal.append((gs.clamp255(rgb[0] * 255), gs.clamp255(rgb[1] * 255), gs.clamp255(rgb[2] * 255)))

    # 16 brushed gunmetal trim colors for pivots/guard/ring (indices 240..255)
    trim_lo = gs.hex_rgb("#1B212C")
    trim_hi = gs.hex_rgb("#8896AB")
    trim_pal = []
    for i in range(16):
        t = i / 15.0
        rgb = gs.lerp_rgb(trim_lo, trim_hi, t)
        trim_pal.append((gs.clamp255(rgb[0] * 255), gs.clamp255(rgb[1] * 255), gs.clamp255(rgb[2] * 255)))

    full_pal = gs.pack_palette(blade_pal + handle_pal + accent_pal + trim_pal)
    out = bytearray(TEX_W * TEX_H)

    for y in range(TEX_H):
        v = y / (TEX_H - 1)
        row = y * TEX_W
        if v < 0.50:
            for x in range(TEX_W):
                idx = row + x
                out[idx] = min(159, (raw_px[idx] * 159) // 255)
        elif v < 0.84:
            in_stripe = (0.655 < v < 0.688)
            for x in range(TEX_W):
                u = x / (TEX_W - 1)
                idx = row + x
                l = gs.clamp(lumas[idx] + gs.make_dither(x, y, 0.025))
                if in_stripe and (0.14 < u < 0.86):
                    # Glowing accent inlay strip down the handle channel (like CS2 Butterfly!)
                    out[idx] = 208 + min(31, int(l * 31))
                else:
                    # Matte carbon-black handle scale
                    out[idx] = 160 + min(47, int(l * 47))
        else:
            for x in range(TEX_W):
                idx = row + x
                l = gs.clamp(lumas[idx] + gs.make_dither(x, y, 0.025))
                out[idx] = 240 + min(15, int(l * 15))

    return bytes(out), full_pal


def gen_factory_steel(w, h, lumas):
    blade_lo = gs.hex_rgb("#525B6B")
    blade_hi = gs.hex_rgb("#DCE4F0")
    grip_lo = gs.hex_rgb("#1E222A")
    grip_hi = gs.hex_rgb("#3C4452")
    pal = []
    for i in range(160):
        t = i / 159.0
        rgb = gs.lerp_rgb(blade_lo, blade_hi, t)
        pal.append((gs.clamp255(rgb[0] * 255), gs.clamp255(rgb[1] * 255), gs.clamp255(rgb[2] * 255)))
    for i in range(96):
        t = i / 95.0
        rgb = gs.lerp_rgb(grip_lo, grip_hi, t)
        pal.append((gs.clamp255(rgb[0] * 255), gs.clamp255(rgb[1] * 255), gs.clamp255(rgb[2] * 255)))
    out = bytearray(w * h)
    idx = 0
    for y in range(h):
        v = y / max(1, h - 1)
        for x in range(w):
            l = gs.clamp(lumas[idx] + gs.make_dither(x, y, 0.03))
            if v < 0.50:
                out[idx] = min(159, int(l * 159))
            else:
                out[idx] = 160 + min(95, int(l * 95))
            idx += 1
    return bytes(out), gs.pack_palette(pal)


# --- StudioMDL v10 Binary Rebuilder (41 Bones + Preserved Hand Meshes + Custom Knife Mesh) ---

def rebuild_knife_mdl(donor, internal_name, mb, pivots, tex_pixels, tex_pal):
    # Parse donor header
    numbones, boneidx = struct.unpack_from("<2i", donor, 140)
    numctrl, ctrlidx = struct.unpack_from("<2i", donor, 148)
    numhb, hbidx = struct.unpack_from("<2i", donor, 156)
    numseq, seqidx = struct.unpack_from("<2i", donor, 164)
    numsg, sgidx = struct.unpack_from("<2i", donor, 172)
    numtex, texidx, texdataidx = struct.unpack_from("<3i", donor, 180)
    numskinref, numskinfam, skinidx = struct.unpack_from("<3i", donor, 192)
    numbody, bodyidx = struct.unpack_from("<2i", donor, 204)

    assert numbones == 39, f"Expected 39 bones in donor, got {numbones}"
    assert numtex == 4, f"Expected 4 textures in donor, got {numtex}"

    out = bytearray(donor[:244])  # Start with exact donor header

    # 1. Bones (39 donor + 2 articulated child bones = 41)
    new_boneidx = len(out)
    out.extend(donor[boneidx:boneidx + numbones * 112])

    for bname, piv in [("KnifePartA", pivots[39]), ("KnifePartB", pivots[40])]:
        entry = bytearray(112)
        nb = bname.encode("ascii")[:31]
        entry[0:len(nb)] = nb
        struct.pack_into("<2i", entry, 32, 38, 0)         # parent=38, flags=0
        struct.pack_into("<6i", entry, 40, -1, -1, -1, -1, -1, -1)  # bonecontrollers
        struct.pack_into("<6f", entry, 64, piv[0], piv[1], piv[2], 0.0, 0.0, 0.0)
        struct.pack_into("<6f", entry, 88, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        out.extend(entry)
    new_numbones = 41

    # 2. Bone controllers & hitboxes (copy verbatim)
    align4(out)
    new_ctrlidx = len(out)
    if numctrl > 0:
        out.extend(donor[ctrlidx:ctrlidx + numctrl * 24])
    align4(out)
    new_hbidx = len(out)
    out.extend(donor[hbidx:hbidx + numhb * 32])

    # 3. Sequence animation blocks (insert 2 empty mstudioanim_t entries & shift offsets +24!)
    seq_anim_starts = []
    for s in range(numseq):
        so = seqidx + s * 176
        seq_anim_starts.append(struct.unpack_from("<i", donor, so + 124)[0])

    new_anim_offsets = []
    for s in range(numseq):
        align4(out)
        new_anim_offsets.append(len(out))
        a_start = seq_anim_starts[s]
        a_end = seq_anim_starts[s + 1] if s + 1 < numseq else seqidx

        # Copy 39 mstudioanim_t entries (12 bytes each), shifting non-zero offsets by +24
        for b in range(numbones):
            ao = a_start + b * 12
            offs = list(struct.unpack_from("<6H", donor, ao))
            for j in range(6):
                if offs[j] != 0:
                    new_o = offs[j] + 24
                    assert new_o < 65535, f"Anim offset overflow in seq {s} bone {b}"
                    offs[j] = new_o
            out.extend(struct.pack("<6H", *offs))
        # Append 2 zeroed mstudioanim_t entries for bone[39] and bone[40]
        out.extend(b"\x00" * 24)
        # Copy the raw RLE animation payload verbatim
        out.extend(donor[a_start + numbones * 12:a_end])

    # 4. Sequence descriptors (update animindex)
    align4(out)
    new_seqidx = len(out)
    seq_block = bytearray(donor[seqidx:seqidx + numseq * 176])
    for s in range(numseq):
        struct.pack_into("<i", seq_block, s * 176 + 124, new_anim_offsets[s])
    out.extend(seq_block)

    # 5. Sequence groups
    align4(out)
    new_sgidx = len(out)
    out.extend(donor[sgidx:sgidx + numsg * 104])

    # 6. Bodyparts, model, vertices, normals, meshes
    # Parse donor body[0] / model[0]
    d_bname = donor[bodyidx:bodyidx + 64]
    d_nummodels, d_base, d_modelidx = struct.unpack_from("<3i", donor, bodyidx + 64)
    moff = d_modelidx
    d_mname = donor[moff:moff + 64]
    d_mtype, d_bnd, d_nummesh, d_meshidx, d_numverts, d_vinfo, d_vidx, d_numnorms, d_ninfo, d_nidx, d_numgrp, d_grpidx = struct.unpack_from("<if10i", donor, moff + 64)

    # Copy donor hand vertices + append sculpted knife vertices
    align4(out)
    new_vinfo = len(out)
    out.extend(donor[d_vinfo:d_vinfo + d_numverts])
    out.extend(bytes(v[3] for v in mb.verts))

    align4(out)
    new_ninfo = len(out)
    out.extend(donor[d_ninfo:d_ninfo + d_numnorms])
    out.extend(bytes(n[3] for n in mb.norms))

    align4(out)
    new_vidx = len(out)
    out.extend(donor[d_vidx:d_vidx + d_numverts * 12])
    for vx, vy, vz, _ in mb.verts:
        out.extend(struct.pack("<3f", vx, vy, vz))

    align4(out)
    new_nidx = len(out)
    out.extend(donor[d_nidx:d_nidx + d_numnorms * 12])
    for nx, ny, nz, _ in mb.norms:
        out.extend(struct.pack("<3f", nx, ny, nz))

    new_numverts = d_numverts + len(mb.verts)
    new_numnorms = d_numnorms + len(mb.norms)

    # Build mesh[0] trivert stream (cmd=3 per triangle)
    align4(out)
    new_m0_triidx = len(out)
    for i0, i1, i2, t0, t1, t2, ni in mb.tris:
        out.extend(struct.pack("<h", 3))
        out.extend(struct.pack("<4h", d_numverts + i0, d_numnorms + ni, t0[0], t0[1]))
        out.extend(struct.pack("<4h", d_numverts + i1, d_numnorms + ni, t1[0], t1[1]))
        out.extend(struct.pack("<4h", d_numverts + i2, d_numnorms + ni, t2[0], t2[1]))
    out.extend(struct.pack("<h", 0))

    # Copy donor hand mesh[1..3] trivert streams verbatim
    mesh_entries = []
    mesh_entries.append((len(mb.tris), new_m0_triidx, 0, len(mb.norms), 0))
    for mi in range(1, d_nummesh):
        mioff = d_meshidx + mi * 20
        m_numtris, m_triidx, m_skinref, m_numnorms, m_normidx = struct.unpack_from("<5i", donor, mioff)
        # Measure exact byte length of trivert command stream
        pos = m_triidx
        while True:
            cmd = struct.unpack_from("<h", donor, pos)[0]
            pos += 2
            if cmd == 0:
                break
            pos += abs(cmd) * 8
        align4(out)
        new_mtri = len(out)
        out.extend(donor[m_triidx:pos])
        mesh_entries.append((m_numtris, new_mtri, m_skinref, m_numnorms, m_normidx))

    align4(out)
    new_meshidx = len(out)
    for me in mesh_entries:
        out.extend(struct.pack("<5i", *me))

    align4(out)
    new_modelidx = len(out)
    out.extend(d_mname)
    out.extend(struct.pack("<if10i", d_mtype, 18.0, d_nummesh, new_meshidx,
                           new_numverts, new_vinfo, new_vidx,
                           new_numnorms, new_ninfo, new_nidx, 0, 0))

    align4(out)
    new_bodyidx = len(out)
    out.extend(d_bname)
    out.extend(struct.pack("<3i", d_nummodels, d_base, new_modelidx))

    # 7. Textures (keep hand textures 1,2,3 verbatim; replace texture 0 with 256x256 knifeskin.bmp)
    align4(out)
    new_texidx = len(out)
    tex_headers_pos = new_texidx
    out.extend(b"\x00" * (numtex * 80))

    align4(out)
    new_skinidx = len(out)
    out.extend(donor[skinidx:skinidx + numskinref * numskinfam * 2])

    align4(out)
    new_texdataidx = len(out)

    # tex[0]: custom 256x256 knifeskin.bmp
    t0_data_pos = len(out)
    out.extend(tex_pixels)
    out.extend(tex_pal)
    t0_name = b"knifeskin.bmp"
    struct.pack_into("<64s4i", out, tex_headers_pos + 0,
                     t0_name, 0, TEX_W, TEX_H, t0_data_pos)

    # tex[1..3]: copy verbatim from donor (view_glove, view_finger, view_skin)
    for ti in range(1, numtex):
        to = texidx + ti * 80
        tname = donor[to:to + 64]
        tflags, tw, th, tidx = struct.unpack_from("<4i", donor, to + 64)
        tsize = tw * th + 768
        align4(out)
        new_tpos = len(out)
        out.extend(donor[tidx:tidx + tsize])
        out[tex_headers_pos + ti * 80:tex_headers_pos + ti * 80 + 64] = tname
        struct.pack_into("<4i", out, tex_headers_pos + ti * 80 + 64, tflags, tw, th, new_tpos)

    # 8. Finalize header
    inb = internal_name.encode("ascii")[:63]
    out[8:72] = inb + b"\x00" * (64 - len(inb))
    struct.pack_into("<i", out, 72, len(out))
    struct.pack_into("<2i", out, 140, new_numbones, new_boneidx)
    struct.pack_into("<2i", out, 148, numctrl, new_ctrlidx)
    struct.pack_into("<2i", out, 156, numhb, new_hbidx)
    struct.pack_into("<2i", out, 164, numseq, new_seqidx)
    struct.pack_into("<2i", out, 172, numsg, new_sgidx)
    struct.pack_into("<3i", out, 180, numtex, new_texidx, new_texdataidx)
    struct.pack_into("<3i", out, 192, numskinref, numskinfam, new_skinidx)
    struct.pack_into("<2i", out, 204, numbody, new_bodyidx)
    return out


# --- Fast Silhouette Verification Sheet ---

def write_silhouette_png(results, out_path):
    """Draw a 3x2 grid showing Y-Z side profile of all 6 sculpted 3D knives."""
    cw, ch = 320, 260
    W, H = cw * 3, ch * 2
    img = bytearray([14, 18, 26] * (W * H))

    def put_px(x, y, r, g, b):
        if 0 <= x < W and 0 <= y < H:
            i = (y * W + x) * 3
            img[i] = r; img[i + 1] = g; img[i + 2] = b

    def draw_line(x0, y0, x1, y1, r, g, b):
        dx = abs(x1 - x0); dy = abs(y1 - y0)
        steps = max(1, int(max(dx, dy)))
        for s in range(steps + 1):
            t = s / steps
            put_px(int(x0 + (x1 - x0) * t), int(y0 + (y1 - y0) * t), r, g, b)

    colors = {
        "blade": (245, 178, 60),
        "handle": (95, 175, 255),
        "trim": (220, 228, 242),
    }

    for idx, (name, mb) in enumerate(results):
        gx = (idx % 3) * cw
        gy = (idx // 3) * ch
        # Border
        for x in range(gx + 2, gx + cw - 2):
            put_px(x, gy + 2, 48, 60, 78)
            put_px(x, gy + ch - 3, 48, 60, 78)
        for y in range(gy + 2, gy + ch - 2):
            put_px(gx + 2, y, 48, 60, 78)
            put_px(gx + cw - 3, y, 48, 60, 78)

        # Auto-scale Y-Z (blade forward = left, up = up)
        ys = [-p[1] for tri in mb.raw_tris for p in tri[:3]]
        zs = [p[2] for tri in mb.raw_tris for p in tri[:3]]
        y_lo, y_hi = min(ys), max(ys)
        z_lo, z_hi = min(zs), max(zs)
        span = max(y_hi - y_lo, z_hi - z_lo, 1.0)
        scale = min(cw - 56, ch - 56) / span
        ym = 0.5 * (y_lo + y_hi)
        zm = 0.5 * (z_lo + z_hi)

        def proj(p):
            sx = gx + cw * 0.5 + (-p[1] - ym) * scale
            sy = gy + ch * 0.5 - (p[2] - zm) * scale
            return (sx, sy)

        for p0, p1, p2, bone, mode in mb.raw_tris:
            r, g, b = colors.get(mode, (200, 200, 200))
            if bone == 39:
                r, g, b = (255, 95, 110)
            elif bone == 40:
                r, g, b = (90, 235, 155)
            q0, q1, q2 = proj(p0), proj(p1), proj(p2)
            draw_line(q0[0], q0[1], q1[0], q1[1], r, g, b)
            draw_line(q1[0], q1[1], q2[0], q2[1], r, g, b)
            draw_line(q2[0], q2[1], q0[0], q0[1], r, g, b)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw = bytearray()
    stride = W * 3
    for y in range(H):
        raw.append(0)
        raw.extend(img[y * stride:(y + 1) * stride])
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    with open(out_path, "wb") as f:
        f.write(png)


def main():
    donor = open(DONOR_MDL, "rb").read()
    base_luma = build_knife_base_luma()

    # Pre-generate all 25 finishes once (default factory steel + 24 CS2 multi-material skins)
    finishes = [("default", gen_factory_steel(TEX_W, TEX_H, base_luma))]
    for sname, sfn in gs.KNIFE_SKINS:
        finishes.append((sname, build_pro_knife_finish(sname, sfn, base_luma)))
    print(f"Precomputed {len(finishes)} {TEX_W}x{TEX_H} PBR-baked multi-material knife finishes.")

    silhouettes = []
    total = 0
    for kname, builder_fn in KNIFE_BUILDERS.items():
        mb, pivots = builder_fn()
        silhouettes.append((kname, mb))
        out_dir = os.path.join(SKINS_DIR, f"knife_{kname}")
        os.makedirs(out_dir, exist_ok=True)

        # Build template MDL once with default texture, then stamp each finish fast
        tmpl = rebuild_knife_mdl(donor, f"v_knife_{kname}.mdl", mb, pivots, finishes[0][1][0], finishes[0][1][1])
        numtex, texidx = struct.unpack_from("<2i", tmpl, 180)
        t0_data_pos = struct.unpack_from("<i", tmpl, texidx + 76)[0]
        pix_size = TEX_W * TEX_H

        for fname, (px, pal) in finishes:
            buf = bytearray(tmpl)
            buf[t0_data_pos:t0_data_pos + pix_size] = px
            buf[t0_data_pos + pix_size:t0_data_pos + pix_size + 768] = pal
            dst = os.path.join(out_dir, f"{fname}.mdl")
            with open(dst, "wb") as f:
                f.write(buf)
            gs.validate_mdl(dst, len(tmpl))
            total += 1

        print(f"OK knife_{kname:10s}: {len(finishes)} MDLs | tris={len(mb.tris):4d} | size={len(tmpl):6d} bytes | bones=41")

    sil_path = os.path.join(SCRATCH_DIR, "knives_silhouettes.png")
    write_silhouette_png(silhouettes, sil_path)
    print(f"DONE! Built & validated {total} custom 3D knife MDLs. Silhouettes -> {sil_path}")


if __name__ == "__main__":
    main()
