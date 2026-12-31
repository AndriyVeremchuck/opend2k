"""The bastion, its two interchangeable heads and the field wall. Design units are 1/32 tile, +Y north.

Blender in background, --python tools/models/reimagined_defences.py -- --out STAGING
The live pack must be backed up first. Build the .sides and .lods after exporting the set.
"""

import argparse
import copy
import json
import math
import struct
import sys
from pathlib import Path

import bpy

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import itertools

import combat_tank_v3 as v3  # noqa: E402
from reimagined_industrial import Kit, export, inset, plane, rect  # noqa: E402

WALL, GUN, ROCKET = KEYS = ("WALL", "MEDIUM_GUN_TURRET", "LARGE_GUN_TURRET")
FRAMES = (0, 2, 3, 12, 1, 6, 11, 7, 4, 13, 5, 9, 15, 10, 8, 14)
COMPASS = "wnes"
PAINT = {
    # Lime wash, compacted stone and soft copper against blackened drive parts.
    "chalk": ("eee2c9", 0.63, 0.08, "paint"),
    "block": ("75634f", 0.82, 0.01, "paint"),
    "ashlar": ("ad9678", 0.73, 0.04, "paint"),
    "dust": ("b98956", 0.86, 0.02, "paint"),
    "oxide": ("955532", 0.71, 0.12, "paint"),
    "grout": ("57453b", 0.88, 0.01, "paint"),
    "keel": ("493e34", 0.69, 0.21, "steel"),
    "cast": ("806f5b", 0.64, 0.29, "steel"),
    "bronze": ("ab7040", 0.48, 0.43, "steel"),
    "brass": ("dca259", 0.42, 0.51, "steel"),
    "ochre": ("bc8055", 0.57, 0.20, "paint"),
    "clay": ("edbb84", 0.57, 0.13, "paint"),
    "flint": ("766b5e", 0.62, 0.18, "paint"),
    "ivory": ("c9c4a4", 0.49, 0.15, "paint"),
    "putty": ("b5ab91", 0.54, 0.23, "paint"),
    "iron": ("524e49", 0.54, 0.50, "steel"),
    "steel": ("a19d8e", 0.42, 0.52, "steel"),
    "turned": ("bbb5a0", 0.34, 0.60, "steel"),
    "belt": ("433b36", 0.77, 0.05, "track"),
    "seal": ("272323", 0.74, 0.11, "track"),
    "hole": ("16161a", 0.82, 0.06, "track"),
    "oil": ("302f2a", 0.32, 0.39, "steel"),
    "HOUSE": ("b7b7b7", 0.48, 0.12, "team"),
    "HOUSE_dk": ("848484", 0.52, 0.22, "team"),
    "glass": ("293a37", 0.27, 0.23, "glass"),
    "sight": ("155644", 0.25, 0.16, "glass", 0.37, "67c252"),
    "jade": ("60a339", 0.25, 0.12, "glass", 0.72, "8bd763"),
    "power": ("ffb65b", 0.32, 0.13, "glass", 0.9),
    "safety": ("973622", 0.39, 0.17, "paint"),
    "cap": ("dc7637", 0.43, 0.22, "paint"),
    "status": ("ed6a28", 0.27, 0.11, "glass", 1.35, "ff531c"),
    "sleeve": ("dfd9bb", 0.42, 0.27, "paint"),
    "coal": ("413d39", 0.83, 0.05, "track"),
    "scale": ("6d5440", 0.88, 0.01, "track"),
    "sand": ("bd8958", 0.86, 0, "paint"),
}


# A short mortise, barrel vault and a replaceable coping. All four ends use the same section at x=16.
# Keep the edge faces flat, including in the low-detail meshes. A foot goes into the ground a little.
def arch(x, width, foot, spring, rise, n=10):
    pts = [(x, -width, foot), (x, width, foot)]
    pts.extend((x, width * math.cos(a * math.pi / n), spring + rise * math.sin(a * math.pi / n)) for a in range(n + 1))
    return pts


def barrier(p, start, end, terminal=False, hit=False, tower=False):
    """One continuous structural skin. Only the collars and armour split at expansion joints."""
    reach = end - start
    frame = "coal" if hit else "cast"
    stone = "scale" if hit else "block"
    trim = "keel" if hit else "putty"
    ztop = 2.92
    # The broad battered plinth supports the courses and keeps the foot planted in the dunes.
    p.loft(
        ["grout", "keel", "flint"],
        [plane(rect(start, end, -w, w, 0), h) for w, h in ((7.25, -0.13), (7.25, 0.78), (6.37, 1.52), (5.73, 2.4))],
    )
    for side in (-1, 1):
        for j in range(2):
            here = start + j * reach / 2
            # Individual retaining blocks, with an inset horizontal edge and a bronze drain.
            p.loft(
                "scale" if hit else "grout",
                [
                    plane(
                        rect(
                            here + 0.13,
                            here + reach * 0.5 - 0.13,
                            min(5 * side, side * r),
                            max(5 * side, side * r),
                            0.15,
                        ),
                        h,
                    )
                    for r, h in ((7.66, 0.08), (7.52, 0.83), (6.71, 1.67), (5.84, 2.32))
                ],
            )
            p.box(
                "iron",
                here + 0.64,
                here + reach * 0.5 - 0.64,
                min(7.43 * side, 7.63 * side),
                max(7.43 * side, 7.63 * side),
                0.31,
                0.69,
                0.044,
            )
    p.box(frame, start, end, -5.66, 5.66, 0.91, 2.45)
    p.box("flint", start, end, -6.17, 6.17, 0.94, 1.64)
    for side in (-1, 1):
        for j in range(2):
            x = start + (j + 0.5) * reach / 2
            y = side * 5.32
            p.disc("iron", (x, 2.50), 0.45, y - 0.27, y + 0.27, "y", 8)
            p.disc("turned", (x, 2.50), 0.27, y - 0.32, y + 0.32, "y", 6)
    p.loft("seal", [arch(x, 5.13, 1.77, ztop, 4.12) for x in (start, end)])
    # Bond between cells. Its ends are symmetric and meet at the centre of a rib.
    length = max(1, round(reach / 5.5))
    for j in range(length):
        a = start + j * reach / length
        b = a + reach / length
        unbroken = not hit or j != 0
        if unbroken:
            p.loft(
                stone,
                [
                    arch(a + 0.12, 5.12, 2.36, ztop, 4.00),
                    arch(a + 0.36, 5.39, 2.23, ztop, 4.40),
                    arch(b - 0.36, 5.39, 2.23, ztop, 4.40),
                    arch(b - 0.12, 5.12, 2.36, ztop, 4.00),
                ],
            )
        else:
            p.loft("coal", [arch(x, 5.15, 2.36, ztop, 4.05) for x in (a, b)])
            for y in (-3.4, -1.35, 1.72, 3.2):
                v = ztop + 4.57 - 0.098 * y * y
                p.rod("oxide", (a, y, v), (b - 0.39, y + 0.42, v + 0.57), 0.21, 0.12)
        for side in (-1, 1):
            with p.pose(rot=math.pi / 2 if side == 1 else -math.pi / 2):
                u, v = sorted((-a * side, -b * side))
                p.box(frame, 5.20, 5.46, u + 0.31, v - 0.31, 2.06, 3.4, 0.048, 0.05)
        if (j == 0 and not tower) or (terminal and j == length - 1):
            p.loft("bronze" if not hit else "iron", [arch(x, 5.52, 1.87, ztop, 4.49) for x in (a + 0.35, a + 0.68)])
            p.loft(trim, [arch(x, 5.64, 1.84, ztop, 4.57) for x in (a + 0.58, a + 0.91)])
        if unbroken and b - a > 4.5:
            p.box(frame, a + 1.24, b - 0.69, -1.65, 1.65, ztop + 3.99, ztop + 4.49, 0.07, 0.29)
            p.box(stone, a + 1.55, b - 1.0, -1.34, 1.34, ztop + 4.37, ztop + 4.58, 0.08, 0.23)
    if not terminal:
        p.loft("iron", [arch(x, 5.39, 2.17, ztop, 4.39) for x in (end - 0.24, end)])
        return
    p.loft(
        frame,
        [
            arch(end - 0.75, 5.67, 0.85, ztop, 4.61),
            arch(end - 0.32, 5.64, 0.85, ztop, 4.57),
            arch(end + 0.13, 5.12, 0.95, ztop, 4.0),
        ],
    )
    p.loft("seal", [arch(x, 4.59, 1.45, ztop, 3.58) for x in (end, end + 0.16)])
    p.loft(stone, [arch(x, 4.32, 1.68, ztop, 3.28) for x in (end, end + 0.33)])
    p.disc("iron", (0.0, 4.76), 1.50, end + 0.33, end + 0.52, "x", 8, 0.075)
    p.disc("bronze", (0.0, 4.76), 0.80, end + 0.49, end + 0.69, "x", 8, 0.075)


