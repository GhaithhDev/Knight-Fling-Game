"""Side roads: the bed and walls that the game bends along a road's curve, the signs and barriers of a
junction, the open fields a side road crosses, and the ruined watchtower where one ends.

The bent pieces run from X = 0 to X = their length, which must match Project Settings > Roads, and are cut
into short steps along X so they can bend.
"""
import math
import random

import palette as C
from castle import LENGTH, ROAD_HALF, _ground, _parapet, _road, _roll
from kit import Model, shade
from props import _cloth, _leaf_ball

BED_LENGTH = 2000
WALL_LENGTH = 1600
STEPS = 10

COURT_RADIUS = 1800
COURT_OPENING = 19      # half the gap where the road comes in, in degrees

FIELD_START, FIELD_END = -15000, 56000    # along the main road, in cm


# -- bent along the curve ----------------------------------------------------------------------------

def _strip(m, length, outline, color, detail):
    """An open shape in the YZ plane, drawn out along X in short steps."""
    m.loft([[(length * k / STEPS, y, z) for y, z in outline] for k in range(STEPS + 1)], color, cap_start=False, cap_end=False, closed=False, detail=detail)


def road_bed():
    """The paved road on a grassy bank whose sides reach far down, so it can climb and never shows a gap."""
    m = Model("RoadBed")
    _strip(m, BED_LENGTH, [(-ROAD_HALF - 40, 0), (0, 0), (ROAD_HALF + 40, 0)], C.LIMESTONE, "flagstone")

    def side():
        _strip(m, BED_LENGTH, [(ROAD_HALF + 40, -4), (ROAD_HALF + 230, -30), (1500, -640), (2700, -1700)], C.GRASS, "grass")
    m.both_sides(side)
    return m


def _wall(name, side):
    m = Model(name)
    y = side * (ROAD_HALF + 40)
    half, top, foot = 45, 78, -90
    _strip(m, WALL_LENGTH, [(y - half, foot), (y - half, top), (y + half, top), (y + half, foot)], C.LIMESTONE, "blocks")
    for k in range(4):
        x = 200 + 400 * k
        m.box((x, y, top + 31), (200, 96, 62), C.LIMESTONE, bevel=8, detail="wash")
        m.box((x, y, top + 66), (214, 110, 14), shade(C.LIMESTONE, 1.07), bevel=5)
    return m


# -- main road where a side road leaves ----------------------------------------------------------------

def _fade(x):
    t = min(max(x / 1500.0, 0.0), 1.0)
    return 1 - t * t * (3 - 2 * t)


def causeway_fork(gap=(1900, 4900)):
    """The causeway with a gap in its left wall, and level ground beyond for the side road to cross."""
    m = Model("ModuleCausewayFork")
    _road(m, C.LIMESTONE)
    _parapet(m, C.LIMESTONE, left_gap=gap)
    _ground(m, 520, C.GRASS, C.GRASS_FAR, "grass", seed=1.4, left=_fade)
    return m


def causeway_open():
    """The causeway beside a side road: both walls, level ground on the left."""
    m = Model("ModuleCausewayOpen")
    _road(m, C.LIMESTONE)
    _parapet(m, C.LIMESTONE)
    _ground(m, 520, C.GRASS, C.GRASS_FAR, "grass", seed=1.4, left=lambda x: 0.0)
    return m


def side_field():
    """The country left of the castle: level by the roads, hills further out. Placed at the catapult."""
    m = Model("SideField")
    rng = random.Random(5)

    def edge(x):
        """Height of the castle modules' outer edge, so the field carries on from it."""
        if x >= 20000 or x < 0:
            return 0.0
        fade = _fade(x - 15000) if x >= 15000 else 1.0
        return _roll(x % LENGTH, -9500, 0 if x < 10000 else 1.4) * fade

    def hill(x, away):
        t = min(max((away - 19000) / 22000.0, 0.0), 1.0)
        t = t * t * (3 - 2 * t)
        return t * (1500 + 700 * math.sin(x / 9000.0 + 1) + 350 * math.sin(x / 3700.0 + away / 5000.0))

    def sheet(x0, x1, rows, height, color):
        columns = round((x1 - x0) / 1250)
        points = [(x0 + (x1 - x0) * i / columns, -y, height(x0 + (x1 - x0) * i / columns, y)) for y in rows for i in range(columns + 1)]
        faces, colors = [], []
        for r in range(len(rows) - 1):
            for i in range(columns):
                a = r * (columns + 1) + i
                faces.append((a + columns + 1, a + columns + 2, a + 1, a))
                colors.append(shade(color(rows[r]), rng.uniform(0.985, 1.015)))
        m.add(points, faces, colors, detail="grass")

    def outer(x, y):
        settle = max(0.0, 1 - (y - 9500) / 4000.0)
        return edge(x) * settle + hill(x, y) - 3
    sheet(FIELD_START, FIELD_END, [9500, 11000, 12500, 15000, 19000, 23000, 28000, 34000, 41000, 52000, 65000], outer,
          lambda y: C.GRASS if y < 19000 else C.GRASS_FAR)
    # Beside the barracks, whose module has no ground of its own.
    sheet(25000, 55000, [770, 3000, 6000, 9500], lambda x, y: -3, lambda y: C.GRASS)
    return m


