"""The catapult, everything the knight can hit, loose scenery, markers and one-shot effect shapes.

Ground props have their origin where they touch the ground. The camera looks along +X, so the side that
matters faces -X.
"""
import math
import random

import palette as C
from kit import Model, shade


def _rope_wrap(m, start, end, radius, turns):
    """A run of rope coils between two points."""
    for k in range(turns):
        t0, t1 = k / turns, (k + 1) / turns
        a = tuple(s + (e - s) * t0 for s, e in zip(start, end))
        b = tuple(s + (e - s) * t1 for s, e in zip(start, end))
        mid = tuple((p + q) / 2 for p, q in zip(a, b))
        m.tube([a, mid, b], [radius * 0.88, radius, radius * 0.88], C.ROPE if k % 2 else shade(C.ROPE, 0.9), sides=14, detail="rope")


def catapult():
    """Laid out for the aiming view (01-catapult-third-person.webp): the camera looks over the rear frame."""
    base = Model("CatapultBase")

    def side():
        base.beam((-600, 215, 26), (190, 215, 26), 44, 48, C.WOOD, bevel=5)                       # ground rail
        base.beam((-455, 262, 20), (-455, 262, 452), 60, 60, C.WOOD, bevel=8)                      # tall rear post
        base.beam((-455, 262, 440), (-455, 262, 462), 54, 54, C.WOOD_LIGHT, bevel=8)
        base.beam((-560, 330, 6), (-462, 272, 392), 42, 42, C.WOOD_LIGHT, bevel=5)                 # braces
        base.beam((-250, 296, 6), (-446, 266, 372), 38, 38, C.WOOD, bevel=5)
        base.cylinder((-455, 208, 372), (-455, 330, 372), 17, C.WOOD_LIGHT, sides=12)              # peg through the post
        base.box((-560, 196, 170), (72, 62, 290), C.WOOD, bevel=9, detail="wood")                  # windlass cheek
        base.cylinder((-600, 196, 232), (-588, 196, 232), 13, C.WOOD_LIGHT, sides=10)
        base.cylinder((-560, 222, 246), (-560, 286, 246), 25, C.WOOD_LIGHT, sides=12)              # axle end
        _rope_wrap(base, (-560, 58, 246), (-560, 150, 246), 40, 6)
        for y in (52, 158):
            base.cylinder((-560, y - 6, 246), (-560, y + 6, 246), 50, C.WOOD_LIGHT, sides=16)
        base.beam((0, 78, 40), (0, 78, 268), 48, 40, C.WOOD, bevel=6)                              # arm pivot post
        base.beam((150, 90, 40), (18, 80, 236), 32, 32, C.WOOD_LIGHT, bevel=4)
        for x in (-470, 110):                                                                       # wheels
            base.cylinder((x, 240, 58), (x, 268, 58), 60, C.WOOD_DARK, sides=20)
            base.cylinder((x, 264, 58), (x, 274, 58), 48, C.WOOD, sides=20)
            base.cylinder((x, 270, 58), (x, 286, 58), 15, C.IRON, sides=10)

    base.both_sides(side)
    base.beam((-560, -236, 134), (-560, 236, 134), 44, 38, C.WOOD_LIGHT, bevel=6)
    base.beam((-470, -262, 306), (-470, 262, 306), 36, 40, C.WOOD, bevel=6)
    base.beam((150, -236, 40), (150, 236, 40), 40, 40, C.WOOD, bevel=5)
    base.beam((-560, -60, 246), (-560, 60, 246), 34, 34, C.WOOD_DARK, bevel=6)
    base.cylinder((0, -118, 205), (0, 118, 205), 20, C.WOOD_DARK, sides=14)
    _rope_wrap(base, (0, -70, 205), (0, -26, 205), 34, 3)
    _rope_wrap(base, (0, 26, 205), (0, 70, 205), 34, 3)

    # Joint: the pivot. The arm runs along +Z and the bowl opens toward +X (up, once the arm leans back).
    arm = Model("CatapultArm")
    arm.beam((0, 0, -50), (0, 0, 300), 42, 42, C.WOOD, bevel=7)
    _rope_wrap(arm, (0, 0, 20), (0, 0, 66), 30, 4)
    with arm.at((-22, 0, 385), pitch=-90):  # local Z points out of the bowl's mouth
        staves = 18
        outer = [(26, -4), (56, 4), (84, 26), (100, 58), (104, 74)]
        arm.lathe(outer + [(94, 74), (90, 58), (74, 32), (48, 14), (2, 10)], C.WOOD, sides=staves, detail="wood")
        arm.lathe([(103, 60), (107, 62), (107, 78), (93, 78), (92, 72)], C.WOOD_LIGHT, sides=staves, detail="wood", cap=False)
        for k in range(staves):
            a = 2 * math.pi * (k + 0.5) / staves
            p = lambda r, z: (math.cos(a) * r, math.sin(a) * r, z)
            arm.tube([p(57, 3.4), p(84.6, 25.4), p(100.4, 57), p(103, 62)], [0.7] * 4, C.INK, sides=4)
    # The tail beam and its lashing, pointing back at the camera at rest.
    arm.beam((-8, 0, 440), (-46, 0, 640), 58, 58, C.WOOD, bevel=12)
    _rope_wrap(arm, (-10, 0, 452), (-24, 0, 528), 45, 5)
    return [base, arm]


