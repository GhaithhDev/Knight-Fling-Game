"""The castle: one 50 m scenery module per section of the track, the landmarks standing across the lane,
and the painted backdrops on the horizon.

Modules run from X = 0 to X = LENGTH, repeat end to end, and match UFlingTrackSettings::ChunkLength.
The knight never flies above the flight ceiling (Project Settings > Track), so every arch clears it:
gates have CLEAR cm of headroom at the centre of the lane.
"""
import math
import random

import palette as C
from kit import Model, shade
from props import _cloth, _pennant

LENGTH = 5000
CLEAR = 1300          # lowest thing over the middle of the lane, in cm
ROAD_HALF = 450       # half the 8 m road plus its kerb
HALL_HALF = 700       # half the width of the barracks hall
HALL_SPRING = 640     # height where the vault starts to curve
BAY = 1250            # distance between two pairs of pillars


# -- ground ------------------------------------------------------------------------------------------

def _roll(x, y, seed):
    """Height of the rolling ground beside the lane. Repeats every module so the seams line up."""
    side = 1 if y > 0 else 2
    away = max(0.0, (abs(y) - 1500) / 1000.0)
    w = 2 * math.pi * x / LENGTH
    wave = math.sin(w + side * 2.1 + seed) + 0.6 * math.sin(2 * w + side * 1.3 + abs(y) * 0.0011)
    return min(away, 4.5) * (70 + 60 * wave) if away > 0 else 0.0


def _ground(m, inner, near_color, far_color, detail, seed=0, left=lambda x: 1.0):
    """Rolling ground on both sides of the lane from 'inner' outward, flat where it meets the lane. left(x) scales
    the hills on the left, to level them where a side road crosses."""
    rows = [inner, 900, 1500, 2100, 2900, 3900, 5200, 7000, 9500]
    rows = [r for r in rows if r >= inner]
    columns = 20
    for sign in (-1, 1):
        lift = left if sign < 0 else lambda x: 1.0
        points = [(x, sign * y, _roll(x, sign * y, seed) * lift(x)) for y in rows for x in (LENGTH * i / columns for i in range(columns + 1))]
        faces, colors = [], []
        for r in range(len(rows) - 1):
            for i in range(columns):
                a = r * (columns + 1) + i
                quad = (a, a + 1, a + columns + 2, a + columns + 1)
                faces.append(quad if sign > 0 else tuple(reversed(quad)))
                colors.append(near_color if r < 3 else far_color)
        m.add(points, faces, colors, detail=detail)


def _patch(m, center, rx, ry, color, rng, z=2.5):
    outline = []
    for k in range(18):
        a = 2 * math.pi * k / 18
        r = rng.uniform(0.72, 1.1)
        outline.append((math.cos(a) * rx * r, math.sin(a) * ry * r))
    m.slab(outline, 2, color, plane="xy", center=(center[0], center[1], z), detail="wash")


def field():
    """0 to 100 m: the grass field of the aiming view."""
    m = Model("ModuleField")
    m.box((LENGTH / 2, 0, -10), (LENGTH, 1800, 20), C.GRASS, detail="grass")
    _ground(m, 900, C.GRASS, C.GRASS_FAR, "grass")
    rng = random.Random(3)
    for x, y, rx, ry in ((500, -330, 230, 90), (1500, 420, 260, 80), (2350, -520, 300, 90), (3300, 260, 200, 70), (4350, -260, 260, 80), (4100, 720, 240, 80)):
        _patch(m, (x, y), rx, ry, C.DIRT, rng)
    return m


def _road(m, color, detail="flagstone"):
    m.box((LENGTH / 2, 0, -10), (LENGTH, ROAD_HALF * 2, 20), color, detail=detail)