# -- things beside a side road --------------------------------------------------------------------------

def _rock(m, center, radii, color, rng):
    rx, ry, rz = radii
    sides, stacks = 7, 4
    rings = []
    for s in range(stacks + 1):
        a = math.pi * (s / stacks - 0.5)
        c = max(math.cos(a), 0.3 if s == stacks else 0.05)
        rings.append([(center[0] + math.cos(t) * rx * c * rng.uniform(0.86, 1.12), center[1] + math.sin(t) * ry * c * rng.uniform(0.86, 1.12),
                       center[2] + math.sin(a) * rz * rng.uniform(0.9, 1.0)) for t in (2 * math.pi * k / sides for k in range(sides))])
    m.loft(rings, color, detail="wash")


def boulder():
    m = Model("Boulder")
    rng = random.Random(14)
    _rock(m, (0, 0, 40), (120, 140, 105), C.LIMESTONE, rng)
    _rock(m, (-70, 135, 20), (70, 78, 60), shade(C.LIMESTONE, 0.95), rng)
    _rock(m, (-60, -140, 10), (48, 52, 40), shade(C.LIMESTONE, 1.04), rng)
    return m


def tree():
    m = Model("Tree")
    rng = random.Random(31)
    m.tube([(0, 0, -30), (6, 4, 140), (0, 20, 300), (-10, 10, 420)], [44, 32, 27, 18], C.WOOD_DARK, sides=9, detail="wood")
    for x, y, z, r, color in ((0, 0, 560, 210, C.LEAF), (30, 170, 470, 150, C.LEAF_DARK), (-20, -175, 480, 160, C.LEAF),
                              (-110, 40, 450, 130, C.LEAF), (20, 50, 740, 150, C.LEAF), (-60, -90, 660, 130, C.LEAF_DARK)):
        _leaf_ball(m, (x, y, z), r, color, rng)
    return m


# -- signs ----------------------------------------------------------------------------------------------

def _signpost(name, arrow, outline):
    """A chunky board on a post between stones. arrow and outline are (y, z) points round the board's middle."""
    m = Model(name)
    rng = random.Random(4)
    middle = 400
    m.beam((22, 0, -40), (22, 0, 620), 58, 58, C.WOOD_DARK, bevel=6)
    m.slab([(y, z + middle) for y, z in outline], 36, C.WOOD, plane="yz", center=(-24, 0, 0), detail="wood")
    m.slab([(y * 0.955, z * 0.93 + middle) for y, z in outline], 6, C.WOOD_LIGHT, plane="yz", center=(-44, 0, 0), detail="wood")
    for part in arrow:
        m.slab([(y, z + middle) for y, z in part], 7, C.PAPER, plane="yz", center=(-49, 0, 0))
    for z in (-104, 104):
        m.ball((-48, 0, middle + z), 10, C.IRON, sides=8, stacks=5)
    for x, y, r in ((-55, -60, 48), (-60, 40, 56), (40, 80, 46), (50, -76, 42)):
        _rock(m, (x, y, 8), (r, r * 1.1, r * 0.8), C.LIMESTONE, rng)
    return m


def junction_signs():
    board = [(-250, 0), (-160, 135), (200, 128), (210, -120), (-165, -135)]
    left = [[(-190, 0), (-85, 92), (-85, -92)], [(-86, 36), (165, 36), (165, -36), (-86, -36)]]
    mirror = lambda part: [(-y, z) for y, z in part][::-1]
    up_board = [(0, 215), (175, 120), (168, -135), (-168, -135), (-175, 120)]
    up = [[(0, 165), (92, 55), (-92, 55)], [(-36, 56), (36, 56), (36, -105), (-36, -105)]]
    return [_signpost("SignLeft", left, board), _signpost("SignRight", [mirror(p) for p in left], mirror(board)),
            _signpost("SignForward", up, up_board)]