def fixings(p, z0, z1, radius, count, size, offset=0, tint="turned"):
    for k in range(count):
        a = offset + k * math.tau / count
        p.disc(tint, (radius * math.cos(a), radius * math.sin(a)), size, z0, z1, n=6)


def spall(part, x, y, z, radius, seed, slant=0.32):
    """Impact in an inclined face, in the local frame of the bastion."""
    with part.pose((x, y, z)):
        # Fresh fracture, charred lip, cavity. The rings have corresponding
        # vertices, including deep cuts at the open edge of the casting.
        def lip(depth, extent, ripple):
            ring = []
            for j in range(13):
                angle = math.tau * j / 13
                r = radius * (0.94 + 0.14 * math.sin(3 * angle + seed) + 0.11 * math.cos(7 * angle))
                a, b = r * math.cos(angle) * extent, r * math.sin(angle) * extent
                ring.append((depth - slant * b + ripple * math.cos(5 * angle + 0.33 * seed), a, b))
            return ring

        part.loft(
            ["scale", "ashlar", "coal", "hole"],
            [
                lip(-0.88, 1.10, 0.0),
                lip(0.12, 1.0, 0.092),
                lip(0.32, 0.89, 0.16),
                lip(0.29, 0.64, 0.14),
                lip(0.07, 0.38, 0.04),
            ],
        )

        def point(r, phi):
            y, z = math.cos(phi) * r, math.sin(phi) * r
            return (0.22 - slant * z, y, z)

        for k in range(5):
            phi = 0.76 * seed + math.tau * k / 5
            part.rod("keel", point(radius * 0.83, phi), point(radius * (1.16 + 0.42 * (k % 2)), phi), 0.092, 0.024)


def wreck(p):
    """Shattered coping over a dented reinforcement cage, still fixed to both sockets."""
    p.disc("seal", (0.0, 0.0), 4.93, 4.28, 5.57, n=11)
    p.disc("coal", (0.21, 0.28), 4.23, 5.18, 5.73, n=9)
    for i in range(9):
        with p.pose(rot=i * math.tau / 9):
            c = 0.67 * math.sin(i * 12.7)
            h = 6.1 + 1.6 * math.cos(i * 2.88)
            with p.pose((3.72, 0.0, 4.7), rot=-0.19 + i * 0.038, axis="Y"):
                p.loft(
                    ["oxide", "block"],
                    [
                        plane(rect(a, b, -w, w, 0.21), z)
                        for a, b, w, z in (
                            (-2.03, 1.76, 1.4, -1.47),
                            (-1.68, 1.85, 1.49, 0.62),
                            (-1.16, 1.29, 0.89, h - 3.54),
                        )
                    ],
                )
            if i % 2 == 0:
                p.rod("iron", (1.02, 0, 4.31), (1.81, c, 7.24), 0.20, 0.17)
                p.rod("bronze", (1.81, c, 7.24), (2.77 + c, c, 7.68 + c), 0.17, 0.13)
    for x in (-1.6, 0.22, 1.89):
        p.rod("iron", (x, -3.42, 5.63), (x, 3.54, 6.32), 0.22, 0.19)
    for sgn in (-1.0, 1.0):
        with p.pose(mirror=sgn):
            p.rod("ashlar", (0.32, -2.62, 5.64), (2.62, 2.4, 6.62), 0.70, 0.47)
            p.rod("oxide", (3.53, -3.61, 4.21), (1.62, -2.64, 6.62), 0.51, 0.44)


def wall(kit, hit):
    p = kit.part("main")
    p.box("keel", -6.35, 6.35, -7.21, 7.21, -0.19, 1.50, 0.14, 0.92)
    p.loft(
        "block",
        [
            plane(rect(-w, w, -v, v, 1.22), z)
            for w, v, z in ((6.72, 7.76, 0.04), (6.72, 7.76, 1.09), (5.88, 6.12, 3.98))
        ],
    )
    p.box("grout", -5.86, 5.86, -5.86, 5.86, 1.25, 5.12 if hit else 7.24, 0.12, 0.74)
    p.box("iron", -6.01, 6.01, -6.01, 6.01, 3.19, 4.02, 0.10, 0.63)
    if not hit:
        p.box("keel", -5.62, 5.62, -5.62, 5.62, 6.73, 8.53, 0.12, 0.93)
        p.box("cast", -5.09, 5.09, -5.09, 5.09, 8.12, 9.24, 0.10, 0.95)
    for i, d in enumerate(COMPASS):
        turn = math.pi - i * math.pi / 2
        with p.pose(rot=turn):
            p.box("scale" if hit else "flint", 5.10, 5.95, -4.81, 4.81, 4.36, 5.18 if hit else 7.16, 0.081, 0.14)
            p.box("bronze", 5.58, 5.99, -3.48, 3.48, 4.32, 4.82, 0.046)
        arm = kit.part("arm_" + d)
        with arm.pose(rot=turn):
            barrier(arm, 4.32, 16.0, hit=hit)
        cap = kit.part("end_" + d)
        with cap.pose(rot=turn):
            barrier(cap, 4.32, 14.37 if i % 2 == 0 else 10.77, terminal=True, hit=hit)
    if hit:
        wreck(p)
    else:
        p.rim("putty", rect(-4.52, 4.52, -4.52, 4.52, 0.76), 9.1, 9.71, 0.69, bevel=0.065)
        p.box("flint", -3.65, 3.65, -3.65, 3.65, 9.12, 9.51, 0.08, 0.58)
        fixings(p, 9.51, 9.72, 3.87, 4, 0.32, math.pi / 4)

    if not hit:
        p.box("seal", -2.71, 2.71, -1.53, 1.53, 9.41, 9.64, 0.06, 0.52)
        p.box("cast", -2.42, 2.42, -1.21, 1.21, 9.55, 9.74, 0.07, 0.41)
        for x in (-1.82, -0.93, 0.0, 0.93, 1.82):
            p.box("keel", x - 0.17, x + 0.17, -0.89, 0.89, 9.70, 9.84, 0.055)
        for y in (-3.29, 3.29):
            p.rod("bronze", (-1.65, y, 9.46), (-1.34, y, 9.98), 0.16)
            p.rod("turned", (-1.34, y, 9.98), (1.34, y, 9.98), 0.15)
            p.rod("bronze", (1.34, y, 9.98), (1.65, y, 9.46), 0.16)
    for v in p.bm.verts:
        x, y, z = v.co
        v.co = (x, y - 1.06, z * 0.86)