def _parapet(m, color, merlon=200, gap=200, height=78, top=62, left_gap=None):
    """A low battlemented wall along both edges of the road. left_gap (start, end) leaves the left one open."""
    def side(opening=None):
        start, end = opening or (LENGTH, LENGTH)
        for a, b in ((0, start), (end, LENGTH)):
            if b > a:
                m.box(((a + b) / 2, ROAD_HALF + 40, height / 2 - 60), (b - a, 90, height + 120), color, detail="blocks")
        x = (merlon + gap) / 2
        while x < LENGTH:
            if start - merlon / 2 < x < end + merlon / 2:
                x += merlon + gap
                continue
            m.box((x, ROAD_HALF + 40, height + top / 2), (merlon, 96, top), color, bevel=8, detail="wash")
            m.box((x, ROAD_HALF + 40, height + top + 4), (merlon + 14, 110, 14), shade(color, 1.07), bevel=5)
            x += merlon + gap
    side()
    with m.mirrored():
        side(left_gap)


def causeway():
    """100 to 250 m: the sunlit limestone road between battlements, fields beyond (guide page 1)."""
    m = Model("ModuleCauseway")
    _road(m, C.LIMESTONE)
    _parapet(m, C.LIMESTONE)
    _ground(m, 520, C.GRASS, C.GRASS_FAR, "grass", seed=1.4)
    return m


# -- barracks ----------------------------------------------------------------------------------------

def _arc(half, spring, rise, segments):
    return [(half * math.cos(math.pi * k / segments), spring + rise * math.sin(math.pi * k / segments)) for k in range(segments + 1)]


def _shell(m, x0, x1, half, spring, rise, thickness, color, detail, segments=16):
    """An arch-shaped tunnel lining: the inside is the visible face."""
    inner = _arc(half, spring, rise, segments)
    outer = _arc(half + thickness, spring, rise + thickness, segments)
    rings = [[(x, y, z) for y, z in inner + list(reversed(outer))] for x in (x0, x1)]
    m.loft(rings, color, detail=detail)


def barracks():
    """250 to 550 m: the vaulted hall. Pillars every BAY, a rib over each pair, dark recesses between."""
    m = Model("ModuleBarracks")
    m.box((LENGTH / 2, 0, -10), (LENGTH, HALL_HALF * 2 + 40, 20), C.SLATE_FLOOR, detail="flagstone")
    rise = HALL_HALF + 40
    _shell(m, 0, LENGTH, HALL_HALF, HALL_SPRING, rise, 60, C.SLATE, "blocks")

    def side():
        m.box((LENGTH / 2, HALL_HALF + 30, HALL_SPRING / 2), (LENGTH, 60, HALL_SPRING), C.SLATE, detail="blocks")
        m.box((LENGTH / 2, HALL_HALF - 8, 26), (LENGTH, 20, 52), shade(C.SLATE, 0.8))
        for bay in range(int(LENGTH / BAY)):
            x = BAY * (bay + 0.5)
            y = HALL_HALF - 62
            m.box((x, y, 60), (212, 150, 120), C.SLATE_LIGHT, bevel=12, detail="wash")                  # plinth
            m.box((x, y, 128), (184, 134, 20), shade(C.SLATE_LIGHT, 1.08), bevel=8)
            m.box((x, y, 360), (156, 118, 470), C.SLATE_LIGHT, bevel=14, detail="wash")                 # shaft
            m.box((x, y, 606), (196, 142, 30), shade(C.SLATE_LIGHT, 0.92), bevel=8)
            m.box((x, y, 640), (226, 160, 44), shade(C.SLATE_LIGHT, 1.08), bevel=10)                    # capital
            # Blind arch in the wall between this pillar and the next.
            recess = [(u, v) for u, v in _arc(330, 380, 250, 12)] + [(-330, 10), (330, 10)]
            m.slab([(x + BAY / 2 + u, v) for u, v in recess] if x + BAY / 2 < LENGTH else [(u, v) for u, v in recess],
                   8, shade(C.SLATE, 0.8), plane="xz", center=(0, HALL_HALF - 3, 0), detail="blocks")
            _torch(m, (x, y - 62, 330))
            # A banner on the wall between two pillars, as in 02-barracks-flight.webp.
            with m.at((x + BAY / 2 if x + BAY / 2 < LENGTH else 0, HALL_HALF - 24, 0), yaw=90):
                _cloth(m, 0, 62, 560, 285, 70, sway=False)
                m.cylinder((0, -84, 566), (0, 84, 566), 7, C.WOOD, sides=8)

    m.both_sides(side)
    for bay in range(int(LENGTH / BAY)):  # ribs
        x = BAY * (bay + 0.5)
        inner = HALL_HALF - 118
        ring = lambda half, up: _arc(half, 662, up, 18)
        a, b = ring(inner, rise - 70), ring(HALL_HALF + 20, rise + 10)
        m.loft([[(px, y, z) for y, z in a + list(reversed(b))] for px in (x - 70, x + 70)], C.SLATE_LIGHT, detail="wash")
    return m