def aim_arrow():
    m = Model("AimArrow")
    m.box((95, 0, 0), (190, 13, 5), C.PAPER, bevel=1)
    for k in range(3):
        m.box((28 + k * 56, 0, 3.2), (26, 13.4, 1), C.PLUME)
    m.slab([(185, -34), (262, 0), (185, 34), (200, 0)], 6, C.PLUME, plane="xy")
    return [m]


def coin():
    """Lies almost flat, like the artwork's line of coins, tilted so its spin shows."""
    m = Model("Coin")
    with m.at(pitch=24):
        m.lathe([(34, -8), (38, -6), (38, 6), (34, 8), (29, 8), (28, 5.6), (0.4, 5.6)],
                [C.COIN_RIM, C.COIN, C.COIN, C.COIN, C.COIN_RIM, C.COIN], sides=26, steel=0.6)
        m.lathe([(28, -5.6), (0.4, -5.6)], C.COIN, sides=26, steel=0.6)
        m.slab([(math.cos(a) * r, math.sin(a) * r) for k in range(10)
                for a, r in [(math.pi * k / 5, 15 if k % 2 == 0 else 7)]], 2.4, C.COIN_RIM, plane="xy", center=(0, 0, 6.4))
    return [m]


def crate_into(m, size):
    h = size
    e = size * 0.13
    m.box((0, 0, h / 2), (h - 6, h - 6, h - 6), C.WOOD_DARK, detail="wood")
    for a in (-1, 1):
        for b in (-1, 1):
            o = (h - e) / 2
            m.box((a * o, b * o, h / 2), (e, e, h), C.WOOD, bevel=1.5, detail="wood")
            m.box((0, a * o, h / 2 + b * o), (h - e, e, e), C.WOOD, detail="wood")
            m.box((a * o, 0, h / 2 + b * o), (e, h - e, e), C.WOOD, detail="wood")
    r = (h - e) / 2 - e * 0.4
    for a in (-1, 1):
        for tilt in (-1, 1):
            x = a * (h / 2 - e * 0.45)
            m.beam((x, -r * tilt, h / 2 - r), (x, r * tilt, h / 2 + r), e * 0.8, e * 0.5, C.WOOD_LIGHT, bevel=1)
            m.beam((-r * tilt, x, h / 2 - r), (r * tilt, x, h / 2 + r), e * 0.8, e * 0.5, C.WOOD_LIGHT, bevel=1)


def crate():
    m = Model("Crate")
    crate_into(m, 100)
    return [m]