# The foundation stays centred on the tile, with the upper battery set a little forward on the visible face.
PIVOT = (0.0, -2.94, 19.96)


def pedestal(kit, hit):
    p = kit.part("main")
    p.lathe("keel", (0.0, 0.0), [(-0.40, 12.95), (0.13, 14.57), (1.07, 14.57), (1.54, 13.76)], n=24)
    p.lathe("bronze", (0.0, 0.0), [(1.02, 14.07), (1.64, 14.18), (1.91, 13.56)], n=24)
    # Splayed footholds and the inset steps are buried below the intake side of the battery.
    foot = rect(-14.76, 14.76, -15.89, 7.85, 4.85)
    p.loft(
        ["keel", "flint", "iron"],
        [
            plane(poly, z)
            for poly, z in ((foot, -0.24), (foot, 0.96), (inset(foot, 0.65), 1.69), (inset(foot, 1.67), 2.02))
        ],
    )
    for s in (-1, 1):
        with p.pose(mirror=s):
            for i in range(3):
                a = 3.63 + 2.09 * i
                p.box("ashlar" if i == 0 else "oxide", a, a + 1.94, -15.72, -11.41, 0.63, 2.13 + i * 0.34, 0.15, 0.18)
                p.box("cast", a + 0.24, a + 1.9, -15.49, -14.69, 2.0 + i * 0.34, 2.20 + i * 0.34, 0.044)
            p.box("grout", 11.75, 14.68, -11.78, -5.7, 0.60, 2.11, 0.16, 0.66)
            p.box("bronze", 11.95, 14.60, -10.51, -7.75, 1.87, 2.51, 0.10, 0.41)
            p.disc("iron", (13.30, -9.17), 0.97, 2.48, 2.64, n=10, bevel=0.066)
            p.box("HOUSE_dk", 13.23, 14.30, -5.61, -3.44, 1.24, 2.09, 0.11)
            p.disc("bronze", (11.63, -12.17), 0.61, 0.71, 1.77, n=10, bevel=0.082)
            p.loft(
                "sand",
                [
                    plane(rect(1.47, 8.17, -d, -13.45, 0.42), h)
                    for d, h in ((15.97, 0.11), (15.77, 1.05), (14.52, 1.78))
                ],
            )
    # Chips of the pale footing at the edge of the sand.
    for s in (-1, 1):
        with p.pose(mirror=s):
            for x, y, size, h in (
                (9.4, -14.22, 0.84, 1.07),
                (10.7, -13.43, 0.68, 0.85),
                (8.2, -15.41, 0.53, 0.74),
                (11.4, -12.85, 0.72, 1.25),
                (12.47, -12.10, 0.61, 1.12),
                (11.3, -13.28, 0.39, 0.62),
            ):
                with p.pose((x, y, 0.03), rot=2.21 * x + y):
                    p.loft(
                        "sand" if size < 0.75 else "ashlar",
                        [
                            plane(rect(-u, 0.89 * u, -v, 0.73 * v, 0.11), z)
                            for u, v, z in (
                                (size, 0.7 * size, -0.15),
                                (0.93 * size, size, h * 0.45),
                                (0.71 * size, 0.52 * size, h),
                            )
                        ],
                    )
    # The sill sits at ground level under the maintenance door. It runs under a wall socket too.
    p.loft(
        ["keel", "flint"],
        [
            plane(rect(-u, u, -v, -12.63, 0.43), z)
            for u, v, z in ((6.2, 15.71, -0.12), (7.22, 15.84, 0.23), (6.2, 15.72, 0.92))
        ],
    )
    p.box("cast", -3.61, 3.61, -15.91, -12.93, 0.44, 1.51, 0.10, 0.53)
    for i in (-1, 1):
        with p.pose(mirror=i):
            p.box("ashlar", 7.77, 10.87, -14.80, -12.51, -0.14, 1.31, 0.14, 0.56)
            p.box("grout", 10.35, 12.33, -13.32, -10.78, 0.23, 1.04, 0.10, 0.68)
    # A two-stage tapered drum with the upper skirt inset, flared shoes at the eight corner buttresses.
    with p.pose((0.0, -1.72, 0.0)):
        p.lathe("grout", (0.0, 0.0), [(0.36, 13.64), (5.76, 13.42), (12.0, 11.03), (17.72, 9.83)], n=24)
        p.lathe("belt", (0.0, 0.0), [(2.03, 13.58), (2.43, 13.88), (3.53, 13.88), (3.72, 13.43)], n=24)
        p.lathe("iron", (0.0, 0.0), [(13.61, 11.08), (14.21, 11.07), (14.58, 10.51)], n=32)
        for i in range(8):
            with p.pose(rot=math.tau * i / 8):
                cracked = hit and i in (0, 3, 5, 6, 7)
                if i != 6:
                    panel = [(3.72, 13.55), (5.6, 13.62), (13.73, 10.39), (13.72, 10.26), (3.7, 12.44)]
                    p.loft(
                        "scale" if cracked else ("flint" if i % 2 else "cast"),
                        [[(r * math.cos(a), r * math.sin(a), z) for z, r in panel] for a in (-0.277, 0.0, 0.277)],
                        0.066,
                    )
                    if i % 2:
                        for k in range(4):
                            if cracked and k in (1, 2):
                                continue
                            z = 6.75 + 0.92 * k
                            r = 13.42 - 0.309 * (z - 6.0)
                            p.box("hole", r - 0.33, r + 0.35, -2.36, 2.36, z, z + 0.43, 0.046)
                            p.box("bronze", r - 0.36, r + 0.38, -2.45, 2.45, z + 0.45, z + 0.67, 0.034)
                    else:
                        p.box("iron", 13.23, 13.71, -2.95, 2.95, 3.98, 5.08, 0.12)
                        p.box("bronze", 13.3, 13.83, -1.47, 1.47, 4.19, 4.62, 0.06)
                with p.pose(rot=math.pi / 8):
                    p.loft(
                        "oxide" if cracked else "ashlar",
                        [
                            plane(rect(a, b, -r, r, 0.36), z)
                            for a, b, r, z in [
                                (11.9, 14.68, 1.61, 0.03),
                                (11.86, 14.71, 1.57, 3.47),
                                (8.44, 10.57, 1.19, 16.14),
                                (8.52, 10.38, 0.98, 17.22),
                            ]
                        ],
                        0.085,
                    )
                    p.loft(
                        "keel",
                        [
                            plane(rect(a, b, -r, r, 0.19), z)
                            for a, b, r, z in [(12.25, 14.86, 1.68, 0.64), (12.48, 14.82, 1.68, 2.14)]
                        ],
                        0.098,
                    )
                    if not cracked:
                        p.loft(
                            "bronze",
                            [
                                plane(rect(r - 0.53, r, -0.42, 0.42, 0.09), z)
                                for r, z in [(14.62, 4.96), (11.65, 14.57)]
                            ],
                            0.053,
                        )
                        p.disc("steel", (0.0, 4.65), 0.30, 14.32, 14.74, "x", 6)
        # Recessed service door, latch, tread and the small pilot light.
        with p.pose(rot=-math.pi / 2):
            p.plate(
                "iron",
                [(-3.29, 1.4), (3.29, 1.4), (3.29, 9.52), (1.72, 11.46), (-1.72, 11.46), (-3.29, 9.52)],
                11.3,
                13.30,
                "x",
                0.095,
            )
            p.plate(
                "seal",
                [(-2.87, 1.6), (2.87, 1.6), (2.87, 9.48), (1.51, 11.02), (-1.51, 11.02), (-2.87, 9.48)],
                13.24,
                13.42,
                "x",
            )
            for side in (-1, 1):
                p.box(
                    "cast",
                    13.41,
                    13.64,
                    min(side * 0.13, side * 2.39),
                    max(side * 0.13, side * 2.39),
                    1.69,
                    9.22,
                    0.101,
                    0.092,
                )
                p.box(
                    "flint",
                    13.54,
                    13.81,
                    min(side * 1.48, side * 2.04),
                    max(side * 1.48, side * 2.04),
                    2.75,
                    7.99,
                    0.062,
                )
            p.box("iron", 12.81, 14.16, -3.18, 3.18, 0.34, 1.86, 0.16, 0.29)
            p.box("safety" if hit else "power", 13.38, 13.58, -1.18, 1.18, 9.52, 10.20, 0.04)
            if hit:
                spall(p, 13.69, -1.08, 6.52, 1.44, 0.45, slant=0.0)
                p.rod("bronze", (13.51, 0.49, 9.47), (14.05, 0.14, 8.24), 0.151)
                p.rod("iron", (14.05, 0.14, 8.24), (13.81, 0.70, 7.53), 0.134)
        p.lathe("cast", (0.0, 0.0), [(14.64, 10.53), (15.49, 10.74), (15.86, 10.36)], n=32)
        p.lathe("keel", (0.0, 0.0), [(15.69, 10.24), (16.21, 10.64), (17.16, 10.64), (17.60, 10.36)], n=32)
        if hit:
            # One burst through the right-hand panel and two glancing hits.
            for angle, r, a, h, size in (
                (0.0, 12.70, 0.26, 8.35, 2.66),
                (3 * math.pi / 4, 13.27, 0.2, 9.52, 1.84),
                (7 * math.pi / 4, 13.87, -0.12, 7.06, 2.12),
                (math.pi, 11.86, -1.06, 10.95, 1.27),
            ):
                with p.pose(rot=angle):
                    spall(p, r, a, h, size, h * 0.37)
            with p.pose(rot=3 * math.pi / 8):
                p.rod("coal", (12.16, -0.19, 7.35), (13.14, 0.44, 9.86), 0.32, 0.27)
                p.rod("bronze", (13.14, 0.44, 9.86), (11.77, 0.89, 12.14), 0.27, 0.14)
    # Turned collar under the fixed ring narrows above the buttresses.
    for v in p.bm.verts:
        x, y, z = v.co
        w = min(1.0, max(0.0, (z - 2.9) / 3.0)) * min(1.0, max(0.71, (21 - z) / 8.0))
        v.co = (x * (1.0 - 0.114 * w), y * (1.0 - 0.106 * w) - 1.17 * w, z)
    # A narrow visible house enamel ring still identifies a tower seen from the muzzle end.
    with p.pose(PIVOT):
        p.lathe("iron", (0.0, 0.0), [(-3.01, 9.70), (-2.43, 9.81), (-2.07, 10.22), (-1.57, 10.22)], n=40)
        p.lathe("cast", (0.0, 0.0), [(-1.60, 10.02), (-0.49, 10.02), (-0.14, 9.73)], n=40)
        p.lathe("HOUSE", (0.0, 0.0), [(-0.54, 10.07), (0.02, 9.76), (0.02, 7.24), (-0.18, 7.03)], n=40, loop=True)
        p.disc("iron", (0.0, 0.0), 7.31, -1.84, 0.095, n=40, bevel=0.12)
        p.lathe("bronze", (0.0, 0.0), [(-0.21, 7.55), (0.04, 7.55), (0.06, 7.23), (-0.06, 7.05)], n=40, loop=True)
        p.lathe("steel", (0.0, 0.0), [(-0.52, 10.02), (-0.44, 10.09), (-0.36, 10.09), (-0.28, 10.05)], n=40, loop=True)
        fixings(p, 0.0, 0.13, 9.39, 16, 0.20, math.pi / 16, "steel")
    for i, d in enumerate(COMPASS):
        link = kit.part("link_" + d)
        with link.pose(rot=math.pi - i * math.pi / 2):
            barrier(link, 10.0, 16.0, tower=True)
            link.loft("cast", [arch(x, 5.99, 0.66, 5.03, 4.62) for x in (11.0, 13.50)])
            link.loft("bronze", [arch(x, 6.1, 0.61, 5.09, 4.74) for x in (12.50, 13.05)])
    return kit.part("turret", PIVOT)