def _torch(m, at):
    """Bracket and flame on the lane side of a pillar (authored on +Y, so the lane is toward -Y)."""
    x, y, z = at
    m.box((x, y - 4, z), (22, 8, 74), C.IRON, bevel=2)
    m.tube([(x, y - 6, z - 18), (x, y - 30, z + 6), (x, y - 34, z + 34)], [6, 5, 6], C.IRON, sides=8)
    m.lathe([(8, 34), (17, 58), (19, 62), (14, 62)], C.LEATHER, center=(x, y - 34, z), sides=10)
    flame(m, (x, y - 34, z + 58), 1.0)


def flame(m, at, scale):
    x, y, z = at
    sway = lambda p: max(0.0, (p.z - z) / (90 * scale)) * 0.8
    outer = [(6, 0), (17, 14), (21, 30), (15, 54), (7, 76), (0.4, 98)]
    core = [(4, 6), (11, 20), (12, 32), (6, 52), (0.4, 66)]
    m.lathe([(r * scale, h * scale) for r, h in outer], C.FLAME_EDGE, center=at, sides=9, slot="Glow", sway=sway)
    m.lathe([(r * scale * 1.0, h * scale) for r, h in outer[1:4]] + [(0.4, 80 * scale)], C.FLAME, center=(x - 7 * scale, y, z), sides=9, slot="Glow", sway=sway)
    m.lathe([(r * scale, h * scale) for r, h in core], C.FLAME_CORE, center=(x - 15 * scale, y, z), sides=9, slot="Glow", sway=sway)


# -- dragon road ---------------------------------------------------------------------------------------

def dragon_road():
    """550 to 800 m: a bridge over lava between basalt cliffs, forked horns on its supports (guide page 5)."""
    m = Model("ModuleDragonRoad")
    _road(m, C.ROOST_STONE)
    _parapet(m, C.ROOST_STONE)
    rng = random.Random(12)

    def side():
        m.box((LENGTH / 2, ROAD_HALF + 20, -560), (LENGTH, 120, 1100), shade(C.ROOST_STONE, 0.72), detail="blocks")
        for x in (625, 1875, 3125, 4375):
            m.box((x, ROAD_HALF + 110, -520), (190, 190, 1180), shade(C.ROOST_STONE, 0.8), bevel=14, detail="blocks", taper=0.8)
            for tilt in (-1, 1):
                m.tube([(x, ROAD_HALF + 100, 40), (x + tilt * 46, ROAD_HALF + 116, 170), (x + tilt * 74, ROAD_HALF + 110, 290), (x + tilt * 60, ROAD_HALF + 92, 390)],
                       [36, 28, 17, 1.5], C.BASALT_DARK, sides=7)
        m.box((LENGTH / 2, 1500, -900), (LENGTH, 2200, 20), C.EMBER, slot="Glow")
        for k in range(7):
            _glow_patch(m, (LENGTH * (k + 0.5) / 7, rng.uniform(900, 2200)), rng)

    m.both_sides(side)
    for sign in (-1, 1):
        _cliff(m, sign, rng)
    return m


def _glow_patch(m, at, rng):
    outline = [(math.cos(a) * rng.uniform(200, 420), math.sin(a) * rng.uniform(60, 150)) for a in (2 * math.pi * k / 12 for k in range(12))]
    m.slab(outline, 6, C.LAVA_CORE, plane="xy", center=(at[0], at[1], -884), slot="Glow")


