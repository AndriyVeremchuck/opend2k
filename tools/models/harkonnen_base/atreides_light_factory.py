"""Pinned light factory geometry used by the Harkonnen building generator.

Import it through harkonnen_kit so later changes to the top-level Atreides generator
do not alter these parts. Build with tools/models/harkonnen_light_factory.py.
"""
import math
import os
import sys

import bmesh

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import atreides_kit as K  # noqa: E402

KEY = "ATREIDES_LIGHT_FACTORY"
P = dict(
    # the three canopies: east end (x, y), west end (x, y); z of the east / west ends
    va=((23.0, 30.0), (-37.0, 19.0)), vb=((25.5, 16.0), (-30.5, 5.0)), vc=((6.5, 5.0), (-30.0, -15.0)),
    z_e=13.0, z_w=0.5, vr=9.2, vh=3.4, east=14.0, leaf=0.1, sun_el=51.0, sh_az=30.0,
    hood_c=(-2.0, 45.0), hood_r=16.25, hood_h=7.0,
    flue0=(-40.0, 46.0), flue1=(-33.0, 42.0),
    ramp=((8.0, 6.0), (40.0, 34.0)),
)


def lerp2(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)


def section(c, n, r, h, z, segs=12, a0=0.0, a1=180.0):
    """Half-ellipse section: centre c (x, y), across direction n (unit), half width r, height h, standing on z."""
    return [(c[0] + n[0] * r * math.cos(math.radians(a0 + (a1 - a0) * i / segs)), c[1] + n[1] * r * math.cos(math.radians(a0 + (a1 - a0) * i / segs)),
             z + h * math.sin(math.radians(a0 + (a1 - a0) * i / segs))) for i in range(segs + 1)]


def loft(name, stations, material, a0=0.0, a1=180.0, dr=0.0):
    """Solid through half-ellipse sections [(c, n, r, h, z)]."""
    bm = bmesh.new()
    K.rings_solid(bm, [section(c, n, r + dr, h + dr, z, 12, a0, a1) for (c, n, r, h, z) in stations])
    return K.new_obj(name, bm, material)


def vault(main, tag, a, b, cap, damaged, seed, ea):
    """One canopy: a ribbed, arched roof strip that climbs steeply from its west foot, flattens towards its crown
    at the east end, and drops in a dark closed end beyond it."""
    r, h = P["vr"], P["vh"]
    L = math.hypot(b[0] - a[0], b[1] - a[1])
    ux, uy = (b[0] - a[0]) / L, (b[1] - a[1]) / L          # east -> west
    n = (-uy, ux)                                          # across (to the south for a westward axis)
    r0 = r

    def rt(t):                                             # leaf-shaped: widest past the middle, narrower at both ends
        return r0 * (0.9 + P["leaf"] * math.sin(math.pi * min(1.0, max(0.0, t)) ** 0.8))

    def zt(t):                                             # height of the strip's underside at t (0 = crown, 1 = west foot)
        return P["z_w"] + (P["z_e"] - P["z_w"]) * math.sqrt(max(0.0, 1.0 - t ** 2.2))
    st = [(lerp2(a, b, t), n, rt(t), h, zt(t)) for t in [i / 14 for i in range(15)]]
    v = loft(f"{tag}_roof", st[4:], "roof")
    main.append(v)
    main.append(loft(f"{tag}_roof_e", st[:5], "stone"))            # the east third: dusty, in the shade of the hood
    main.append(loft(f"{tag}_body", [(c, n, r - 0.5, 0.5, 0.0) for (c, n, r, h, z) in st[5:]] , "stone_dk"))
    nrib = max(3, int(round(L / 10.0)))
    for i in range(1, nrib):                               # brown ribs between the panels
        t = i / nrib
        d = 0.45 / L
        main.append(loft(f"{tag}_rib{i}", [(lerp2(a, b, t - d), n, rt(t), h, zt(t - d)), (lerp2(a, b, t + d), n, rt(t), h, zt(t + d))], "rim", dr=0.3))
    main.append(K.house(loft(f"{tag}_trim", st[:14], "HOUSE", 0.0, 20.0, 0.35), 0.62))     # house trim on the south-east edge
    main.append(loft(f"{tag}_edge", st, "rim", 172.0, 180.0, 0.25))
    # the dark east end dropping to the ground
    est = []
    for i in range(7):
        d = ea * i / 6
        est.append(((a[0] - ux * d, a[1] - uy * d), n, r - 0.4 * i / 6, h, P["z_e"] * math.cos(math.pi / 2 * (i / 6) ** 1.3) - 0.2))
    main.append(loft(f"{tag}_east", est, "block_dk"))
    if cap:                                                # a pale house-colour cap on the west end
        main.append(K.house(K.dome(f"{tag}_cap", (b[0] - 1.0, b[1]), r * 0.62, 0.0, P["z_w"] + h * 0.9, "HOUSE", 14), 0.75))
    else:
        main.append(K.dome(f"{tag}_cap", (b[0] - 1.0, b[1]), r * 0.62, 0.0, P["z_w"] + h * 0.9, "white", 14))
    if damaged:
        def zf(x, y):
            t = ((x - a[0]) * (b[0] - a[0]) + (y - a[1]) * (b[1] - a[1])) / (L * L)
            s_ = ((x - a[0]) * n[0] + (y - a[1]) * n[1])
            return zt(min(1.0, max(0.0, t))) + h * math.sqrt(max(0.05, 1 - min(1.0, abs(s_) / r) ** 2))
        for k, t in enumerate((0.3, 0.7) if seed % 2 else (0.5,)):
            K.hole(main, [v], lerp2(a, b, t), 4.2, zf, seed * 5 + k, depth=3.5, cut_up=10.0)
        K.scorch(main, lerp2(a, b, 0.15), 4.0, zf, seed + 40, 4)