def hay_bale():
    m = Model("HayBale")
    rng = random.Random(4)
    sx, sy, sz = 120, 190, 105
    m.box((0, 0, sz / 2), (sx, sy, sz), C.HAY, bevel=12, detail="hay")
    for y in (-48, 48):
        for (cx, cz, wx, wz) in ((0, sz, sx - 12, 3), (0, 1, sx - 12, 3)):
            m.box((cx, y, cz), (wx, 8, wz), C.HAY_BAND)
        for x in (-sx / 2, sx / 2):
            m.box((x, y, sz / 2), (3, 8, sz - 12), C.HAY_BAND)
    for _ in range(46):  # loose straw breaking the silhouette
        x, y = rng.uniform(-sx / 2, sx / 2), rng.uniform(-sy / 2, sy / 2)
        side = rng.random()
        if side < 0.4:
            p, d = (x, y, sz - 1), (rng.uniform(-9, 9), rng.uniform(-9, 9), rng.uniform(5, 12))
        else:
            p, d = (-sx / 2 + 1, y, rng.uniform(6, sz - 6)), (rng.uniform(-12, -5), rng.uniform(-9, 9), rng.uniform(-6, 8))
        m.tube([p, tuple(a + b for a, b in zip(p, d))], [2.2, 0.4], shade(C.HAY, rng.uniform(0.86, 1.08)), sides=4)
    return [m]


def spikes():
    """A pressure plate with a row of steel cones: pale tips, dark strip at the base (guide page 4)."""
    m = Model("Spikes")
    m.box((0, 0, 3), (130, 356, 8), C.IRON, bevel=3)
    m.box((0, 0, 6), (108, 332, 5), C.DEEP_RECESS)
    for y in range(-140, 141, 56):
        for x in (-26, 26):
            m.lathe([(17, 6), (13, 24), (6.5, 58)], [shade(C.STEEL_SHADE, 0.8), C.STEEL], center=(x, y + (14 if x > 0 else -14), 0), sides=10, steel=1.0)
            m.lathe([(6.5, 58), (0.3, 88)], C.STEEL_LIGHT, center=(x, y + (14 if x > 0 else -14), 0), sides=10, steel=1.0)
    return [m]


def barricade():
    """Planks lashed across two trestles, as in 02-barracks-flight.webp."""
    m = Model("Barricade")

    def leg():
        m.beam((0, 118, 0), (0, 112, 178), 27, 27, C.WOOD_LIGHT, bevel=3)
        m.beam((62, 138, 0), (2, 116, 120), 20, 20, C.WOOD, bevel=2)
        m.beam((-62, 138, 0), (-2, 116, 120), 20, 20, C.WOOD, bevel=2)
        _rope_wrap(m, (0, 113, 122), (0, 112.5, 146), 20, 3)

    m.both_sides(leg)
    m.beam((-15, -172, 138), (-15, 168, 126), 12, 34, C.WOOD, bevel=2)
    m.beam((-15, -160, 82), (-15, 176, 92), 12, 32, C.WOOD_LIGHT, bevel=2)
    m.beam((-15, -170, 44), (-15, 160, 34), 12, 32, C.WOOD, bevel=2)
    return [m]