def _cliff(m, sign, rng):
    """Jagged basalt columns lining the lava, repeating every module."""
    x = 0
    while x < LENGTH:
        width = min(rng.uniform(260, 520), LENGTH - x)
        for depth, low, high, color in ((2350, 100, 700, C.BASALT_DARK), (3000, 700, 1700, C.BASALT)):
            top = rng.uniform(low, high)
            y = sign * (depth + rng.uniform(-120, 160))
            m.box((x + width / 2, y, (top - 900) / 2), (width * 1.12, 620, top + 900), color, yaw=rng.uniform(-9, 9),
                  bevel=70, taper=rng.uniform(0.55, 0.85), detail="wash")
        x += width


# -- landmarks -------------------------------------------------------------------------------------------

def _crenels(m, start, end, z, depth, color, size=130):
    """Merlons along a straight wall top running across the lane (Y)."""
    count = max(1, round((end - start) / (size * 1.7)))
    step = (end - start) / count
    for k in range(count):
        m.box((depth[0], start + step * (k + 0.5), z + 60), (depth[1], size, 120), color, bevel=8)


def _round_tower(m, center, radius, height, color, detail="blocks"):
    x, y = center
    m.lathe([(radius * 1.08, 0), (radius, 160), (radius * 0.97, height - 330), (radius * 1.1, height - 230), (radius * 1.1, height), (radius * 0.9, height)],
            color, center=(x, y, 0), sides=30, detail=detail)
    for k in range(14):
        a = 2 * math.pi * k / 14
        m.box((x + math.cos(a) * radius * 1.02, y + math.sin(a) * radius * 1.02, height + 62), (radius * 0.17, radius * 0.27, 135),
              shade(color, 1.03), yaw=math.degrees(a), bevel=8)


def _hoarding(m, center, radius, z):
    """The wooden gallery hung on the outside of a tower."""
    x, y = center
    with m.at((x - radius * 0.55, y, z)):
        m.box((-radius * 0.5, 0, 0), (radius * 0.55, radius * 1.5, 190), C.WOOD, bevel=6, detail="wood")
        m.slab([(-radius * 0.92, 95), (-radius * 0.5, 210), (0, 260), (0, 95)], radius * 1.65, C.WOOD_DARK, plane="xz", detail="wood")
        for k in (-0.6, -0.2, 0.2, 0.6):
            m.beam((-radius * 0.66, radius * k, -95), (-radius * 0.2, radius * k, -290), 26, 26, C.WOOD_DARK)
            m.box((-radius * 0.785, radius * k, 20), (8, 60, 60), C.INK)


def _portcullis(m, x, half, bottom, top, color=C.IRON):
    for k in range(-4, 5):
        y = half * k / 4.6
        m.box((x, y, (bottom + top) / 2 + 30), (16, 18, top - bottom), color)
        m.lathe([(13, 0), (0.4, -46)], color, center=(x, y, bottom + 32), sides=6)
    z = bottom + 90
    while z < top:
        m.box((x, 0, z), (13, half * 2, 17), color)
        z += 110


def _arch_trim(m, x, half, spring, rise, width, color, depth=70):
    """A raised band of stone round an opening."""
    inner = [(half, 0)] + _arc(half, spring, rise, 16) + [(-half, 0)]
    outer = [(half + width, 0)] + _arc(half + width, spring, rise + width, 16) + [(-half - width, 0)]
    n = len(inner)
    for i in range(n - 1):
        quad = [inner[i], inner[i + 1], outer[i + 1], outer[i]]
        m.slab(quad, depth, color if i % 2 else shade(color, 0.93), plane="yz", center=(x, 0, 0))