def beacon(p, x, y, z, radius):
    with p.pose((x, y, z)):
        p.lathe(
            "oil",
            (0, 0),
            [
                (0.0, radius + 0.41),
                (0.42, radius + 0.41),
                (0.68, radius + 0.23),
                (0.68, radius - 0.16),
                (0.12, radius - 0.24),
            ],
            n=24,
            loop=True,
        )
        p.lathe(
            "brass",
            (0, 0),
            [(0.49, radius + 0.31), (0.67, radius + 0.20), (0.69, radius - 0.08), (0.44, radius - 0.08)],
            n=24,
            loop=True,
        )
        p.lathe(
            ["sight", "sight", "jade", "jade"],
            (0, 0),
            [
                (0.16, radius),
                (0.64, radius),
                (0.58 + 0.18 * radius, radius * 0.92),
                (0.57 + 0.36 * radius, radius * 0.63),
                (0.57 + 0.39 * radius, radius * 0.28),
            ],
            n=24,
        )


def gun(p):
    p.lathe(
        ["iron", "bronze", "keel", "putty"],
        (0, 0),
        [(0.23, 7.11), (0.42, 7.66), (1.02, 7.67), (1.43, 7.22), (1.74, 7.71)],
        n=32,
    )
    p.disc("seal", (0.0, 0.0), 6.40, 0.17, 0.73, n=28)
    fixed = set(p.bm.verts)
    # A cast cradle with a low, wedge-shaped mantlet. The breech and radiator occupy the counterweight.
    s = [(3.43, 6.23), (7.43, 4.53), (8.66, -4.49), (7.74, -8.81), (5.65, -11.06)]
    plan = s + [(-x, y) for x, y in reversed(s)]
    p.loft(
        ["keel", "flint", "ivory"],
        [
            plane(poly, z)
            for poly, z in ((inset(plan, 0.49), 1.31), (plan, 2.38), (plan, 4.27), (inset(plan, 1.27), 6.23))
        ],
    )
    p.plate("iron", inset(plan, 0.11), 0.28, 1.58, bevel=0.108)
    p.disc("bronze", (0.0, -0.28), 7.55, 0.43, 1.64, n=24, bevel=0.144)
    p.plate("bronze", inset(plan, 0.017), 1.07, 1.39, bevel=0.052)
    # A retaining rail protects the aft face. Two recessed status windows are visible from the back at night.
    p.plate("iron", rect(-5.84, 5.84, -11.93, -6.5, 0.57), 2.02, 6.47, bevel=0.13)
    p.box("seal", -4.35, 4.35, -12.24, -11.87, 2.47, 5.82, 0.12, 0.17)
    for z in (2.88, 3.8, 4.76, 5.60):
        p.box("steel", -4.14, 4.14, -12.46, -12.08, z, z + 0.23, 0.045)
    p.box("HOUSE", -5.28, 5.28, -9.71, -6.08, 4.72, 6.74, 0.21, 0.53)
    for sign in (-1, 1):
        with p.pose(mirror=sign):
            p.plate(
                "HOUSE_dk",
                [(4.13, -12.24), (5.43, -12.24), (5.94, -11.74), (5.94, -9.98), (4.13, -9.98)],
                1.74,
                5.76,
                bevel=0.13,
            )
            p.disc("steel", (5.06, 4.35), 0.60, -12.38, -12.00, "y", 10, 0.04)
            p.disc("power", (5.06, 4.35), 0.39, -12.44, -12.35, "y", 10, 0.03)
    # Two shaded rear service slots and a pair of steel guards protecting the aiming blister.
    for sgn in (-1, 1):
        with p.pose(mirror=sgn):
            p.box("steel", 5.43, 6.22, -9.71, -5.88, 5.09, 6.88, 0.16, 0.28)
            for x in (4.72, 6.02):
                p.disc("oil", (x, -8.51), 0.21, 6.70, 6.93, n=6)
            p.box("seal", 0.19, 4.97, -11.27, -9.75, 6.22, 6.57, 0.072, 0.16)
            for x in (0.66, 1.58, 2.50, 3.42, 4.34):
                p.box("cast", x - 0.175, x + 0.175, -11.19, -9.81, 6.44, 6.78, 0.039)
            p.rod("bronze", (3.89, -4.55, 6.1), (3.89, -4.15, 7.29), 0.14)
            p.rod("turned", (3.89, -4.15, 7.29), (3.89, 1.39, 7.29), 0.14)
            p.rod("bronze", (3.89, 1.39, 7.29), (3.89, 1.88, 6.1), 0.14)
    p.box("putty", -5.94, 5.94, -5.95, 4.82, 5.2, 6.67, 0.21, 0.82)
    p.rim("steel", rect(-5.71, 5.71, -5.72, 4.39, 0.68), 6.53, 6.77, 0.16, bevel=0.047)
    # Sight assembly and the two removable filter covers aft of it.
    beacon(p, 0.23, -1.62, 6.49, 2.12)
    for sign in (-1, 1):
        with p.pose(mirror=sign):
            p.box("HOUSE_dk", 6.61, 8.48, -7.89, -4.14, 2.54, 5.82, 0.085, 0.47)
            p.box("putty", 5.66, 7.19, -4.14, 2.67, 4.13, 5.81, 0.174, 0.37)
            p.box("oil", 4.22, 5.87, -5.25, -2.36, 6.48, 6.79, 0.055, 0.20)
            for i in range(4):
                p.box("steel", 4.36, 5.72, -4.94 + 0.60 * i, -4.71 + 0.60 * i, 6.69, 6.92, 0.025)
            p.disc("iron", (4.28, 3.93), 1.50, 6.27, 6.63, n=12, bevel=0.14)
            p.disc("brass", (4.28, 3.93), 0.88, 6.54, 6.74, n=10, bevel=0.064)
            p.box("steel", 6.71, 7.36, -1.47, 4.0, 1.02, 1.59, 0.091, 0.18)
            p.disc("iron", (4.48, 3.88), 1.87, 5.85, 7.65, "x", 16, 0.17)
            p.disc("bronze", (4.48, 3.88), 1.23, 7.57, 7.80, "x", 12, 0.092)
            p.disc("steel", (4.48, 3.88), 0.61, 7.73, 7.94, "x", 8, 0.081)
            # Slim oil reservoirs sit in the shadow of the two trunnions.
            p.lathe(
                ["iron", "bronze", "turned", "bronze", "keel"],
                (7.68, 2.21),
                [(-3.11, 0.41), (-2.51, 0.77), (-1.85, 0.78), (1.54, 0.78), (2.07, 0.75), (2.41, 0.4)],
                "y",
                12,
            )
            p.rod("bronze", (7.68, -3.0, 2.21), (7.81, -3.85, 2.63), 0.14)
            p.rod("bronze", (7.68, 2.34, 2.21), (7.53, 3.54, 3.41), 0.14)
    # Set the cast breech back on its bearing. The barrel can extend clear of the armour
    # without clipping the gun or launcher on the adjacent tile.
    for v in set(p.bm.verts) - fixed:
        v.co.y -= 0.53
    # Recess the trunnion plate. The muzzle point below is at the lip of the bore.
    zb = 3.01
    p.box("cast", -3.32, 3.32, 3.82, 5.97, 0.48, 5.77, 0.27, 0.68, 2)
    for sgn in (-1, 1):
        with p.pose(mirror=sgn):
            p.box("seal", 2.56, 3.21, 4.59, 6.08, 1.71, 4.43, 0.08, 0.23)
            p.box("bronze", 2.69, 3.11, 5.97, 6.17, 2.07, 3.99, 0.04)
    p.lathe(
        ["iron", "steel", "putty", "iron", "belt", "turned", "sleeve", "putty", "turned", "steel"],
        (0.0, zb),
        [
            (4.80, 2.39),
            (6.26, 2.39),
            (6.53, 2.14),
            (7.57, 2.14),
            (7.87, 1.96),
            (8.64, 1.89),
            (8.68, 1.35),
            (10.72, 1.31),
            (10.95, 1.20),
            (12.44, 1.19),
            (14.00, 1.12),
        ],
        "y",
        20,
    )
    p.disc("brass", (0.0, zb), 1.34, 12.23, 12.54, "y", 20, 0.065)
    p.lathe(
        ["iron", "iron", "turned", "iron", "hole"],
        (0.0, zb),
        [(13.04, 1.26), (13.37, 1.54), (15.42, 1.54), (15.78, 1.33), (15.78, 0.97), (13.04, 0.77)],
        "y",
        20,
        True,
    )
    p.disc("hole", (0.0, zb), 1.01, 13.95, 14.11, "y", 20)
    p.disc("turned", (0.0, zb), 1.59, 13.57, 13.92, "y", 20, 0.04)
    for s in (-1.0, 1.0):
        with p.pose(mirror=s):
            for i in range(3):
                y = 14.09 + i * 0.47
                p.box("hole", 1.45, 1.56, y, y + 0.27, zb - 0.39, zb + 0.39, 0.049)
    # Keep the heavy rear shield low, free of the recoil assembly.
    for v in p.bm.verts:
        x, y, z = v.co - p.origin
        weight = min(1.0, max(0.0, (10.0 - y) / 1.0))
        v.co.x *= 1.0 - 0.032 * weight
        v.co.y -= 0.019 * max(0.0, -y)
        v.co.z -= 0.275 * weight * min(1.0, max(0.0, (z - 1.6) / 4))
    return [(0.0, 15.78, zb)]