def turn_back_sign():
    """Where a side road ends: go back to the main road."""
    board = [(-185, 140), (175, 150), (190, -120), (165, -140), (-180, -132)]
    arc = lambda r: [(20 + r * math.cos(math.pi * k / 10), 25 + r * math.sin(math.pi * k / 10)) for k in range(11)]
    outer, inner = arc(100), arc(48)
    bend = [[outer[k], outer[k + 1], inner[k + 1], inner[k]] for k in range(10)]
    legs = [[(120, 26), (68, 26), (68, -100), (120, -100)], [(-28, 26), (-80, 26), (-80, -20), (-28, -20)], [(8, -19), (-116, -19), (-54, -105)]]
    return _signpost("SignTurnBack", bend + legs, board)


def road_barrier():
    """Boards across a road that isn't picked: striped, so it reads as closed from far off."""
    m = Model("RoadBarrier")
    for y in (-330, 0, 330):
        for lean in (-1, 1):
            m.beam((lean * 62, y, 0), (lean * 6, y, 150), 18, 18, C.WOOD_DARK)
        m.beam((-40, y, 48), (40, y, 48), 12, 12, C.WOOD)
    pieces = 9
    for z in (70, 125):
        for k in range(pieces):
            width = 880 / pieces
            m.box((-30 if z < 100 else -14, -440 + width * (k + 0.5), z), (12, width, 34), C.BANNER if (k + (z > 100)) % 2 else C.PAPER, detail="wood")
    return m


# -- the watchtower court --------------------------------------------------------------------------------

def watch_court():
    """A round court on a hilltop, open toward the road (-X). The treasure stands in it."""
    m = Model("WatchCourt")
    rng = random.Random(17)
    m.lathe([(COURT_RADIUS + 60, 0), (0.5, 0)], C.LIMESTONE, sides=48, cap=False, detail="flagstone")
    m.lathe([(6500, -2400), (4300, -1250), (2700, -300), (COURT_RADIUS + 60, -4)], C.GRASS, sides=48, cap=False, detail="grass")
    # Grass creeping in along the wall, as in the reference picture.
    for k in range(-13, 14):
        a = math.radians(k * 11.5)
        r = COURT_RADIUS - rng.uniform(40, 130)
        outline = [(math.cos(t) * rng.uniform(150, 215), math.sin(t) * rng.uniform(200, 260)) for t in (2 * math.pi * i / 12 for i in range(12))]
        with m.at((math.cos(a) * r, math.sin(a) * r, 2.5), yaw=math.degrees(a)):
            m.slab(outline, 3, C.GRASS, plane="xy", detail="grass")

    count = 34
    step = (360 - 2 * COURT_OPENING) / count
    for k in range(count):
        middle = -180 + COURT_OPENING + step * (k + 0.5)
        chord = 2 * COURT_RADIUS * math.sin(math.radians(step / 2)) + 14
        with m.at((math.cos(math.radians(middle)) * COURT_RADIUS, math.sin(math.radians(middle)) * COURT_RADIUS, 0), yaw=middle):
            m.box((0, 0, 40), (110, chord, 320), C.LIMESTONE, detail="blocks")
            if k % 2 == 0 and k not in (6, 22, 24):      # a few merlons have fallen
                m.box((0, 0, 245), (118, chord * 0.98, 100), C.LIMESTONE, bevel=9, detail="wash")
                m.box((0, 0, 301), (132, chord, 16), shade(C.LIMESTONE, 1.07), bevel=5)
    for sign in (-1, 1):                                    # gateposts
        a = math.radians(180 - sign * COURT_OPENING)
        with m.at((math.cos(a) * COURT_RADIUS, math.sin(a) * COURT_RADIUS, 0)):
            m.box((0, 0, 130), (190, 190, 420), shade(C.LIMESTONE, 0.97), bevel=14, detail="blocks")
            m.box((0, 0, 352), (220, 220, 30), shade(C.LIMESTONE, 1.07), bevel=10)
            m.ball((0, 0, 410), 58, C.LIMESTONE, sides=12, stacks=7, detail="wash")
    return m