def _heraldic_shield(m, x, z, size):
    outline = [(-1, 1.1), (1, 1.1), (1, 0), (0.75, -0.7), (0, -1.25), (-0.75, -0.7), (-1, 0)]
    m.slab([(u * size, v * size) for u, v in outline], 26, C.COIN_RIM, plane="yz", center=(x, 0, z))
    m.slab([(u * size * 0.84, v * size * 0.86) for u, v in outline], 34, C.LEATHER, plane="yz", center=(x, 0, z))
    # A rampant lion, simplified to blocks that read from the catapult.
    lion = [(-0.45, -0.75), (-0.2, -0.3), (-0.5, 0.05), (-0.2, 0.2), (-0.35, 0.65), (0.05, 0.9), (0.4, 0.7), (0.25, 0.4),
            (0.6, 0.35), (0.3, 0.1), (0.55, -0.2), (0.15, -0.3), (0.4, -0.75), (0.1, -0.6), (-0.05, -0.35)]
    m.slab([(u * size * 0.8, v * size * 0.8) for u, v in lion], 42, C.COIN, plane="yz", center=(x, 0, z))


def gatehouse():
    """100 m: the twin-towered gatehouse the catapult points at."""
    m = Model("Gatehouse")
    stone = C.LIMESTONE
    half, spring = 480, CLEAR - 260
    m.arch_wall(0, 520, 1500, 1900, half, spring, stone, detail="blocks")
    _arch_trim(m, -262, half, spring, half, 90, shade(stone, 1.06))
    _crenels(m, -1100, 1100, 1900, (-200, 120), stone)
    _portcullis(m, 0, half, CLEAR, 1660)
    _heraldic_shield(m, -285, 1735, 125)

    def side():
        _round_tower(m, (0, 1780), 760, 2550, stone)
        _hoarding(m, (0, 1780), 760, 1780)
        m.cylinder((0, 1780, 2500), (0, 1780, 3230), 20, C.WOOD_DARK, sides=8)
        with m.at((-300, 830, 0)):
            _cloth(m, 0, 130, 1500, 640, 130)
        m.box((40, 4200, 260), (260, 3300, 760), stone, detail="blocks")          # curtain wall off to the sides
        for k in range(14):
            m.box((40, 2700 + k * 225, 690), (270, 120, 110), stone, bevel=8)

    m.both_sides(side)
    for y in (-1780, 1780):
        _pennant(m, (0, y, 3120), 560, 110, C.BANNER)
    return m


def barracks_gate():
    """250 m: the front of the barracks. The hall starts right behind it."""
    m = Model("BarracksGate")
    stone = shade(C.LIMESTONE, 0.96)
    half, spring = 480, CLEAR - 260
    m.arch_wall(-60, 240, 1700, 2300, half, spring, stone, detail="blocks")
    _arch_trim(m, -190, half, spring, half, 100, shade(stone, 1.06))
    _crenels(m, -1700, 1700, 2300, (-60, 200), stone)
    _portcullis(m, -60, half, CLEAR, 1660)
    _heraldic_shield(m, -205, 1800, 130)

    def side():
        m.box((-60, 1950, 1400), (720, 620, 2900), stone, bevel=20, detail="blocks")
        for k in (-1, 0, 1):
            m.box((-390, 1950 + k * 230, 2905), (110, 150, 130), stone, bevel=8)
        with m.at((-195, 900, 0)):
            _cloth(m, 0, 150, 1700, 700, 150)
        m.slab([(1880, 1500), (2020, 1500), (2020, 1850), (1950, 1930), (1880, 1850)], 20, C.DEEP_RECESS, plane="yz", center=(-418, 0, 0))
        m.box((200, 5000, 420), (260, 6000, 1100), stone, detail="blocks")

    m.both_sides(side)
    return m


def barracks_exit():
    """550 m: the end wall of the hall, a pale arch in the dark (guide page 4: the cold exit)."""
    m = Model("BarracksExit")
    half, spring = 480, CLEAR - 260
    m.arch_wall(0, 240, HALL_HALF + 60, 1460, half, spring - 70, C.SLATE, detail="blocks", rise=half - 40)
    _arch_trim(m, -124, half, spring - 70, half - 40, 90, C.SLATE_LIGHT)
    m.arch_wall(140, 60, 2600, 2300, half, spring - 70, shade(C.BASALT, 0.9), detail="blocks", rise=half - 40)
    _portcullis(m, 0, half, CLEAR, 1500)
    return m