def launcher(p):
    # The armoured slew bearing supports the weight of the two launch boxes.
    p.lathe(
        ["iron", "bronze", "cast", "steel", "keel", "bronze", "cast"],
        (0.0, 0.0),
        [
            (0.14, 7.92),
            (0.42, 8.16),
            (0.73, 8.16),
            (1.30, 7.46),
            (1.49, 7.46),
            (1.87, 6.48),
            (2.44, 6.48),
            (3.17, 6.28),
        ],
        n=36,
    )
    fixings(p, 0.83, 1.22, 7.54, 16, 0.21, 0.23, "iron")
    for across in (-1, 1):
        with p.pose(mirror=across):
            p.loft(
                ["iron", "ochre"],
                [
                    plane(rect(a, b, -2.62, 3.45, 0.36), z)
                    for a, b, z in ((3.14, 6.92, 1.0), (3.13, 6.95, 2.39), (3.17, 6.49, 5.53))
                ],
            )
            p.rod("bronze", (5.67, 3.4, 2.21), (4.33, 4.76, 4.9), 0.43)
            p.rod("steel", (5.04, 4.01, 3.41), (4.33, 4.76, 4.9), 0.28)
            p.box("keel", 1.94, 3.84, 4.45, 6.36, 6.96, 8.35, 0.14, 0.28)
            # Forged yoke and jack. The piston disappears into its sleeve.
            p.plate(
                "cast",
                [(-3.86, 3.36), (-2.87, 1.91), (1.96, 1.91), (3.29, 5.04), (1.84, 7.40), (-0.78, 8.38), (-3.93, 6.23)],
                4.64,
                5.62,
                "x",
                0.17,
            )
            p.rod("keel", (4.02, 4.98, 3.36), (4.76, 3.89, 6.56), 0.47, n=10)
            p.rod("turned", (4.75, 3.90, 6.54), (5.85, 2.84, 7.12), 0.29, n=10)
            p.disc("brass", (3.43, 6.22), 0.71, 4.62, 5.94, "x", 12, 0.081)
            # Flexible conduit between the central box and the pivot behind each pod.
            hose = [
                (2.1, -6.62, 4.76),
                (2.65, -7.12, 3.65),
                (3.67, -6.73, 3.16),
                (4.76, -5.27, 3.24),
                (5.18, -4.41, 4.13),
                (5.39, -3.6, 5.45),
            ]
            for a, b in itertools.pairwise(hose):
                p.rod("seal", a, b, 0.19, n=7)
            p.rod("bronze", hose[1], hose[2], 0.235, n=7)
    p.disc("oil", (0, 0), 4.56, 2.82, 3.66, n=24, bevel=0.19)
    p.disc("iron", (0.0, 4.75), 1.72, -10.0, 10.0, "x", 20, 0.16)
    p.loft(
        ["keel", "ochre", "clay"],
        [
            plane(rect(-a, a, -b, b, c), z)
            for (a, b, c, z) in (
                (4.73, 5.71, 1.0, 2.52),
                (5.24, 6.50, 1.38, 4.09),
                (5.07, 6.39, 1.22, 7.39),
                (4.51, 5.94, 1.01, 8.07),
            )
        ],
    )
    p.box("iron", -3.14, 3.14, -7.22, -4.51, 4.02, 8.52, 0.19, 0.50)
    p.box("seal", -2.48, 2.48, -7.76, -4.71, 7.02, 11.91, 0.27, 0.68)
    p.box("clay", -2.79, 2.79, -7.85, -4.01, 10.18, 13.07, 0.19, 0.48)
    p.box("bronze", -2.73, 2.73, -7.91, -4.06, 12.77, 13.37, 0.11, 0.41)
    p.box("iron", -2.51, 2.51, -7.61, -4.06, 13.18, 14.18, 0.18, 0.64)
    beacon(p, 0.0, -5.93, 14.04, 1.71)
    for sign in (-1, 1):
        with p.pose(mirror=sign):
            p.plate("bronze", [(2.91, 2.36), (4.23, 1.46), (4.1, 5.14), (3.30, 5.60)], 7.84, 8.17, "z", 0.07)
            p.rod("cast", (3.30, -3.6, 7.88), (3.49, -1.25, 8.39), 0.17)
            p.rod("cast", (3.49, -1.25, 8.39), (3.78, 1.63, 7.91), 0.17)
    with p.pose((0.0, 2.33, -0.77)):
        p.disc("keel", (0.0, 2.12), 3.80, 7.92, 8.55, n=24, bevel=0.22)
        p.disc("turned", (0.0, 2.12), 3.47, 8.38, 8.84, n=24, bevel=0.15)
        p.lathe(
            ["HOUSE_dk", "HOUSE", "HOUSE", "HOUSE"],
            (0.0, 2.12),
            [(8.56, 3.26), (9.15, 3.24), (10.01, 2.86), (10.61, 1.96), (10.86, 0.91)],
            n=24,
        )
    p.box("seal", -2.99, 2.99, 6.02, 6.65, 4.06, 6.23, 0.11, 0.25)
    p.box("glass", -2.57, 2.57, 6.39, 6.74, 4.61, 5.83, 0.07, 0.17)
    p.box("power", 1.58, 2.44, 6.67, 6.86, 5.19, 5.76, 0.054)
    # Independent armoured launch boxes, hanging below the gearbox on bronze trunnions.
    sockets = []
    pod = 9.79
    elev = math.radians(30.6)
    # The tubes rotate about a bearing through their centre. The exhaust end clears the deck at every yaw.
    pod_y, pod_z = -0.45, 7.74
    for side in (-1, 1):
        with p.pose(mirror=side):
            p.disc("iron", (-1.33, 6.17), 2.83, 4.77, 8.53, "x", 16, 0.16)
            p.disc("bronze", (-1.33, 6.17), 2.61, 5.39, 6.58, "x", 16, 0.16)
            for y in (-2.77, 2.49):
                p.rod("turned", (4.82, y, 4.21), (7.83, y, 5.2), 0.49)
            with p.pose((pod, pod_y, pod_z), rot=elev, axis="X"), p.pose((0, 0, -4.72)):
                p.box("iron", -3.71, 3.71, -8.70, 7.92, 1.45, 8.11, 0.26, 0.56)
                p.box("ochre", -3.44, 3.44, -7.23, 7.47, 1.15, 8.17, 0.23, 0.22)
                for i, (a, b) in enumerate(((-8.24, -3.15), (-2.87, 4.13), (4.43, 7.55))):
                    p.box("clay" if i != 1 else "ochre", -3.73, 3.73, a, b, 2.47, 8.61, 0.14, 0.28)
                p.box("bronze", -3.82, 3.82, -3.46, -2.55, 1.93, 8.76, 0.074, 0.21)
                # The two launch boxes carry a narrow band of house enamel over the forward strap.
                p.box("HOUSE", -3.82, 3.82, 3.80, 5.04, 1.93, 8.70, 0.063, 0.17)
                p.box("seal", -0.99, 1.31, -7.13, -4.23, 8.50, 8.68, 0.041)
                for i in range(4):
                    p.box("cast", -0.89, 1.20, -6.87 + i * 0.64, -6.62 + i * 0.64, 8.57, 8.83, 0.043)
                p.box("iron", 3.52, 3.90, -1.89, 3.11, 4.47, 6.52, 0.092, 0.17)
                p.box("brass", 3.76, 3.99, -1.53, 1.69, 5.03, 5.81, 0.061, 0.14)
                p.box("keel", -3.03, 3.03, -1.77, 3.22, 8.44, 8.65, 0.062, 0.28)
                p.box("clay", -2.78, 2.78, -1.54, 2.99, 8.53, 8.73, 0.076, 0.24)
                for x in (-2.47, 2.47):
                    for y in (-1.19, 2.71, 5.34):
                        p.disc("iron", (x, y), 0.23, 8.58, 8.81, n=6)
                    p.box("brass", x - 0.29, x + 0.29, -7.27, -3.95, 8.48, 8.71, 0.062)
                for y in (5.81, 6.43):
                    p.box("ivory", -3.53, 3.53, y, y + 0.34, 8.51, 8.67, 0.044)
                p.rim("iron", rect(-3.64, 3.64, 1.41, 8.35, 0.61), 7.79, 8.51, 0.49, "y", 0.093)
                p.box("hole", -3.20, 3.20, 7.86, 8.26, 1.89, 7.87, 0.06, 0.36)
                for x in (-1.49, 1.49):
                    for z in (3.47, 6.35):
                        p.disc("steel", (x, z), 1.40, 8.09, 8.51, "y", 12, 0.11)
                        p.disc("hole", (x, z), 1.17, 8.47, 8.62, "y", 12)
                        # A telltale below each cell leaves the projectile itself dark.
                        p.box("status", x - 0.56, x + 0.56, 8.53, 8.86, z - 1.52, z - 1.13, 0.036, 0.082)
                        p.lathe(
                            ["brass", "safety", "cap"],
                            (x, z),
                            [(8.59, 0.88), (8.93, 0.89), (9.63, 0.66), (10.12, 0.21)],
                            "y",
                            12,
                        )
                        p.lathe(
                            ["cast", "iron", "steel", "hole"],
                            (x, z),
                            [(-8.44, 0.95), (-8.84, 1.40), (-9.06, 1.40), (-9.06, 1.04), (-8.69, 0.75)],
                            "y",
                            12,
                            True,
                        )
                        p.disc("hole", (x, z), 1.11, -8.71, -8.65, "y", 12)
        dy, dz = 10.12, 6.35 - 4.72
        sockets.append(
            (
                side * (pod - 1.49),
                pod_y + math.cos(elev) * dy - math.sin(elev) * dz,
                pod_z + math.sin(elev) * dy + math.cos(elev) * dz,
            )
        )
    # Recessed port lamps under the live rounds leave the tips free of emission.
    # The rear rangefinder projects above the gearbox. Leave the pod bearings untouched.
    for v in p.bm.verts:
        x, y, z = v.co - p.origin
        if abs(x) < 3.7 and y < -3.4 and z > 9.0:
            v.co.z += 0.22
            v.co.y -= 0.22
        # Tuck in the exhausts so their outer corners clear an adjacent launcher.
        if abs(x) > 6.15:
            v.co.y += 0.105 * (pod_y - y)
    return [(x, y + 0.105 * (pod_y - y), z) for x, y, z in sockets]


