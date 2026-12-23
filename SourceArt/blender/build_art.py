"""Builds every model and texture and writes them to SourceArt/export.

    blender -b --factory-startup -P SourceArt/blender/build_art.py [-- ModelName ...]

With names, only those models are exported (textures are skipped). Then run
SourceArt/unreal/import_art.py to bring them into the project.
"""
import os
import sys

import bpy

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import castle      # noqa: E402
import characters  # noqa: E402
import props       # noqa: E402
import roads       # noqa: E402
import textures    # noqa: E402
from kit import export  # noqa: E402

EXPORT = os.path.normpath(os.path.join(HERE, "..", "export"))


def main():
    wanted = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
    os.makedirs(EXPORT, exist_ok=True)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    if not wanted:
        textures.build(EXPORT)
    for model in characters.build() + props.build() + castle.build() + roads.build():
        if wanted and model.name not in wanted:
            continue
        obj = model.to_object()
        export(obj, EXPORT)
        print(f"ART {model.name}: {len(obj.data.polygons)} faces")


main()