def dragon_castle():
    """800 m: the Dragon's Tower. A forked black-red keep with wings, its gate shut and glowing."""
    m = Model("DragonCastle")
    red, dark = C.TOWER, shade(C.TOWER, 0.78)

    def spire(x, y, r, h, color):
        m.lathe([(r * 1.15, -400), (r, 300), (r * 0.94, h), (r * 1.18, h + r * 0.5), (r * 1.18, h + r)], color, center=(x, y, 0), sides=12, detail="blocks")
        for k in range(8):
            a = 2 * math.pi * k / 8
            m.box((x + math.cos(a) * r * 1.08, y + math.sin(a) * r * 1.08, h + r + 70), (r * 0.24, r * 0.36, 160), color, yaw=math.degrees(a))

    m.arch_wall(0, 900, 1250, 2500, 470, 900, red, detail="blocks")
    m.box((60, 0, 700), (60, 1000, 1500), C.LAVA_CORE, slot="Glow")                         # firelight behind the shut gate
    _portcullis(m, -120, 470, 0, 1500, C.BASALT_DARK)
    _arch_trim(m, -470, 470, 900, 470, 120, shade(red, 1.15), depth=90)
    m.box((900, 0, 2300), (1500, 1900, 4600), red, bevel=120, detail="blocks", taper=0.86)   # keep
    _crenels(m, -1250, 1250, 2500, (-380, 150), red)
    _crenels(m, -800, 800, 4600, (300, 170), red, size=170)

    def side():
        spire(100, 1500, 430, 3300, dark)
        spire(1000, 1050, 330, 5200, red)
        spire(900, 2700, 420, 2500, dark)
        m.tube([(1000, 1050, 5500), (1000, 1250, 6000), (1000, 1150, 6600), (1000, 850, 7050)], [240, 190, 110, 4], C.BASALT_DARK, sides=8)  # horns
        _wing(m)
        for z, y in ((3300, 330), (2950, 620)):                                               # ember windows
            m.slab([(y - 50, z), (y + 50, z), (y + 50, z + 170), (y, z + 230), (y - 50, z + 170)], 30, C.EMBER, plane="yz", center=(170, 0, 0), slot="Glow")
        m.slab([(560, 700), (820, 700), (820, 1700), (560, 1700)], 20, C.BANNER, plane="yz", center=(-470, 0, 0), detail="cloth")
        for k in range(6):                                                                    # crag it stands on
            m.box((700 + k * 160, 2300 + k * 820, 200 - k * 60), (1700, 1100, 2200 - k * 180), C.BASALT if k % 2 else C.BASALT_DARK, yaw=8 * k, bevel=160, taper=0.6, detail="wash")

    m.both_sides(side)
    return m


def _wing(m):
    """One bat wing (+Y side): four finger bones with membrane scalloped between them."""
    root = (1300, 1000, 3300)
    wrist = (1350, 3300, 5900)
    tips = [(1350, 6900, 5300), (1350, 6300, 3500), (1350, 4900, 2300), (1350, 3200, 2000)]
    m.tube([root, (1330, 2100, 4900), wrist], [170, 140, 110], C.BASALT_DARK, sides=8)
    m.tube([wrist, (1350, 3380, 6500)], [80, 3], C.BASALT_DARK, sides=6)
    for tip in tips:
        mid = tuple((a + b) / 2 + (0, 0, 180)[i] for i, (a, b) in enumerate(zip(wrist, tip)))
        m.tube([wrist, mid, tip], [80, 58, 5], C.BASALT_DARK, sides=6)
    edge = tips + [(1350, 1300, 2600)]
    outline = [(wrist[1], wrist[2])]
    for a, b in zip(edge, edge[1:]):
        outline += [(a[1], a[2]), ((a[1] + b[1]) / 2 * 0.86 + wrist[1] * 0.14, (a[2] + b[2]) / 2 * 0.86 + wrist[2] * 0.14)]
    outline += [(edge[-1][1], edge[-1][2]), (root[1], root[2]), (2100, 4900)]
    m.slab(outline, 30, C.WING, plane="yz", center=(1380, 0, 0), detail="wash")