def deposits(pos, n, ao, edge, solid, team, lattice, cols, rough, metallic):
    """Wind-blown ochre deep in the mortar, rust runs on the flanks, salt bleaching raised rims."""
    import numpy as np
    from reimagined_industrial import _field

    def sat(v):
        return np.clip(v, 0, 1)

    def mix(paint, amount):
        cols[:] += (np.asarray(paint, dtype=np.float32) - cols) * amount[..., None]

    # Sample in object space so weather stretches over a chamfer just as it does on a wall.
    z = pos[..., 2]
    top = sat(1.39 * n[..., 2])
    grit = _field(lattice, pos, 0.007, 13)
    stone = _field(lattice, pos, 0.023, 7)
    erosion = _field(lattice, pos, (0.038, 0.171, 0.029), 26)
    chalk = _field(lattice, pos, (0.25, 0.25, 0.13), 4)
    rust = _field(lattice, pos, (0.027, 0.023, 0.20), 17)
    wet = sat(1.47 * rust + 0.62 * stone + 0.41 * grit - 0.26)
    side = sat(0.97 - 0.85 * top)
    surface = solid * (1 - team * 0.68)
    wind = sat(0.08 + 0.45 * stone + 0.56 * erosion + 0.29 * grit)
    dust = sat(0.49 + chalk * 0.26 + wind * 0.58 - 2.67 * z + 0.38 * (1 - ao)) * surface
    fade = sat(0.65 + 0.37 * chalk + 0.27 * stone + 0.22 * grit + 0.29 * erosion)
    salt = 0.257 * surface * ao * fade * top
    pitting = sat(0.99 * grit + 0.36 * stone + 0.29 * chalk - 0.53) * surface
    streak = (0.219 * surface * wet + 0.216 * surface * (1.0 - ao)) * side
    mix((0.51, 0.272, 0.139), streak)
    mix((0.158, 0.122, 0.092), pitting * 0.49)
    mix((0.899, 0.823, 0.673), salt + 0.14 * surface * edge)
    mix((0.78, 0.555, 0.33), dust * 0.68)
    cols[:] *= (1.0 + surface * (0.093 * chalk + 0.116 * stone + 0.114 * grit + 0.074 * erosion))[..., None]
    rough[:] += 0.1 * salt + 0.21 * dust + 0.22 * streak + 0.10 * wind * surface
    metallic[:] *= 1.0 - 0.6 * dust - 0.83 * streak
    return 0.094 * surface * grit + 0.067 * surface * stone + 0.062 * dust - 0.157 * pitting


