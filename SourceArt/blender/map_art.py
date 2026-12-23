"""Paints the pictures the maps are made of, as PNGs: the parchment with its land, and an icon per landmark.

    blender -b --factory-startup -P SourceArt/blender/map_art.py [-- Name ...]

Icons are the game's own models, shot small, in three flat tones with an ink line round every edge, standing on
the bottom middle of a square. The land on the parchment is drawn here; the roads are not: the game draws those
from the map (Project Settings > Knight Fling > Map), so a new road needs no new picture. Files are UI_<Name>.png
in SourceArt/export; SourceArt/unreal/import_art.py brings them in.
"""
import math
import os
import random
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import castle      # noqa: E402
import characters  # noqa: E402
import poses       # noqa: E402
import props       # noqa: E402
import roads       # noqa: E402
import textures    # noqa: E402
from kit import Model, rotator, srgb  # noqa: E402

EXPORT = os.path.normpath(os.path.join(HERE, "..", "export"))
INK = np.array([0x35, 0x26, 0x22], dtype=np.float32) / 255

# How many times bigger pictures are shot than saved.
OVERSAMPLE = 3

# Long walls are cut off this far from the middle, in cm.
CROPS = {"Gatehouse": 3300, "Barracks": 2600, "DragonCastle": 6800}

# name: (saved size, ink width at that size, view from, [(model, offset, pitch, yaw), ...])
ICONS = {
    "Catapult": (512, 7, (-0.45, 1.0, 0.45), [("CatapultBase", (0, 0, 0), 0, 0), ("CatapultArm", (0, 0, 205), 34, 0)]),
    "Gatehouse": (512, 6, (-1, 0.22, 0.3), [("Gatehouse", (0, 0, 0), 0, 0)]),
    "Barracks": (512, 6, (-1, 0.22, 0.3), [("BarracksGate", (0, 0, 0), 0, 0)]),
    "DragonCastle": (512, 6, (-1, 0.12, 0.22), [("DragonCastle", (0, 0, 0), 0, 0)]),
    "RuinedTower": (512, 6, (-1, 0.4, 0.4), [("RuinedTower", (0, 0, 0), 0, 0)]),
    "Chest": (256, 6, (-1, 0.5, 0.55), [("TreasureChest", (0, 0, 0), 0, 0)]),
    "Flag": (256, 6, (-1, 0.15, 0.15), [("BestFlag", (0, 0, 0), 0, 0)]),
    "Tree": (256, 5, (-1, 0.3, 0.35), [("Tree", (0, 0, 0), 0, 0)]),
    "Bush": (256, 5, (-1, 0.3, 0.5), [("Bush", (0, 0, 0), 0, 0)]),
    "Boulder": (256, 5, (-1, 0.3, 0.5), [("Boulder", (0, 0, 0), 0, 0)]),
    "Coin": (128, 5, (-0.8, 0.45, 1), [("Coin", (0, 0, 0), 0, 0)]),
}


# -- shooting ---------------------------------------------------------------------------------------------

def setup():
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    scene.render.film_transparent = True
    scene.view_settings.view_transform = "Raw"
    scene.display.render_aa = "OFF"
    shading = scene.display.shading
    shading.color_type = "VERTEX"
    shading.show_object_outline = shading.show_cavity = shading.show_shadows = shading.show_specular_highlight = False
    camera = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    camera.data.type = "ORTHO"
    camera.data.clip_start, camera.data.clip_end = 1, 1e6
    scene.collection.objects.link(camera)
    scene.camera = camera
    return camera


def shoot(width, height, light, studio=None):
    """One pass of the scene as an array, top row first: its flat colours, or its facing (a matcap)."""
    scene = bpy.context.scene
    scene.render.resolution_x, scene.render.resolution_y = width, height
    shading = scene.display.shading
    shading.light = light
    if studio:
        shading.studio_light = studio
        shading.color_type, shading.single_color = "SINGLE", (1, 1, 1)
    else:
        shading.color_type = "VERTEX"
    path = os.path.join(bpy.app.tempdir, "pass.png")
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    image = bpy.data.images.load(path)
    image.colorspace_settings.name = "Non-Color"
    pixels = np.empty(width * height * 4, dtype=np.float32)
    image.pixels.foreach_get(pixels)
    bpy.data.images.remove(image)
    return pixels.reshape(height, width, 4)[::-1].copy()