def pickups():
    """A round shield to catch in the air (gives back an ability), and a mud patch to steer round."""
    shield = Model("ShieldPickup")
    with shield.at(pitch=90):  # its face toward the camera
        shield.lathe([(52, -3), (53, 3), (28, 8), (0.4, 10)], C.WOOD, sides=28, detail="wood", detail_size=90)
        shield.lathe([(52, -4), (60, -3), (60, 6), (52, 7)], C.STEEL_LIGHT, sides=28, steel=1.0)
        shield.lathe([(52, -3), (0.4, -3)], C.WOOD_DARK, sides=28, detail="wood", detail_size=90)
        for side in (-1, 1):
            shield.lathe([(17, side * 9), (13, side * 15), (0.4, side * 18)], C.STEEL, sides=16, steel=1.0)
        for turn in (0, 90):
            with shield.at(yaw=turn):
                for side in (-1, 1):
                    shield.box((0, 0, side * 8), (100, 13, 5), C.BANNER)

    mud = Model("MudPatch")
    rng = random.Random(21)
    for grow, z, color in ((1.0, 2.0, C.WOOD_DARK), (0.78, 3.6, shade(C.WOOD_DARK, 0.8))):
        rng.seed(21)
        mud.slab([(math.cos(a) * 170 * grow * r, math.sin(a) * 135 * grow * r)
                  for k in range(20) for a, r in [(2 * math.pi * k / 20, rng.uniform(0.82, 1.12))]], 3, color, plane="xy", center=(0, 0, z), detail="wash")
    for x, y, size in ((-60, 40, 24), (30, -50, 30), (70, 45, 18), (-20, -10, 16)):
        mud.ball((x, y, 4), (size, size, size * 0.55), shade(C.WOOD_DARK, 0.95), sides=12, stacks=6)
    return [shield, mud]


def scatter_props():
    """Things beside the lane. None of them collide."""
    barrel = Model("Barrel")
    barrel.lathe([(30, 0), (36, 22), (39, 48), (36, 74), (30, 96), (27, 96), (27, 91), (0.5, 91)], C.WOOD, sides=16, detail="wood")
    for r, z in ((34.5, 14), (39.4, 38), (39.4, 56), (34.5, 80)):
        barrel.lathe([(r, z), (r + 1.8, z + 1), (r + 1.8, z + 7), (r, z + 8)], C.IRON, sides=16)

    stack = Model("CrateStack")
    with stack.at((0, -58, 0), yaw=4):
        crate_into(stack, 105)
    with stack.at((4, 54, 0), yaw=-5):
        crate_into(stack, 100)
    with stack.at((0, -6, 105), yaw=8):
        crate_into(stack, 98)

    pole = Model("BannerPole")
    pole.cylinder((0, 0, 0), (0, 0, 520), 9, C.WOOD, end_radius=7, sides=10)
    pole.cylinder((0, -100, 478), (0, 100, 478), 7, C.WOOD_LIGHT, sides=10)
    for y in (-100, 0, 100):
        pole.ball((0, y, 478 if y else 526), 11, C.WOOD_LIGHT, sides=8, stacks=5)
    _cloth(pole, x=-10, half=74, top=468, bottom=150, notch=74)

    chest = Model("Chest")
    chest.box((0, 0, 32), (70, 108, 64), C.WOOD, bevel=3, detail="wood")
    chest.box((0, 0, 68), (76, 114, 14), C.WOOD_LIGHT, bevel=3, detail="wood")
    for y in (-40, 40):
        chest.box((-1, y, 38), (74, 9, 78), C.IRON)
    chest.box((-38, 0, 54), (5, 16, 22), C.STEEL_SHADE, bevel=2)

    bunk = Model("Bunk")
    for x in (-105, 105):
        for y in (-48, 48):
            bunk.box((x, y, 118), (18, 18, 236), C.WOOD, bevel=2, detail="wood")
    for z in (48, 146):
        for y in (-48, 48):
            bunk.box((0, y, z), (206, 9, 22), C.WOOD_LIGHT, detail="wood")
        for x in (-105, 105):
            bunk.box((x, 0, z + 34), (9, 92, 14), C.WOOD_LIGHT, detail="wood")
        bunk.box((0, 0, z + 14), (198, 86, 20), C.LINEN, bevel=8, detail="wash")
        bunk.ball((74, 0, z + 28), (24, 36, 11), C.PAPER, sides=12, stacks=6)
        bunk.ball((-20, 0, z + 22), (72, 44, 13), shade(C.LINEN, 0.93), sides=14, stacks=6)

    tuft = Model("GrassTuft")
    rng = random.Random(9)
    for k in range(9):
        a = rng.uniform(0, 6.28)
        lean = rng.uniform(10, 26)
        h = rng.uniform(26, 48)
        x, y = rng.uniform(-14, 14), rng.uniform(-18, 18)
        sway = lambda p: max(0.0, p.z / 50.0) * 0.6
        tuft.tube([(x, y, 0), (x + math.cos(a) * lean * 0.4, y + math.sin(a) * lean * 0.4, h * 0.6), (x + math.cos(a) * lean, y + math.sin(a) * lean, h)],
                  [3.4, 2.6, 0.2], C.LEAF if k % 2 else C.GRASS_DARK, sides=4, sway=sway)

    bush = Model("Bush")
    for (x, y, z, r, c) in ((0, 0, 150, 190, C.LEAF), (40, -170, 100, 140, C.LEAF_DARK), (-20, 180, 110, 150, C.LEAF),
                            (-90, -60, 90, 130, C.LEAF), (-80, 110, 70, 110, C.LEAF_DARK), (30, 60, 260, 130, C.LEAF)):
        _leaf_ball(bush, (x, y, z), r, c, rng)

    lava = Model("LavaCrack")
    lava.slab([(-150, -20), (-60, -46), (40, -18), (150, -30), (120, 8), (30, 30), (-70, 12)], 3, C.EMBER, plane="xy", center=(0, 0, 2), slot="Glow")
    lava.slab([(-90, -14), (-40, -28), (40, -6), (100, -14), (30, 12), (-50, 0)], 4, C.LAVA_CORE, plane="xy", center=(0, 0, 3), slot="Glow")
    return [barrel, stack, pole, chest, bunk, tuft, bush, lava]