def ruined_tower():
    """The broken watchtower: a jagged top, ivy up one side, a torn banner on the side facing the road."""
    m = Model("RuinedTower")
    rng = random.Random(23)
    sides = 24
    outer, inner = 470, 370
    heights = []
    for k in range(sides):
        a = 2 * math.pi * k / sides
        broken = 0.5 + 0.5 * math.cos(a - math.radians(170))     # lowest toward the road, where the hole shows
        heights.append(round((1750 - 520 * broken + rng.uniform(-60, 60)) / 90) * 90 + (90 if k % 4 < 2 else 0))

    def ring(radius, z):
        return [(math.cos(2 * math.pi * k / sides) * radius, math.sin(2 * math.pi * k / sides) * radius, z if not isinstance(z, list) else z[k]) for k in range(sides)]
    stone = C.LIMESTONE
    m.loft([ring(outer * 1.1, -60), ring(outer, 180), ring(outer * 0.97, 900), ring(outer * 0.97, heights), ring(inner, heights), ring(inner, 700)],
           stone, cap_start=False, detail="blocks")

    for z in (560, 1010):                                       # arrow slits, facing the road
        with m.at((-outer * 0.985, 0, z)):
            m.slab([(-52, -90), (52, -90), (52, 60), (0, 118), (-52, 60)], 26, shade(stone, 1.07), plane="yz")
            m.slab([(-28, -70), (28, -70), (28, 50), (0, 88), (-28, 50)], 40, C.DEEP_RECESS, plane="yz")
    with m.at((math.cos(math.radians(218)) * 480, math.sin(math.radians(218)) * 480, 0), yaw=38):
        m.cylinder((-14, -120, 1085), (-14, 120, 1085), 10, C.WOOD, sides=8)
        _cloth(m, -16, 96, 1080, 600, 120)

    vine = random.Random(2)                                     # ivy climbing the other side
    for k in range(26):
        t = k / 25
        a = math.radians(140 + math.sin(t * 9) * 9 + vine.uniform(-7, 7))
        size = 95 * (1 - t * 0.55) * vine.uniform(0.8, 1.2)
        _leaf_ball(m, (math.cos(a) * 480, math.sin(a) * 480, 40 + t * 1080), size, C.LEAF if k % 3 else C.LEAF_DARK, vine)
    for x, y, r in ((-560, 190, 90), (-600, -60, 62), (-430, -420, 80), (380, 480, 100)):
        _rock(m, (x, y, 14), (r, r * 1.15, r * 0.8), shade(stone, rng.uniform(0.95, 1.05)), rng)
    return m


def treasure_chest():
    m = Model("TreasureChest")
    depth, width, body = 210, 330, 130
    m.box((0, 0, body / 2), (depth, width, body), C.LEATHER, detail="wood")
    lid = [(math.cos(math.pi * k / 12) * depth / 2, body + math.sin(math.pi * k / 12) * depth * 0.42) for k in range(13)]
    m.slab(lid, width, C.LEATHER, plane="xz", detail="wood")
    band = [(x * 1.07, body + (z - body) * 1.08) for x, z in lid]
    for y in (-width / 2 + 16, width / 2 - 16):
        m.slab(band, 44, C.COIN, plane="xz", center=(0, y, 0), steel=0.5)
        m.box((0, y, body / 2), (depth + 14, 44, body), C.COIN, steel=0.5)
        for z in (40, 95):
            m.ball((-depth / 2 - 8, y, z), 8, C.COIN_RIM, sides=8, stacks=5)
    m.box((0, 0, body), (depth + 20, width + 18, 32), C.COIN, bevel=4, steel=0.5)
    m.box((-depth / 2 - 12, 0, body + 4), (18, 76, 92), C.COIN, bevel=8, steel=0.5)
    m.slab([(math.cos(2 * math.pi * k / 12) * 12, 14 + math.sin(2 * math.pi * k / 12) * 12) for k in range(12)], 6, C.INK, plane="yz", center=(-depth / 2 - 21, 0, body))
    m.slab([(-6, 12), (6, 12), (11, -22), (-11, -22)], 6, C.INK, plane="yz", center=(-depth / 2 - 21, 0, body))
    return m


def coin_pile():
    m = Model("CoinPile")
    rng = random.Random(6)
    for ring, (count, reach, z) in enumerate(((11, 110, 7), (8, 74, 21), (5, 42, 35), (1, 0, 49))):
        for k in range(count):
            a = 2 * math.pi * k / count + ring * 0.4
            with m.at((math.cos(a) * reach + rng.uniform(-9, 9), math.sin(a) * reach + rng.uniform(-9, 9), z), pitch=rng.uniform(-7, 7), roll=rng.uniform(-7, 7)):
                m.lathe([(37, -7), (37, 7), (29, 7), (28, 4), (0.4, 4)], [C.COIN_RIM, C.COIN, C.COIN_RIM, C.COIN], sides=16, steel=0.6)
    return m


def build():
    return [road_bed(), _wall("RoadWallLeft", -1), _wall("RoadWallRight", 1), causeway_fork(), causeway_open(), side_field(), boulder(), tree(),
            *junction_signs(), turn_back_sign(), road_barrier(), watch_court(), ruined_tower(), treasure_chest(), coin_pile()]
