"""The knight (one model per joint, posed in game by UFlingKnightRig) and the guards.

Knight proportions follow 03-knight-turnaround.webp: six helmets tall, 180 cm. Each part is modelled
around its own joint, in the standing pose: arms and legs hang down along -Z, facing +X.
The joint positions live in Project Settings > Knight Fling > Knight Rig.
"""
import math

import palette as C
from kit import Model, shade


def helmet():
    """Joint: the neck. Tall steel helmet, pointed crown, a ridge down the face and a dark visor slit."""
    m = Model("KnightHelmet")
    # Rings from the collar up; the front (+X) is pushed out into the faceted face plate.
    profile = [(12.0, 0), (13.6, 3), (14.4, 9), (14.6, 15), (13.6, 20), (10.8, 25), (6.0, 29), (1.2, 32.5)]
    sides = 20
    rings = []
    for r, z in profile:
        ring = []
        for k in range(sides):
            a = 2 * math.pi * k / sides
            x, y = math.cos(a) * r * 1.08, math.sin(a) * r * 0.94
            if z < 16:
                x += max(0.0, math.cos(a)) ** 4 * (3.4 if z < 12 else 2.4)
                z_drop = -max(0.0, math.cos(a)) ** 6 * (4.0 if z == 0 else 0.0)
            else:
                z_drop = 0.0
            ring.append((x, y, z + z_drop))
        rings.append(ring)
    m.loft(rings, C.STEEL, steel=1.0)
    # Raised ridge from chin to crown and round to the nape, so the back view has a centre line.
    front = [(17.6, 0, -2), (18.4, 0, 8), (17.8, 0, 15), (15.0, 0, 20), (11.4, 0, 25.4), (6.2, 0, 29.8), (0, 0, 33.4)]
    back = [(0, 0, 33.4), (-6.4, 0, 29.6), (-11.8, 0, 25), (-14.9, 0, 19.5), (-15.9, 0, 12), (-15.0, 0, 3)]
    m.tube(front, [0.9] * 7, C.STEEL_LIGHT, sides=6, steel=1.0)
    m.tube(back, [0.9] * 6, C.STEEL_LIGHT, sides=6, steel=1.0)
    # Visor slit: a dark band hugging the face.
    slit = [(math.cos(a) * 16.6 + max(0.0, math.cos(a)) ** 4 * 2.6, math.sin(a) * 14.4, 14.4)
            for a in (math.radians(d) for d in range(-68, 69, 17))]
    m.tube(slit, [1.4] * len(slit), C.VISOR, sides=6)
    # Lower rim and red lining.
    m.lathe([(12.8, -1.2), (14.2, -0.6), (14.2, 1.6), (12.8, 2.0)], C.STEEL_SHADE, squash=(1.06, 0.95), sides=20, steel=1.0)
    m.lathe([(10.5, -4), (11.5, -0.5)], C.PLUME_GUIDE, sides=16)
    # Plume socket.
    m.cylinder((-3.0, 0, 30.5), (-7.5, 0, 34.0), 2.4, C.LEATHER, end_radius=2.8, sides=10)
    return [m]


def plume():
    """Three joints, each trailing along -X from the one before. Broad in the middle, a sharp tip."""
    spans = [
        ("KnightPlumeRoot", [(0, 0, 0), (-8, 0, 4.0), (-17, 0, 6.0), (-27, 0, 5.6)], [2.4, 5.4, 7.4, 8.0]),
        ("KnightPlumeMid", [(1.5, 0, 0), (-9, 0, -1.6), (-19, 0, -5.0), (-28, 0, -9.0)], [8.0, 7.8, 6.8, 5.4]),
        ("KnightPlumeTip", [(1.5, 0, 0), (-10, 0, -3.4), (-20, 0, -4.6), (-32, 0, -2.0)], [5.4, 4.2, 2.6, 0.3]),
    ]
    models = []
    for name, path, radii in spans:
        m = Model(name)
        # Thin side to side, tall top to bottom.
        m.tube(path, [r * 0.62 for r in radii], C.PLUME, sides=10, flatten=1.6)
        # The darker underside stripe the artwork paints along the feather.
        under = [(x, y, z - r * 0.5) for (x, y, z), r in zip(path, radii)]
        m.tube(under, [r * 0.68 for r in radii], shade(C.PLUME, 0.72), sides=8, flatten=0.95)
        models.append(m)
    return models