def to_srgb(value):
    value = np.clip(value, 0, 1)
    return np.where(value <= 0.0031308, value * 12.92, 1.055 * np.power(value, 1 / 2.4) - 0.055)


def save(name, pixels):
    height, width = pixels.shape[:2]
    image = bpy.data.images.new(name, width, height, alpha=True)
    image.colorspace_settings.name = "Non-Color"
    image.alpha_mode = "STRAIGHT"
    image.pixels.foreach_set(pixels[::-1].astype(np.float32).ravel())
    image.filepath_raw, image.file_format = os.path.join(EXPORT, f"UI_{name}.png"), "PNG"
    image.save()
    bpy.data.images.remove(image)
    print(f"ART UI_{name}: {width} x {height}")


def shrink(pixels, times):
    """Averages blocks of pixels, weighting colours by how solid they are."""
    h, w = pixels.shape[0] // times, pixels.shape[1] // times
    solid = pixels[..., 3:4]
    blocks = np.concatenate([pixels[..., :3] * solid, solid], axis=2)[:h * times, :w * times].reshape(h, times, w, times, 4).mean(axis=(1, 3))
    blocks[..., :3] /= np.maximum(blocks[..., 3:4], 1e-4)
    # See-through pixels keep the ink colour, so scaling never drags a pale fringe in.
    return np.where(blocks[..., 3:4] > 0.003, blocks, np.append(INK, 0)).astype(np.float32)


def spread(mask, radius):
    """Grows a mask by a disc."""
    grown = mask.copy()
    for dy in range(-radius, radius + 1):
        reach = int(math.sqrt(radius * radius - dy * dy))
        row = np.roll(mask, dy, axis=0)
        total = np.cumsum(np.pad(row.astype(np.int32), ((0, 0), (reach + 1, reach))), axis=1)
        grown |= (total[:, 2 * reach + 1:] - total[:, :-(2 * reach + 1)]) > 0
    return grown


def edges(values, limit):
    """Pixels whose right or lower neighbour differs."""
    found = np.zeros(values.shape[:2], dtype=bool)
    found[:, :-1] |= np.abs(values[:, 1:] - values[:, :-1]).max(axis=2) > limit
    found[:-1] |= np.abs(values[1:] - values[:-1]).max(axis=2) > limit
    return found