def aggregate(ids, mat, pos, ao, lattice, noise, cols, team, rough, metallic):
    """Porous stone accumulates dry fines. Fired iron and optics stay distinct from the plaster."""
    import numpy as np

    mask = np.isin(mat, [ids[k] for k in ("ashlar", "block", "grout", "flint", "dust", "scale") if k in ids])
    gran = noise(lattice, pos, 0.0035, 26)
    weather = noise(lattice, pos, 0.041, 19)
    holes = np.clip((0.46 * weather + gran - 0.47) * 2, 0, 1) * mask
    cols[:] *= (1.0 + mask * (gran * 0.127 + weather * 0.091) - 0.28 * holes)[..., None]
    rough[:] += 0.11 * mask
    metallic[:] *= 1.0 - 0.63 * mask
    return 0.029 * mask * gran - 0.16 * holes


def battle_dust(pos, n, ao, edge, solid, team, lattice, cols, rough, metallic):
    # The moving head remains serviceable. Smoke collects on the masonry,
    # especially below torn panels. Keep the centre of the team stripe clear.
    import numpy as np
    from reimagined_industrial import _field

    height = deposits(pos, n, ao, edge, solid, team, lattice, cols, rough, metallic)
    burnt = _field(lattice, pos, 0.16, 39)
    ash = _field(lattice, pos, 0.028, 17)
    depth = np.clip((0.83 - pos[..., 2]) * 2.4, 0.0, 1.0)
    patch = np.clip(0.53 + burnt + ash * 0.58, 0.0, 1.0)
    amount = solid * depth * (0.088 + 0.52 * patch) * (1 - team * 0.87)
    cols[:] += (np.array((0.08, 0.063, 0.05), dtype=np.float32) - cols) * amount[..., None]
    rough[:] += 0.19 * amount
    return height - 0.03 * amount


