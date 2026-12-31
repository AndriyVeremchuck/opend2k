"""Pinned star port geometry used by the Harkonnen building generator.

Import it through harkonnen_kit so later changes to the top-level Atreides generator
do not alter these parts. Build with tools/models/harkonnen_star_port.py.
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import atreides_kit as K  # noqa: E402

KEY = "ATREIDES_STAR_PORT"
P = dict(
    c=(-0.5, 10.0), r=40.0, wall=9.5, wall_h=11.5, pit=1.0, gate=(2.0, -34.0), gate_h=5.0, ecc=5.0, sun_el=46.0, sh_az=55.0,
)
LIGHTS = [(-8.0, 15.0), (-2.0, 7.0), (8.0, 9.0), (4.0, 17.0), (-12.0, 5.0), (12.0, 19.0), (0.0, 23.0), (-4.0, -1.0)]


def copper_dome(main, name, p, r, z, k=0.5):
    main.append(K.house(K.cyl(f"{name}_collar", p, r + 1.6, z - 0.4, z + 1.4, "HOUSE", 20), k))
    main.append(K.dome(name, p, r, z + 1.2, r * 0.95, "copper", 20))
    main.append(K.cyl(f"{name}_tip", p, r * 0.22, z + 1.0 + r * 0.9, z + 1.6 + r * 0.95, "orange", 8))


def build(damaged=False):
    main = []
    c, r, w, wh = P["c"], P["r"], P["wall"], P["wall_h"]
    # the pit (centre c, radius ri) and its wall: a crescent - thick and tall round the north, running out to nothing
    # at the south-west and south-east (an eccentric ring: the outer circle's centre lies `ecc` north of the pit's)
    ci = c
    co = (c[0], c[1] + P["ecc"])
    ri = r - w
    main.append(K.cyl("foot", ci, ri + 1.4, 0.0, 1.2, "foot", 64))
    main.append(K.loop_ring("wall", [(co, r, 0.0), (co, r - 1.2, wh - 0.6), (co, r - 2.2, wh), (ci, ri + 1.2, wh), (ci, ri, wh - 1.2), (ci, ri, 0.0)], "stone", 64))
    main.append(K.arc("wall_lip", ci, ri - 0.4, ri + 1.8, -12.0, 192.0, wh - 0.1, wh + 0.7, "roof", 40))
    for k in range(11):
        a = 15.0 + 15.0 * k
        main.append(K.beam(f"wall_rib{k}", K.polar(co, r - 2.6, a, wh + 0.25), K.polar(ci, ri + 1.6, a, wh + 0.25), 1.1, 0.5, "stone_dk" if k % 2 else "block_dk"))
    # the pit: near-black floor, radial girders (pale where the sun reaches them, round the south), rings
    main.append(K.cyl("pit_floor", ci, ri + 0.2, 0.0, P["pit"], "burnt", 64))
    for k in range(12):
        a = 15.0 + 30.0 * k
        south = 180.0 < a < 360.0
        main.append(K.beam(f"girder{k}", K.polar(ci, 7.0, a, P["pit"] + 0.5), K.polar(ci, ri - 0.4, a, P["pit"] + 0.5), 4.0 if south else 2.0, 1.0,
                           ("stone" if k % 2 else "roof2") if south else "block_dk", 0.15))
    main.append(K.arc("pit_ring_s", ci, 22.0, 24.0, 185.0, 355.0, P["pit"], P["pit"] + 1.3, "block_dk", 24))
    main.append(K.arc("pit_ring_n", ci, 21.0, 24.0, -5.0, 185.0, P["pit"], P["pit"] + 1.3, "tank", 24))
    main.append(K.arc("pit_arc_w", ci, ri - 5.0, ri - 2.5, 120.0, 200.0, P["pit"], P["pit"] + 1.6, "stone", 16))      # the pale arc inside the west wall
    main.append(K.cyl("pit_hub", ci, 7.0, P["pit"], P["pit"] + 1.2, "burnt", 24))
    for i, p in enumerate(LIGHTS):
        main.append(K.cyl(f"light_socket{i}", p, 1.0, P["pit"], P["pit"] + 0.5, "recess", 8))
    # ---- on the wall: domes, blocks (positions read off the ruler sheet)
    p = (-34.0, 28.0)
    main.append(K.cyl("dome_w_drum", p, 11.0, 0.0, wh + 1.0, "wall", 24))
    main.append(K.dome("dome_w", p, 10.4, wh + 0.8, 9.0, "white", 24))
    main.append(K.house(K.arc("dome_w_crescent", p, 10.6, 12.2, 110.0, 250.0, wh - 1.0, wh + 1.6, "HOUSE", 10), 0.75))
    copper_dome(main, "dome_n", (-20.0, 49.0), 4.8, wh + 1.5)
    copper_dome(main, "dome_ne", (28.0, 43.0), 9.2, wh + 1.5)
    p = (4.0, 45.0)
    main.append(K.cyl("dome_c_drum", p, 9.0, 0.0, wh + 1.2, "wall", 20))
    main.append(K.dome("dome_c", p, 8.2, wh + 1.0, 6.6, "roof", 20))
    for i, q in enumerate(((26.0, 27.0), (33.0, 20.0))):
        main.append(K.obox(f"east_block{i}", q, 130.0, 4.8, 4.0, 0.0, wh + 2.0 - i, "white", 0.6, 0.9))
        main.append(K.house(K.obox(f"east_panel{i}", (q[0] - 2.4, q[1] - 2.8), 130.0, 3.2, 0.5, wh - 4.0 - i, wh + 0.5 - i, "HOUSE", 0.1), 0.8))
    main.append(K.obox("ne_block", (40.0, 36.0), 100.0, 8.0, 5.0, 0.0, wh + 3.0, "block_dk", 0.6, 0.9))
    main.append(K.house(K.obox("west_band", (-39.0, 12.0), 105.0, 5.0, 2.6, 0.0, 6.0, "HOUSE", 0.4), 0.45))
    main.extend(K.rocks("rock_w", (-34.0, 4.0), 4.0, 5, 4))
    # ---- the gate house at the south: a low rounded cream block with two copper domes under house-colour caps
    g = P["gate"]
    gh = P["gate_h"]
    main.append(K.cyl("gate_round", (g[0], g[1] + 2.0), 17.0, 0.0, gh, "roof", 32, 15.0))
    main.append(K.box("gate", g[0] - 19.0, g[0] + 19.0, g[1] + 2.0, g[1] + 10.0, 0.0, gh + 1.0, "roof2", 1.2, 0.92))
    main.append(K.cyl("gate_step", (g[0], g[1] - 2.0), 13.0, 0.0, 2.0, "stone", 28, 12.0))
    for i, x in enumerate((-8.0, 8.0)):
        q = (g[0] + x - 2.0, g[1] + 1.0)
        copper_dome(main, f"gate_dome{i}", q, 4.8, gh + 0.2)
        main.append(K.house(K.dome(f"gate_dome{i}_cap", q, 2.6, gh + 3.6, 2.2, "HOUSE", 12), 0.5))
    main.extend(K.vent("gate_vent", (g[0], g[1] - 14.0), 0.0, 3.0, 1.6, 4.0))
    main.extend(K.rocks("rock_s", (g[0] - 15.0, g[1] - 12.0), 5.0, 3, 5))
    # ---- fence arcs outside the pit, south-west and south-east
    for i, (a0, a1) in enumerate(((196.0, 234.0), (312.0, 353.0))):
        for j, rr in enumerate((ri + 11.0, ri + 15.0, ri + 19.0)):
            main.append(K.arc(f"fence{i}_{j}", ci, rr, rr + 2.4, a0 + 3.0 * j, a1 - 3.0 * j, 0.0, 2.0, "stone" if j % 2 == 0 else "stone_dk", 8, 0.2))
    c = ci
    rm = ri + 4.0
    if damaged:
        K.scorch(main, (c[0] - 6.0, c[1] + 4.0), 12.0, P["pit"] + 1.4, 3, 9)
        K.hole(main, [], K.polar(c, rm, 150.0), 5.5, wh + 0.4, 4, depth=2.0, panel=("stone", "roof2"), rib="steel_dk")
        K.hole(main, [], K.polar(c, rm, 60.0), 5.0, wh + 0.4, 5, depth=2.0, panel=("stone", "roof2"), rib="steel_dk")
        K.scorch(main, (4.0, 45.0), 5.0, wh + 7.8, 6, 4)
        K.wall_gash(main, (g[0] + 6.0, g[1] - 13.2), 0.0, 5.0, 1.0, 4.5, 7)
    return dict(nodes=dict(main=main))


def dot_frames():
    grn, red, amb = (60, 230, 80), (240, 70, 50), (250, 200, 60)
    cols = [grn, grn, amb, grn, grn, red, grn, amb]
    out = []
    for fk, n in enumerate((1, 2, 3, 4, 6, 6, 6, 1)):
        out.append([[i, cols[i]] for i in range(n)])
    return out


if __name__ == "__main__":
    K.run(KEY, build, spec=lambda: dict(anim="dots", dots=[(x, y, P["pit"] + 0.6) for (x, y) in LIGHTS], dot_frames=dot_frames(), dot_radius=0.7,
                                flags=dict(shadow_azimuth=P["sh_az"], sun_elevation=P["sun_el"], fill=(0.3, 90.0, 35.0), sky_strength=0.09, sun_strength=4.0)), P=P)