def _leaf_ball(m, center, radius, color, rng):
    sides, stacks = 12, 7
    rings = []
    for s in range(stacks + 1):
        a = math.pi * (s / stacks - 0.5)
        rings.append([(center[0] + math.cos(t) * r, center[1] + math.sin(t) * r, center[2] + math.sin(a) * radius * 0.86)
                      for t in (2 * math.pi * k / sides for k in range(sides))
                      for r in [max(0.03, math.cos(a)) * radius * rng.uniform(0.9, 1.1)]])
    m.loft(rings, color, detail="wash")


def _cloth(m, x, half, top, bottom, notch, color=C.BANNER, sway=True):
    """A hanging banner with a swallow-tail, bent into a gentle wave."""
    rows, height = 6, top - bottom
    weight = (lambda p: ((top - p.z) / height) ** 1.5) if sway else None
    strips = []
    for r in range(rows + 1):
        t = r / rows
        z = top - height * t
        bulge = math.sin(t * math.pi * 1.5) * 9
        strips.append([(x - bulge - 2, -half, z), (x - bulge - 2, 0, z + (notch * max(0, t * rows - rows + 1))), (x - bulge - 2, half, z),
                       (x - bulge + 2, half, z), (x - bulge + 2, 0, z + (notch * max(0, t * rows - rows + 1))), (x - bulge + 2, -half, z)])
    m.loft(strips, color, detail="cloth", sway=weight)
    m.box((x, 0, top - 4), (8, half * 2 + 6, 12), shade(color, 0.8))


def markers():
    sign = Model("DistanceSign")
    sign.beam((0, 0, 0), (0, 0, 218), 17, 17, C.WOOD_DARK, bevel=2)
    sign.slab([(-86, 150), (72, 146), (104, 184), (76, 222), (-88, 218)], 12, C.WOOD_LIGHT, plane="yz", center=(-13, 0, 0), detail="wood")

    flag = Model("BestFlag")
    flag.cylinder((0, 0, 0), (0, 0, 500), 7, C.WOOD_LIGHT, sides=10)
    flag.ball((0, 0, 506), 13, C.COIN, steel=0.6)
    _pennant(flag, (0, 0, 470), 190, 62, C.COIN)
    return [sign, flag]