def build(damaged=False):
    base, main = [], []
    # ---- base frame: exit ramp, boulders
    r0, r1 = P["ramp"]
    base.append(K.beam("ramp", (r0[0], r0[1], 0.6), (r1[0], r1[1], 0.6), 7.0, 1.2, "floor", 0.2))
    for i in range(6):
        p = lerp2(r0, r1, (i + 0.5) / 6)
        base.append(K.obox(f"ramp_bar{i}", p, math.degrees(math.atan2(r1[1] - r0[1], r1[0] - r0[0])) + 90.0, 3.2, 0.35, 1.1, 1.5, "steel_dk"))
    base.extend(K.rocks("rock_ne", (40.0, 48.0), 11.0, 3, 8, 0.9))
    base.extend(K.rocks("rock_sw", (-41.0, -14.0), 8.0, 5, 7))
    base.append(K.obox("ramp_plate", (-22.0, -18.0), 35.0, 6.0, 3.0, 0.0, 1.5, "white", 0.2))
    # ---- the three vaults
    vault(main, "va", *P["va"], True, damaged, 1, P["east"])
    vault(main, "vb", *P["vb"], True, damaged, 2, P["east"] * 0.5)
    vault(main, "vc", *P["vc"], False, damaged, 3, P["east"] * 0.35)
    # the house-colour spine across the valleys
    def zc(t):
        return P["z_w"] + (P["z_e"] - P["z_w"]) * math.sqrt(1.0 - t ** 2.2) + P["vh"] - 1.6
    m0, m1, m2 = lerp2(*P["va"], 0.47), lerp2(*P["vb"], 0.36), lerp2(*P["vc"], 0.12)
    main.append(K.house(K.beam("spine0", (m0[0], m0[1], zc(0.47)), (m1[0], m1[1], zc(0.36)), 8.0, 3.4, "HOUSE", 0.2), 0.7))
    main.append(K.house(K.beam("spine1", (m1[0], m1[1], zc(0.36) - 0.4), (m2[0], m2[1], zc(0.12) - 0.4), 6.5, 3.0, "HOUSE", 0.2), 0.6))
    # ---- the dark hood behind, tower, lamp
    hc = P["hood_c"]
    main.append(K.cyl("hood_wall", hc, P["hood_r"] + 0.5, 0.0, 5.0, "block_dk", 32))
    main.append(K.dome("hood", hc, P["hood_r"], 4.5, P["hood_h"], "tank", 32))
    for i in range(5):
        a = 200.0 + 35.0 * i
        main.append(K.beam(f"hood_rib{i}", K.polar(hc, P["hood_r"] + 0.2, a, 5.0), K.polar(hc, 2.0, a, 4.5 + P["hood_h"]), 0.8, 0.6, "copper_dk"))
    main.append(K.obox("tower", (hc[0] + 6.0, hc[1] + 6.0), 10.0, 3.0, 2.6, 0.0, 17.0, "skirt", 0.3, 0.8))
    main.append(K.obox("tower_head", (hc[0] + 6.0, hc[1] + 6.0), 10.0, 3.6, 3.2, 16.0, 18.5, "copper_dk", 0.2))
    main.extend(K.lamp("tower_lamp", (hc[0] + 11.0, hc[1] + 3.0, 15.0), 1.0, "lamp"))
    main.append(K.obox("lamp_arm", (hc[0] + 9.0, hc[1] + 4.0), -30.0, 3.0, 0.8, 13.0, 14.5, "copper"))
    # ---- flues on the machine block, north-west
    f0, f1 = P["flue0"], P["flue1"]
    main.append(K.obox("flue_block", ((f0[0] + f1[0]) / 2 + 3.0, (f0[1] + f1[1]) / 2 - 6.0), -35.0, 12.0, 7.0, 0.0, 8.5, "stone_dk", 0.5, 0.9))
    for i, f in enumerate((f0, f1)):
        main.append(K.cyl(f"flue{i}", f, 3.4, 0.0, 13.0 - i, "white", 16))
        main.append(K.cyl(f"flue{i}_lip", f, 3.7, 12.0 - i, 13.4 - i, "wall", 16))
        main.append(K.cyl(f"flue{i}_bore", f, 2.2, 12.6 - i, 13.6 - i, "burnt", 12))
    main.append(K.dome("flue_dome", (f1[0] - 5.0, f1[1] - 12.0), 4.2, 6.0, 4.0, "white", 14))
    # ---- brown struts leaning out to the south-east over the ramp
    for i in range(4):
        q = lerp2((16.0, 10.0), (32.0, 18.0), i / 3)
        main.append(K.beam(f"strut{i}", (q[0], q[1], 7.0), (q[0] + 3.5, q[1] - 8.0, 0.3), 2.0, 1.6, "rust", 0.2))
    # machinery under the south vault's east end
    main.append(K.obox("pump", (-4.0, -6.0), 30.0, 5.0, 3.0, 0.0, 5.0, "steel_dk", 0.4))
    main.append(K.house(K.obox("pump_band", (-4.5, -7.0), 30.0, 4.0, 2.0, 4.8, 5.6, "HOUSE", 0.1), 0.4))
    main.extend(K.pipe("pump_pipe", [(1.0, -4.0, 3.0), (6.0, -2.0, 3.0), (6.0, 2.0, 5.0)], 1.2, "copper"))
    if damaged:
        K.scorch(main, hc, 8.0, lambda x, y: 4.5 + P["hood_h"] * math.sqrt(max(0.05, 1 - ((x - hc[0]) ** 2 + (y - hc[1]) ** 2) / P["hood_r"] ** 2)), 50, 5)
        K.scorch(main, (22.0, 12.0), 6.0, 1.2, 51, 5)
    tops = [(f[0], f[1], 13.4 - i) for i, f in enumerate((f0, f1))]
    return dict(nodes=dict(base=base, main=main), anchors=[("fx_flue_0", tops[0], 0.6), ("fx_flue_1", tops[1], 0.5)])


if __name__ == "__main__":
    K.run(KEY, build, spec=lambda: dict(anim="keep", flags=dict(shadow_azimuth=P["sh_az"], sun_elevation=P["sun_el"], fill=(0.3, 90.0, 35.0),
                                                  sky_strength=0.09, sun_strength=4.1)), P=P)