def assemble(key, hit=False):
    kit = Kit(key + ("_damaged" if hit else ""), PAINT, (0.95, 0.95, 0.95, 1.0))
    if key == WALL:
        wall(kit, hit)
        sockets = []
    else:
        head = pedestal(kit, hit)
        with head.pose(PIVOT):
            sockets = (gun if key == GUN else launcher)(head)
    # The outermost courses take the load. The collar is deep enough for a continuous bearing band.
    for name, p in kit.parts.items():
        if not name.startswith(("arm_", "end_", "link_")):
            continue
        transverse = 1 if name[-1] in "we" else 0
        for v in p.bm.verts:
            y = v.co[transverse]
            v.co[transverse] = y - math.copysign(0.31 * max(0.0, abs(y) - 5.45), y)
    if sockets:
        # The pivots are one tile apart. The full swept circle, including the bore
        # and exhausts, has to clear another head at every facing and interpolation.
        radius = max(math.hypot(*(v.co - head.origin)[:2]) for v in head.bm.verts)
        if radius >= 15.98:
            raise ValueError(f"{key} sweeps {radius:.3f}px and can hit a neighbouring tower")
    kit.build()
    for i, local in enumerate(sockets):
        kit.marker(f"fx_muzzle_{i}", tuple(x + y for x, y in zip(PIVOT, local)), "turret")
    # Keep movable parts apart during occlusion baking. An open socket must not leave a black stub.
    kit.isolated_ao = [
        o for name, o in kit.objs.items() if name and (name.startswith(("link_", "arm_", "end_")) or name == "turret")
    ]
    kit.preserve_material_ids = True
    kit.exposure = battle_dust if hit else deposits
    kit.panel_finish = aggregate
    kit.texel_scale = lambda names: 1.21 if {"sight", "jade", "power", "HOUSE", "cap"} & names else 1.0
    return kit


def show(name, mask):
    """Retract only the free terminal cap at an elbow or junction."""
    if name.startswith(("link_", "arm_")):
        return bool(mask & (1 << COMPASS.index(name[-1])))
    if name.startswith("end_"):
        d = COMPASS.index(name[-1])
        return (mask == 0 and d in (0, 2)) or mask == (1 << ((d + 2) % 4))
    return True


def write_glb(path, doc, binary=b""):
    raw = json.dumps(doc, separators=(",", ":")).encode()
    raw += b" " * (-len(raw) % 4)
    chunk = struct.pack("<I4s", len(raw), b"JSON") + raw
    path.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + len(chunk) + len(binary)) + chunk + binary)


def variants(path, directory, emit=True):
    """Poses carry the transforms alone. The engine shares the full mesh and its textures."""
    key = path.stem
    data = path.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20 : 20 + size])

    def posed(mask):
        result = copy.deepcopy(doc["nodes"])
        for n in result:
            if not show(n["name"], mask):
                n["scale"] = [0.001] * 3
        return result

    if emit:
        directory.mkdir(parents=True, exist_ok=True)
        for mask in range(1, 16):
            nodes = posed(mask)
            for n in nodes:
                n.pop("mesh", None)
            target = directory / f"{key}_pose{mask - 1:02}.glb"
            write_glb(
                target, {"asset": {"version": "2.0"}, "scenes": doc["scenes"], "scene": doc["scene"], "nodes": nodes}
            )
        spec = {"key": key, "levels": [FRAMES.index(frame) - 1 for frame in range(16)], "poses": 15}
        (directory / f"{key}.spec.json").write_text(json.dumps(spec, indent=1) + "\n")
    doc["nodes"] = posed(0)
    write_glb(path, doc, data[20 + size :])


def pin_placement(pack, keys):
    # Automatic containment would move the entire joint when a long barrel overhangs its cell.
    cfg = pack / "models.ini"
    text = cfg.read_text() if cfg.exists() else ""
    lines = text.splitlines()
    for key in keys:
        marker = f"[{key}]"
        for i, line in enumerate(lines):
            if line.strip() == marker:
                break
        else:
            lines += ["", marker, "fit = off"]
            continue
        j = i + 1
        while j < len(lines) and not lines[j].lstrip().startswith("["):
            field, eq, _ = lines[j].partition("=")
            if eq and field.strip() == "fit":
                lines[j] = "fit = off"
                break
            j += 1
        else:
            lines.insert(i + 1, "fit = off")
    cfg.write_text("\n".join(lines) + "\n")


def main(argv):
    a = argparse.ArgumentParser(description=__doc__)
    a.add_argument("--out", type=Path, required=True)
    a.add_argument("--work", type=Path)
    a.add_argument("--only", choices=KEYS)
    a.add_argument("--damaged", action="store_true")
    a.add_argument("--draft", action="store_true")
    a.add_argument("--size", type=int, default=1536)
    a.add_argument("--samples", type=int, default=48)
    args = a.parse_args(argv)
    where = args.out.resolve() / "models/building"
    where.mkdir(parents=True, exist_ok=True)
    keys = [args.only] if args.only else KEYS
    pin_placement(args.out, keys)
    for key in keys:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        kit = assemble(key, args.damaged)
        target = where / f"{kit.key}.glb"
        if args.draft:
            v3.export_glb(kit.root, str(target))
        else:
            work = (args.work or Path(bpy.app.tempdir)) / kit.key
            export(kit, where, work, size=args.size, samples=args.samples, lod=0, dust=1.09)
        variants(target, args.out / "variants")


if __name__ == "__main__":
    main(sys.argv[sys.argv.index("--") + 1 :])