# -- backdrops ---------------------------------------------------------------------------------------------

def _ridge(m, distance, base, heights, colors, spread=115, facing=0):
    """A silhouette of peaks curving round the horizon, unlit and painted in up to three tones."""
    count = len(heights)
    def at(k, z, push=0.0):
        a = math.radians(facing - spread + 2 * spread * k / (count - 1))
        return (math.cos(a) * (distance + push), math.sin(a) * (distance + push), z)
    for k in range(count - 1):
        h0, h1 = heights[k], heights[k + 1]
        color = colors[0] if h1 >= h0 else colors[1]  # sunlit on the left of each peak, shaded on the right
        m.add([at(k, base), at(k + 1, base), at(k + 1, h1), at(k, h0)], [(3, 2, 1, 0)], color, slot="Glow", detail="wash", detail_size=30000)


def _peaks(rng, count, low, high, step=1):
    heights, level = [], low
    for k in range(count):
        level = rng.uniform(low, high) if k % (2 * step) < step else rng.uniform(low, (low + high) / 2)
        heights.append(level)
    return heights


def _mountain(m, angle, distance, width, height, color, dark, cap):
    """One peak: a lit and a shaded face, with a ragged snow cap."""
    a = math.radians(angle)
    c, s = math.cos(a), math.sin(a)
    p = lambda u, z, push=0.0: (c * (distance + push) - s * u, s * (distance + push) + c * u, z)
    m.add([p(-width, -2000), p(-width * 0.46, height * 0.5), p(-width * 0.2, height * 0.74), p(0, height), p(width * 0.08, height * 0.5), p(-width * 0.06, -2000)],
          [(5, 4, 3, 2, 1, 0)], color, slot="Glow")
    m.add([p(width, -2000), p(width * 0.52, height * 0.42), p(width * 0.24, height * 0.7), p(0, height), p(width * 0.08, height * 0.5), p(-width * 0.06, -2000)],
          [(0, 1, 2, 3, 4, 5)], dark, slot="Glow")
    if cap:
        m.add([p(0, height, -400), p(-width * 0.2, height * 0.74, -400), p(-width * 0.13, height * 0.66, -400), p(-width * 0.08, height * 0.75, -400),
               p(-width * 0.02, height * 0.6, -400), p(width * 0.05, height * 0.72, -400), p(width * 0.12, height * 0.62, -400), p(width * 0.24, height * 0.7, -400)],
              [(7, 6, 5, 4, 3, 2, 1, 0)], cap, slot="Glow")


def _hills_behind(m):
    """The part of the horizon only a side road ever turns to: the same hills, carried on round the back."""
    rng = random.Random(77)
    for angle in range(122, 239, 15):
        _mountain(m, angle + rng.uniform(-5, 5), 120000, rng.uniform(17000, 26000), rng.uniform(9000, 15000), C.MOUNTAIN, C.MOUNTAIN_SHADE, C.SNOW)
    rolling = lambda low, high, waves: [low + (high - low) * (0.5 + 0.35 * math.sin(k * waves) + 0.15 * math.sin(k * waves * 2.7)) for k in range(50)]
    for distance, heights, colors in ((100000, rolling(3000, 7200, 0.33), [(0.72, 0.75, 0.70)] * 2), (80000, rolling(1800, 5200, 0.27), [(0.69, 0.71, 0.55)] * 2),
                                      (62000, rolling(900, 3300, 0.36), [C.HILL] * 2),
                                      (52000, [900 + 650 * abs(math.sin(k * 1.7)) + 500 * abs(math.sin(k * 0.61 + 1)) for k in range(150)], [(0.60, 0.64, 0.45), (0.56, 0.60, 0.42)])):
        _ridge(m, distance, -3000, heights, colors, spread=68, facing=180)