def torso():
    """Joint: the pelvis (belt line). Cuirass, belt, collar and the two big shoulder caps."""
    m = Model("KnightTorso")
    sides = 20

    def ring(z, half_width, half_depth, ridge=0.0):
        points = []
        for k in range(sides):
            a = 2 * math.pi * k / sides
            c, s = math.cos(a), math.sin(a)
            # A squarish oval with a vertical ridge down chest and back.
            x = math.copysign(abs(c) ** 0.8, c) * half_depth + math.copysign(ridge * abs(c) ** 8, c)
            points.append((x, math.copysign(abs(s) ** 0.75, s) * half_width, z))
        return points

    m.loft([ring(2, 16.5, 11.5), ring(8, 16.8, 12.5, 0.8), ring(18, 19.0, 14.5, 1.8), ring(28, 20.6, 15.2, 2.0),
            ring(35, 19.8, 13.4, 1.4), ring(40, 15.0, 10.6, 0.6), ring(43, 10.5, 9.4)], C.STEEL, steel=1.0)
    m.loft([ring(-2.6, 17.2, 12.4), ring(3.2, 17.2, 12.4)], C.LEATHER)
    m.box((13.0, 0, 0.4), (2.2, 6.5, 5.0), C.COIN_RIM, bevel=0.8)
    m.lathe([(10.8, 39.5), (12.6, 42.5), (12.2, 46), (10.2, 47)], C.LEATHER, sides=16)

    def shoulder_cap():
        with m.at((0, 22.5, 38), roll=-24):
            m.lathe([(13.6, -9.5), (14.6, -8.6), (13.8, -3), (11.0, 3.2), (6.0, 7.2), (0.6, 8.6)], C.STEEL,
                    squash=(1.02, 0.86), sides=18, steel=1.0)
            m.lathe([(13.4, -10.8), (15.2, -10.4), (15.2, -8.2), (13.8, -7.8)], C.STEEL_SHADE, squash=(1.02, 0.86), sides=18, steel=1.0)

    m.both_sides(shoulder_cap)
    return [m]


def skirt():
    """Joint: the pelvis. Kept apart from the legs so a tumble stays readable; the hem flares."""
    m = Model("KnightSkirt")
    sides = 20

    def ring(z, half_width, half_depth, wave):
        return [(math.cos(a) * half_depth * (1 + wave * math.cos(5 * a)), math.sin(a) * half_width * (1 + wave * math.cos(5 * a)), z)
                for a in (2 * math.pi * k / sides for k in range(sides))]

    flutter = lambda p: max(0.0, (-p.z - 12) / 34.0) * 0.35
    m.loft([ring(0, 16.6, 11.8, 0), ring(-12, 20.5, 15.5, 0.01), ring(-28, 25.5, 19.5, 0.03), ring(-44, 29.0, 23.0, 0.05),
            ring(-43, 26.5, 20.5, 0.05), ring(-20, 20.0, 15.0, 0.02)], C.TUNIC, detail="cloth", sway=flutter)
    return [m]