def _pennant(m, base, length, half_height, color):
    """A long flag streaming to +Y."""
    x0, y0, z0 = base
    steps = 7
    rings = []
    for k in range(steps + 1):
        t = k / steps
        h = half_height * (1 - t * 0.75)
        wave = math.sin(t * 5.5) * 12 * t
        y = y0 + length * t
        rings.append([(x0 + wave - 2, y, z0 + h), (x0 + wave + 2, y, z0 + h), (x0 + wave + 2, y, z0 - h), (x0 + wave - 2, y, z0 - h)])
    m.loft(rings, color, detail="cloth", sway=lambda p: ((p.y - y0) / length) ** 1.2)


def effects():
    """One-shot shapes the feel subsystem scales and fades, and the debris pieces."""
    ring = Model("DustRing")
    for k in range(14):
        a = 2 * math.pi * k / 14
        r = 100
        size = 26 if k % 2 else 20
        ring.ball((math.cos(a) * r, math.sin(a) * r, size * 0.5), (size, size, size * 0.8), C.PAPER, sides=8, stacks=5)

    marker = Model("LandingRing")  # lies on the ground under the knight, so the player can judge the landing
    marker.lathe([(78, 0), (78, 2), (100, 2), (100, 0)], C.SLASH, sides=40, cap=False, slot="Glow")
    for k in range(4):
        a = math.pi * (k / 2 + 0.25)
        marker.box((math.cos(a) * 118, math.sin(a) * 118, 1), (40, 14, 2), C.SLASH, yaw=math.degrees(a), slot="Glow")

    stroke = Model("SlashStroke")  # sweeps along +X from the sword
    arc = [(-150 + 330 * t, math.sin(t * math.pi) * 46, 0) for t in (k / 12 for k in range(13))]
    stroke.tube(arc, [max(0.3, 9 * math.sin(math.pi * k / 12)) for k in range(13)], C.SLASH, sides=6, flatten=0.3, slot="Glow")

    line = Model("SpeedLine")
    line.tube([(-100, 0, 0), (0, 0, 0), (100, 0, 0)], [0.05, 1.0, 0.05], C.SLASH, sides=4, slot="Glow")

    puff = Model("Puff")
    puff.ball((0, 0, 0), 50, C.PAPER, sides=10, stacks=6)
    splinter = Model("Splinter")
    splinter.loft([[(x, y * s, z * s) for y, z in ((-12, -9), (12, -9), (12, 9), (-12, 9))] for x, s in ((-60, 0.5), (-30, 1), (34, 1), (62, 0.2))],
                  C.WOOD_LIGHT, detail="wood")
    straw = Model("Straw")
    straw.box((0, 0, 0), (100, 9, 5), C.HAY)
    spark = Model("Spark")
    spark.slab([(math.cos(math.pi * k / 4) * (50 if k % 2 == 0 else 15), math.sin(math.pi * k / 4) * (50 if k % 2 == 0 else 15)) for k in range(8)],
               10, C.FLAME_CORE, plane="yz", slot="Glow")
    blob = Model("MudBlob")
    blob.ball((0, 0, 0), 50, C.WOOD_DARK, sides=9, stacks=5)
    star = Model("SmashStar")  # a comic-book burst facing the camera, behind whatever was smashed
    for size, color, x in ((1.0, C.FLAME, 0), (0.72, C.SLASH, -4)):
        star.slab([(math.cos(math.pi * k / 11) * r * size, math.sin(math.pi * k / 11) * r * size)
                   for k in range(22) for r in [(100 if k % 4 == 0 else 80) if k % 2 == 0 else 46]], 3, color, plane="yz", center=(x, 0, 0), slot="Glow")
    return [ring, marker, stroke, line, puff, blob, star, splinter, straw, spark]


def build():
    return (catapult() + aim_arrow() + coin() + crate() + hay_bale() + spikes() + barricade() + pickups() + scatter_props()
            + markers() + effects())