def backdrop_hills():
    """Rolling hills, treelines, snowy mountains and a far-off castle, for the courtyard and barracks."""
    m = Model("BackdropHills")
    _hills_behind(m)
    rng = random.Random(21)
    for angle in range(-105, 106, 15):
        _mountain(m, angle + rng.uniform(-5, 5), 120000, rng.uniform(17000, 26000), rng.uniform(9000, 17000), C.MOUNTAIN, C.MOUNTAIN_SHADE, C.SNOW)
    smooth = lambda count, low, high, waves, phase: [low + (high - low) * (0.5 + 0.35 * math.sin(k * waves + phase) + 0.15 * math.sin(k * waves * 2.7 + phase * 2)) for k in range(count)]
    haze = (0.72, 0.75, 0.70)
    _ridge(m, 100000, -3000, smooth(80, 3000, 7200, 0.33, 0.6), [haze, haze])
    _ridge(m, 80000, -3000, smooth(80, 1800, 5200, 0.27, 2.4), [(0.69, 0.71, 0.55)] * 2)
    _ridge(m, 62000, -3000, smooth(90, 900, 3300, 0.36, 4.4), [C.HILL] * 2)
    trees = [900 + 650 * abs(math.sin(k * 1.7)) + 500 * abs(math.sin(k * 0.61 + 1)) for k in range(260)]
    _ridge(m, 52000, -3000, trees, [(0.60, 0.64, 0.45), (0.56, 0.60, 0.42)])

    # The far castle on its hill, up and to the right as in the aiming view.
    a = math.radians(24)
    for u, w, h in ((-3300, 900, 2300), (-2300, 1300, 1700), (-1300, 700, 3000), (-500, 1100, 2200), (300, 800, 5200), (1200, 1200, 2700), (2300, 800, 3400), (3200, 1000, 2000)):
        x, y = math.cos(a) * 79000 - math.sin(a) * u, math.sin(a) * 79000 + math.cos(a) * u
        with m.at((x, y, 3600), yaw=24):
            m.box((0, 0, h / 2), (300, w, h), (0.80, 0.63, 0.55), slot="Glow")
            m.box((-160, w * 0.28, h / 2), (300, w * 0.44, h), (0.72, 0.56, 0.52), slot="Glow")
            if h > 2900:
                m.lathe([(w * 0.62, h), (1, h + w * 1.9)], (0.62, 0.50, 0.55), sides=6, slot="Glow")
    return m


def backdrop_crags():
    """Purple crags with lava falls, for the Dragon Road."""
    m = Model("BackdropCrags")
    rng = random.Random(8)
    _ridge(m, 115000, -9000, _peaks(rng, 60, 9000, 26000), [(0.55, 0.45, 0.56), (0.49, 0.39, 0.51)])
    _ridge(m, 90000, -9000, _peaks(rng, 70, 5000, 17000), [(0.47, 0.36, 0.45), (0.40, 0.30, 0.40)])
    _ridge(m, 66000, -9000, _peaks(rng, 84, 1500, 9500), [(0.38, 0.28, 0.35), (0.31, 0.23, 0.30)])
    for angle in (-58, -37, -24, 21, 33, 52, 70):
        a = math.radians(angle + rng.uniform(-3, 3))
        w, top = rng.uniform(500, 1100), rng.uniform(2500, 7000)
        p = lambda u, z, d: (math.cos(a) * d - math.sin(a) * u, math.sin(a) * d + math.cos(a) * u, z)
        m.add([p(-w, top, 65000), p(w, top, 65000), p(w * 1.6, -4000, 65000), p(-w * 1.5, -4000, 65000)], [(0, 1, 2, 3)], C.EMBER, slot="Glow")
        m.add([p(-w * 0.4, top, 64500), p(w * 0.35, top, 64500), p(w * 0.7, -4000, 64500), p(-w * 0.7, -4000, 64500)], [(0, 1, 2, 3)], C.LAVA_CORE, slot="Glow")
    return m


def build():
    return [field(), causeway(), barracks(), dragon_road(), gatehouse(), barracks_gate(), barracks_exit(), dragon_castle(),
            backdrop_hills(), backdrop_crags()]