def arms():
    """UpperArm joint: the shoulder. Forearm joint: the elbow. The left forearm carries the shield, the right the sword."""
    upper = Model("KnightUpperArm")
    upper.ball((0, 0, 0), 8.6, C.SLEEVE)
    upper.tube([(0, 0, 2), (0, 0, -10), (0, 0, -22), (0, 0, -30)], [8.4, 8.0, 7.4, 7.0], C.SLEEVE, sides=12)

    def forearm(m):
        m.ball((0, 0, 0), 7.4, C.SLEEVE)
        m.lathe([(8.8, -3.5), (8.4, -7), (6.2, -23), (5.8, -25)], C.STEEL, sides=14, steel=1.0)
        m.lathe([(8.6, -4.6), (9.5, -4.2), (9.4, -2.4), (8.4, -2.2)], C.STEEL_LIGHT, sides=14, steel=1.0)

    left = Model("KnightForearmL")
    forearm(left)
    left.ball((0, 0, -31), (4.8, 3.6, 6.4), C.SKIN, sides=10, stacks=6)
    for spread in (-3.4, -1.2, 1.0, 3.2):
        left.tube([(spread, 0, -34), (spread * 1.5, 0, -42)], [1.5, 1.1], C.SKIN, sides=6)
    # Round shield strapped outside the forearm, its face pointing away from the body (-Y).
    with left.at((3, -11.5, -15), roll=90):
        left.lathe([(27.0, -1.2), (27.4, 1.6), (14, 3.4), (0.4, 4.2)], C.WOOD, sides=28, detail="wood", detail_size=60)
        left.lathe([(27.0, -2.2), (30.4, -1.6), (30.4, 2.6), (27.0, 3.2)], C.WOOD_LIGHT, sides=28)
        left.lathe([(30.0, -1.4), (0.4, -1.4)], C.WOOD_DARK, sides=28, detail="wood", detail_size=60)
        left.lathe([(6.5, 3.6), (5.4, 6.4), (0.4, 7.6)], C.STEEL, sides=14, steel=1.0)
        for y in (-13.5, -4.5, 4.5, 13.5):
            half = math.sqrt(max(0.0, 27.0 ** 2 - y ** 2)) - 1
            left.box((0, y, -2.2), (half * 2, 0.7, 0.8), C.INK)

    right = Model("KnightForearmR")
    forearm(right)
    right.ball((0.5, 0, -31), (5.4, 4.4, 6.0), C.SKIN, sides=10, stacks=6)
    # The sword points forward out of the fist (+X).
    with right.at((0, 0, -31.5), pitch=6):
        right.cylinder((-9, 0, 0), (8, 0, 0), 1.9, C.LEATHER, sides=8)
        right.ball((-11, 0, 0), 3.2, C.WOOD_DARK, sides=10, stacks=6)
        right.box((9, 0, 0), (3.4, 4.0, 22), C.WOOD_LIGHT, bevel=0.8)
        blade = lambda x, h, t: [(x, 0, h), (x, t, 0), (x, 0, -h), (x, -t, 0)]
        right.loft([blade(10.5, 5.0, 1.5), blade(66, 4.2, 1.2), blade(80, 0.15, 0.1)],
                   [C.STEEL_LIGHT, C.STEEL, C.STEEL, C.STEEL_LIGHT] * 2 + [C.STEEL, C.STEEL], steel=1.0)
    return [upper, left, right]


def legs():
    """Thigh joint: the hip. Shin joint: the knee, with the tall tan boot."""
    thigh = Model("KnightThigh")
    thigh.tube([(0, 0, 4), (0, 0, -12), (0, 0, -30), (0, 0, -44), (0, 0, -54)], [9.5, 10.2, 9.6, 9.8, 7.6], C.TROUSER, sides=12)
    shin = Model("KnightShin")
    shin.ball((0, 0, 0), 8.6, C.TROUSER)
    shin.lathe([(8.4, -1), (10.4, -3), (10.2, -14), (8.6, -15.4)], C.BOOT, sides=14)
    shin.lathe([(8.6, -14), (7.2, -28), (7.0, -36), (8.0, -42), (8.0, -47)], shade(C.BOOT, 0.94), sides=14)
    outline = lambda z, grow: [(math.cos(a) * (14.5 + grow) + 6.5, math.sin(a) * (7.4 + grow * 0.7), z)
                               for a in (2 * math.pi * k / 14 for k in range(14))]
    shin.loft([outline(-49.5, 0), outline(-44, 0), outline(-38, -5)], C.BOOT)
    shin.loft([outline(-53, 0.6), outline(-49.4, 0.8)], C.LEATHER)
    return [thigh, shin]