def inked(size, ink):
    big = size * OVERSAMPLE
    color = shoot(big, big, "FLAT")
    facing = shoot(big, big, "MATCAP", "check_normal+y.exr")
    solid = color[..., 3] > 0.5

    # Three tones from the side the light is on: from the upper left, as in the game.
    towards = -0.55 * (facing[..., 0] * 2 - 1) + 0.75 * (facing[..., 1] * 2 - 1) + 0.35
    tone = np.where(towards > 0.25, 1.0, np.where(towards > -0.25, 0.86, 0.7))[..., None]
    painted = to_srgb(color[..., :3]) * tone

    # Mostly outside the shape, so a thin pole isn't all ink.
    around = edges(solid[..., None].astype(np.float32), 0.5)
    rim = (spread(around, ink * OVERSAMPLE * 3 // 4) & ~solid) | spread(around, ink * OVERSAMPLE // 5)
    inner = (edges(facing[..., :3], 0.22) | edges(to_srgb(color[..., :3]), 0.12)) & solid
    lines = spread(inner, max(1, ink * OVERSAMPLE // 5))
    painted = np.where((rim | (lines & solid))[..., None], INK, painted)
    return shrink(np.dstack([painted, (solid | rim).astype(np.float32)]), OVERSAMPLE)


def frame_objects(camera, objects, view, margin):
    """Points the camera so the objects fill a square, standing on its bottom edge."""
    away = Vector((view[0], -view[1], view[2])).normalized()
    turn = (-away).to_track_quat("-Z", "Y").to_matrix()
    bpy.context.view_layer.update()
    points = [turn.transposed() @ (o.matrix_world @ v.co) for o in objects for v in o.data.vertices]
    low = Vector(min(p[i] for p in points) for i in range(3))
    high = Vector(max(p[i] for p in points) for i in range(3))
    side = max(high.x - low.x, high.y - low.y) * (1 + 2 * margin)
    center = Vector(((low.x + high.x) / 2, low.y - side * margin + side / 2, high.z + 100))
    camera.matrix_world = Matrix.Translation(turn @ center) @ turn.to_4x4()
    camera.data.ortho_scale = side


def clear(objects):
    for obj in objects:
        bpy.data.objects.remove(obj)


def crop(obj, half_width):
    mesh = bmesh.new()
    mesh.from_mesh(obj.data)
    for side in (-1, 1):
        cut = bmesh.ops.bisect_plane(mesh, geom=mesh.verts[:] + mesh.edges[:] + mesh.faces[:], plane_co=(0, side * half_width, 0), plane_no=(0, side, 0), clear_outer=True)
        bmesh.ops.holes_fill(mesh, edges=[e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge)])
    mesh.to_mesh(obj.data)
    mesh.free()


def build_icon(camera, library, name):
    size, ink, view, parts = ICONS[name]
    objects = []
    for model, offset, pitch, yaw in parts:
        obj = library[model].to_object()
        if name in CROPS:
            crop(obj, CROPS[name])
        mirror = Matrix.Diagonal((1, -1, 1, 1))
        obj.matrix_world = mirror @ Matrix.Translation(Vector(offset)) @ rotator(pitch, yaw, 0).to_4x4() @ mirror
        objects.append(obj)
    frame_objects(camera, objects, view, ink / size + 0.01)
    save(name, inked(size, ink))
    clear(objects)


def build_helmet(camera, library):
    """The knight's head, facing the reader with his plume flying to the left."""
    objects = poses.assemble({**library}, "Stand")
    keep = [o for o in objects if o.name.startswith(("KnightHelmet", "KnightPlume"))]
    clear([o for o in objects if o not in keep])
    frame_objects(camera, keep, (1, 0.35, 0.2), 0.04)
    save("Helmet", inked(256, 8))
    clear(keep)


# -- drawing ----------------------------------------------------------------------------------------------

class Sheet:
    """A flat drawing: shapes laid on top of each other, in pixels from the top left corner."""

    def __init__(self, width, height):
        self.width, self.height, self.model, self.depth = width, height, Model("Sheet"), 0.0

    def fill(self, points, color):
        self.depth += 1
        self.model.add([(x, y, self.depth) for x, y in points], [tuple(range(len(points)))], color)

    def line(self, points, width, color, closed=False):
        """A brush stroke, a touch thinner at both ends unless it is closed."""
        self.depth += 1
        points = [Vector(p) for p in points]
        count, left, right = len(points), [], []
        for i, p in enumerate(points):
            before = points[i - 1] if closed or i else p
            after = points[(i + 1) % count] if closed or i < count - 1 else p
            along = (after - before).normalized() if (after - before).length > 1e-6 else Vector((1, 0))
            taper = 1.0 if closed else min(1.0, 0.35 + 4.0 * min(i, count - 1 - i) / max(count - 1, 1))
            side = Vector((-along.y, along.x)) * width * taper / 2
            left.append(p - side)
            right.append(p + side)
        vertices = [(p.x, p.y, self.depth) for pair in zip(left, right) for p in pair]
        span = count if closed else count - 1
        faces = [(2 * i, 2 * i + 1, 2 * ((i + 1) % count) + 1, 2 * ((i + 1) % count)) for i in range(span)]
        self.model.add(vertices, faces, color)

    def shape(self, points, color, ink=None, width=4):
        self.fill(points, color)
        if ink is not None:
            self.line(points, width, ink, closed=True)

    def render(self, camera):
        obj = self.model.to_object()        # flips Y, so the sheet reads the right way up from above
        camera.matrix_world = Matrix.Translation((self.width / 2, -self.height / 2, self.depth + 100))
        camera.data.ortho_scale = max(self.width, self.height)
        big = shoot(self.width * 2, self.height * 2, "FLAT")
        clear([obj])
        big[..., :3] = to_srgb(big[..., :3])
        return shrink(big, 2)


def smooth(points, closed=False, steps=10):
    """A curve through the points."""
    points = [Vector(p) for p in points]
    count, out = len(points), []
    for i in range(count if closed else count - 1):
        a, b, c, d = (points[(i + k) % count] if closed else points[min(max(i + k, 0), count - 1)] for k in (-1, 0, 1, 2))
        for s in range(steps):
            t = s / steps
            out.append(0.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    return out if closed else out + [points[-1]]


def rough(points, rng, amount, every=24):
    """Points along straight edges, nudged about: torn paper and rock."""
    out = []
    for i, p in enumerate(points):
        a, b = Vector(p), Vector(points[(i + 1) % len(points)])
        steps = max(1, int((b - a).length / every))
        out += [a.lerp(b, s / steps) + Vector((rng.uniform(-1, 1), rng.uniform(-1, 1))) * amount for s in range(steps)]
    return out


def circle(x, y, radius, steps=40):
    return [(x + math.cos(2 * math.pi * i / steps) * radius, y + math.sin(2 * math.pi * i / steps) * radius) for i in range(steps)]


LINE = srgb("#4A3225")


def build_cloud(camera):
    """A puffy cloud that hides what the player hasn't found: circles run together, one ink line round them all."""
    sheet = Sheet(512, 320)
    puffs = [(105, 205, 72), (185, 135, 88), (290, 115, 92), (385, 170, 80), (420, 220, 62), (300, 215, 78), (200, 225, 70)]
    for x, y, r in puffs:
        sheet.fill(circle(x, y, r + 5), srgb("#6B4C39"))
    for x, y, r in puffs:
        sheet.fill(circle(x, y, r), srgb("#E3C195"))
    for x, y, r in puffs:
        sheet.fill(circle(x - 3, y - 10, r - 9), srgb("#F8E3C0"))
    for x, y, r, start in ((185, 135, 60, 200), (290, 115, 62, 215), (385, 170, 52, 250), (110, 205, 46, 180)):
        arc = [(x + math.cos(math.radians(start + a)) * r, y + math.sin(math.radians(start + a)) * r) for a in range(0, 90, 6)]
        sheet.line(arc, 4, srgb("#B08D68"))
    save("Cloud", sheet.render(camera))


def mountain(sheet, rng, x, base, width, height, color, shade, ground, snow=None, lava=False):
    """One peak, its far side in shade, sunk into the ground: capped with snow, or a crater with a stream of lava."""
    top, lip = base - height, width * (0.07 if lava else 0.0)

    def flank(sign):
        steps = [(lip, top + (4 if sign > 0 and lava else 0))]
        for share in (0.2, 0.42, 0.62, 0.8):
            steps.append((lip + (width / 2 - lip) * (share + rng.uniform(-0.05, 0.05)) * (0.86 + share * 0.14), top + height * share))
        return [Vector((x + sign * across, y)) for across, y in steps + [(width / 2, base)]]

    left, right = flank(-1), flank(1)
    sheet.fill(left[::-1] + right, srgb(color))
    fold = [Vector((x + lip * 0.3, top + 2)), Vector((x + width * 0.05, base - height * 0.62)), Vector((x - width * 0.03, base - height * 0.3)), Vector((x + width * 0.07, base))]
    sheet.fill(fold[:1] + right + fold[:0:-1], srgb(shade))
    if snow:
        drop = height * 0.36
        sheet.fill([(x, top), (x + width * 0.13, top + drop * 0.8), (x + width * 0.05, top + drop * 0.66), (x, top + drop), (x - width * 0.055, top + drop * 0.62), (x - width * 0.13, top + drop * 0.8)], srgb(snow))
    if lava:
        stream = smooth([(x, top + 4), (x - width * 0.05, top + height * 0.25), (x + width * 0.04, top + height * 0.48), (x - width * 0.06, top + height * 0.72), (x - width * 0.02, top + height * 0.95)])
        sheet.line(stream, width * 0.095, srgb("#A93A26"))
        sheet.line(stream, width * 0.06, srgb("#F2813A"))
        sheet.line(stream, width * 0.024, srgb("#FFD08A"))
    sheet.line(left[::-1] + right, 4, srgb("#6F86A5") if snow else LINE)
    if ground:
        sheet.fill([(x + math.cos(a) * width * 0.6, base + 6 + math.sin(a) * height * 0.1) for a in (2 * math.pi * i / 32 for i in range(32))], srgb(ground))


def smoke(sheet, x, y, size, color):
    """A plume leaning away from a crater."""
    for step in range(7):
        grow = size * (0.35 + step * 0.17)
        sheet.fill(circle(x + step * size * 0.55, y - step * size * 0.5, grow), srgb(color))


def cut_out(top, shape_pixels):
    """Keeps a drawing only inside a shape."""
    top = top.copy()
    top[..., 3] *= shape_pixels[..., 3]
    return top


def over(back, front):
    solid = front[..., 3:4]
    total = solid + back[..., 3:4] * (1 - solid)
    color = (front[..., :3] * solid + back[..., :3] * back[..., 3:4] * (1 - solid)) / np.maximum(total, 1e-4)
    return np.concatenate([color, total], axis=2)


def drawn(camera, draw):
    sheet = Sheet(1920, 1080)
    draw(sheet)
    return sheet.render(camera)


def build_paper(camera):
    """The scroll: torn parchment on two rollers, green country, a river, blue mountains, and the dragon's burnt land."""
    rng = random.Random(7)
    land = smooth([(60, 480), (190, 446), (330, 440), (470, 425), (600, 420), (760, 390), (930, 372), (1060, 390), (1200, 440), (1420, 540),
                   (1660, 590), (1850, 620), (1862, 800), (1845, 975), (1600, 1000), (1300, 978), (1000, 1006), (700, 985), (400, 1004), (90, 985), (62, 760)], closed=True)
    ash = smooth([(1130, 500), (1060, 400), (1130, 300), (1210, 230), (1250, 140), (1350, 92), (1560, 78), (1840, 84), (1872, 330), (1868, 610), (1740, 668), (1560, 640), (1420, 566), (1270, 560)], closed=True)

    def paper(sheet):
        sheet.shape(rough([(34, 40), (1886, 40), (1882, 1040), (38, 1040)], rng, 5), srgb("#F1D3A0"), LINE, 7)
        for x, base, width, height in ((150, 500, 170, 90), (560, 490, 260, 170), (420, 490, 250, 130), (270, 500, 260, 175), (690, 480, 240, 140)):
            mountain(sheet, rng, x, base, width, height, "#B3C5D8", "#92A9C4", None, snow="#F8F0E2")

    def country(sheet):
        sheet.fill([(0, 0), (1920, 0), (1920, 1080), (0, 1080)], srgb("#BFC67F"))
        for points, color in (([(-20, 640), (240, 545), (470, 600), (720, 505), (960, 560), (1200, 520), (1420, 640), (1660, 650), (1940, 720)], "#B4BD72"),
                              ([(-20, 800), (330, 700), (640, 775), (930, 715), (1240, 785), (1540, 735), (1940, 830)], "#A9B367"),
                              ([(-20, 960), (300, 905), (640, 940), (960, 870), (1290, 925), (1620, 870), (1940, 930)], "#9FAA5E")):
            fold = smooth(points)
            sheet.fill(fold + [Vector((1940, 1090)), Vector((-20, 1090))], srgb(color))
            sheet.line(fold, 4, srgb("#8A9554"))
        river = smooth([(20, 890), (150, 896), (270, 925), (380, 950), (520, 945), (680, 1040)])
        sheet.line(river, 48, srgb("#6F88A0"))
        sheet.line(river, 38, srgb("#A9C3D6"))
        for start in (10, 24, 34):
            sheet.line([p + Vector((0, -5)) for p in river[start:start + 8]], 4, srgb("#E4EEF2"))

    def burnt(sheet):
        sheet.fill([(0, 0), (1920, 0), (1920, 1080), (0, 1080)], srgb("#A88C9F"))
        for x, y, size in ((1350, 190, 60), (1805, 150, 50)):
            smoke(sheet, x, y, size, "#8F7288")
        sheet.fill([Vector(p) for p in smooth([(1000, 420), (1300, 380), (1600, 400), (1940, 380)])] + [Vector((1940, 1080)), Vector((1000, 1080))], srgb("#7E6877"))
        for x, base, width, height, lava in ((1190, 420, 200, 120, False), (1520, 390, 240, 150, False), (1690, 380, 230, 170, False), (1350, 410, 270, 215, True),
                                             (1805, 400, 270, 245, True), (1185, 505, 190, 100, False), (1790, 600, 190, 105, False), (1420, 470, 180, 90, False)):
            mountain(sheet, rng, x, base, width, height, "#77616F", "#57454F", "#7E6877", lava=lava)

    def front(sheet):
        sheet.line(land, 5, srgb("#8E9A58"), closed=True)
        compass(sheet, 160, 170, 62)

    def last(sheet):
        sheet.line(ash, 6, srgb("#5E4A57"), closed=True)
        for y in (42, 1038):
            sheet.shape(smooth([(30, y - 24), (960, y - 28), (1890, y - 24), (1900, y), (1890, y + 24), (960, y + 20), (30, y + 24), (20, y)], closed=True), srgb("#E3BC85"), LINE, 6)
            sheet.line([(70, y + 8), (960, y + 4), (1850, y + 8)], 4, srgb("#B98F5F"))
            for x in (24, 1896):
                sheet.shape(circle(x, y, 23), srgb("#A5673A"), LINE, 6)
                sheet.shape(circle(x, y, 9), srgb("#C98A52"), LINE, 3)

    pixels = drawn(camera, paper)
    pixels = over(pixels, cut_out(drawn(camera, country), drawn(camera, lambda s: s.fill(land, LINE))))
    pixels = over(pixels, drawn(camera, front))
    pixels = over(pixels, cut_out(drawn(camera, burnt), drawn(camera, lambda s: s.fill(ash, LINE))))
    pixels = over(pixels, drawn(camera, last))
    grain = (textures._fbm(1920, 48, 5) - 0.5)[:1080] * 0.10 + (textures._fbm(1920, 5, 9, 3) - 0.5)[:1080] * 0.12
    pixels[..., :3] = np.clip(pixels[..., :3] * (1 + grain[..., None]), 0, 1)
    save("MapPaper", pixels)


def compass(sheet, x, y, r):
    ring = srgb("#6B4C39")
    sheet.line(circle(x, y, r), 5, ring, closed=True)
    sheet.line(circle(x, y, r * 0.72), 3, ring, closed=True)
    for reach, wide, turn in ((0.95, 0.16, 45), (1.32, 0.2, 0)):
        for quarter in range(4):
            angle = math.radians(turn + quarter * 90)
            tip = (x + math.cos(angle) * r * reach, y + math.sin(angle) * r * reach)
            for sign, color in ((1, "#5B3F30"), (-1, "#F6E0B8")):
                side = (x + math.cos(angle + sign * math.pi / 4) * r * wide, y + math.sin(angle + sign * math.pi / 4) * r * wide)
                sheet.shape([(x, y), tip, side], srgb(color), ring, 2)


def main():
    wanted = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    os.makedirs(EXPORT, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    camera = setup()
    library = {m.name: m for m in characters.build() + props.build() + castle.build() + roads.build()}
    for name in ICONS:
        if not wanted or name in wanted:
            build_icon(camera, library, name)
    for name, build in (("Helmet", lambda: build_helmet(camera, library)), ("Cloud", lambda: build_cloud(camera)), ("MapPaper", lambda: build_paper(camera))):
        if not wanted or name in wanted:
            build()


main()
