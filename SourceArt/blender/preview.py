"""Renders quick flat-colour previews without opening Unreal: a contact sheet of models, or the posed knight.

    blender -b --factory-startup -P SourceArt/blender/preview.py -- out.png Model1 Model2 ...
    blender -b --factory-startup -P SourceArt/blender/preview.py -- out.png pose:Flight

Poses use the same joint table and rotations as Project Settings > Knight Fling > Knight Rig (see poses.py).
"""
import math
import os
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import castle      # noqa: E402
import characters  # noqa: E402
import poses       # noqa: E402
import props       # noqa: E402
import roads       # noqa: E402

CELL = 520


def setup():
    scene = bpy.context.scene
    scene.render.engine = "BLENDER_WORKBENCH"
    shading = scene.display.shading
    shading.light, shading.color_type = "STUDIO", "VERTEX"
    shading.show_object_outline = shading.show_cavity = shading.show_shadows = True
    scene.view_settings.view_transform = "Standard"
    scene.world = bpy.data.worlds.new("w")
    shading.background_type, shading.background_color = "VIEWPORT", (0.85, 0.75, 0.6)
    scene.render.resolution_x = scene.render.resolution_y = CELL
    camera = bpy.data.objects.new("cam", bpy.data.cameras.new("cam"))
    camera.data.clip_end = 1e6
    scene.collection.objects.link(camera)
    scene.camera = camera
    return camera


def shoot(camera, objects, view, path):
    bpy.context.view_layer.update()
    corners = [o.matrix_world @ Vector(c) for o in objects for c in o.bound_box]
    low = Vector(min(c[i] for c in corners) for i in range(3))
    high = Vector(max(c[i] for c in corners) for i in range(3))
    center, radius = (low + high) / 2, (high - low).length / 2
    away = Vector(view).normalized()
    camera.location = center + away * radius * 2.5
    camera.rotation_euler = (-away).to_track_quat("-Z", "Y").to_euler()
    camera.data.lens = 40
    bpy.context.scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def main():
    out, names = sys.argv[sys.argv.index("--") + 1], sys.argv[sys.argv.index("--") + 2:]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    camera = setup()
    library = {m.name: m for m in characters.build() + props.build() + castle.build() + roads.build()}
    tiles = []
    for name in names:
        if name.startswith("pose:"):
            objects = poses.assemble(library, name[5:])
            views = [(-1, 0, 0.35), (-1, 0.9, 0.4), (0, 1, 0.1), (1, -0.4, 0.2)]
        else:
            objects = [library[name].to_object()]
            views = [(-1, 0.55, 0.45)]
        for view in views:
            path = f"{out}.{len(tiles)}.png"
            shoot(camera, objects, view, path)
            tiles.append(path)
        for obj in objects:
            bpy.data.objects.remove(obj)
    join(tiles, out)


def join(tiles, out):
    import numpy as np
    columns = min(4, len(tiles))
    rows = math.ceil(len(tiles) / columns)
    sheet = np.ones((rows * CELL, columns * CELL, 4), dtype=np.float32)
    for index, path in enumerate(tiles):
        image = bpy.data.images.load(path)
        pixels = np.empty(CELL * CELL * 4, dtype=np.float32)
        image.pixels.foreach_get(pixels)
        r, c = rows - 1 - index // columns, index % columns
        sheet[r * CELL:(r + 1) * CELL, c * CELL:(c + 1) * CELL] = pixels.reshape(CELL, CELL, 4)
        os.remove(path)
    image = bpy.data.images.new("sheet", columns * CELL, rows * CELL)
    image.pixels.foreach_set(sheet.ravel())
    image.filepath_raw, image.file_format = out, "PNG"
    image.save()


main()