def _guard_body(m, lean, arm_paths, leg_paths):
    """Kettle hat, bearded face, tan coat over dark trousers, boots. Paths are joint chains in cm."""
    for path in leg_paths:
        m.tube(path[:3], [10, 9, 7.5], C.TROUSER, sides=10)
        m.tube([path[1], path[2]], [8.6, 8.4], C.BOOT, sides=10)
        foot = path[2]
        m.box((foot[0] + 6, foot[1], foot[2] + 3), (30, 13, 9), C.BOOT, bevel=3)
    with m.at((0, 0, 84), pitch=lean):
        m.lathe([(26, -32), (24.5, -30), (18.5, 0), (20.5, 18), (21.5, 36), (17, 48), (8.5, 54)], C.GUARD_COAT,
                sides=16, squash=(0.86, 1.0), detail="cloth")
        m.lathe([(19.4, -3.5), (19.4, 2.5)], C.LEATHER, sides=16, squash=(0.9, 1.02))
        m.ball((1, 0, 66), (11, 10.5, 12.5), C.SKIN)
        m.ball((5, 0, 60), (9.0, 9.6, 9.5), C.GUARD_BEARD)
        m.ball((13, 0, 66.5), (2.8, 2.4, 3.0), C.SKIN, sides=8, stacks=5)
        for y in (-4.2, 4.2):
            m.ball((11.4, y, 70), (1.2, 1.4, 1.8), C.INK, sides=6, stacks=4)
        m.lathe([(18.5, 72), (19, 73.4), (12.4, 76.5), (11.6, 83), (7, 88), (0.6, 90)], C.STEEL, sides=18, steel=1.0)
        for path in arm_paths:
            m.tube(path, [8.4, 7.4, 5.6], C.GUARD_COAT, sides=10, detail="cloth")
            m.ball(path[-1], 5.6, C.SKIN, sides=10, stacks=6)


def _spear(m, start, end):
    m.cylinder(start, end, 2.6, C.WOOD_LIGHT, sides=8)
    dx, dy, dz = (e - s for s, e in zip(start, end))
    length = math.sqrt(dx * dx + dy * dy + dz * dz)
    u = (dx / length, dy / length, dz / length)
    at = lambda d: tuple(e + c * d for e, c in zip(end, u))
    m.cylinder(at(-6), at(2), 3.6, C.LEATHER, sides=8)
    m.tube([at(0), at(10), at(34)], [2.0, 7.5, 0.2], C.STEEL_LIGHT, sides=4, flatten=0.45, steel=1.0)


def guards():
    """Guard faces -X (toward the knight), braced with a spear. GuardHit is the same man bowled over backwards."""
    ready = Model("Guard")
    with ready.at(yaw=180):
        _guard_body(ready, -8,
                    [[(2, -21, 42), (16, -30, 24), (30, -12, 20)], [(2, 21, 42), (6, 34, 22), (14, 20, 6)]],
                    [[(0, -11, 58), (16, -15, 32), (10, -18, 0)], [(0, 11, 58), (-6, 17, 30), (-22, 20, 0)]])
        _spear(ready, (-22, 34, 70), (74, -42, 150))

    hit = Model("GuardHit")
    with hit.at(yaw=180):
        _guard_body(hit, 26,
                    [[(2, -21, 42), (12, -40, 54), (18, -52, 74)], [(2, 21, 42), (12, 42, 48), (20, 58, 62)]],
                    [[(0, -11, 58), (24, -16, 44), (40, -20, 22)], [(0, 11, 58), (18, 18, 38), (30, 26, 6)]])
    return [ready, hit]


def build():
    return helmet() + plume() + torso() + skirt() + arms() + legs() + guards()
