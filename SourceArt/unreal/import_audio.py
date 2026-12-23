"""Brings the WAV files made by SourceArt/audio/build_audio.py into /Game/Audio. L_ files are set to loop.

Run it like import_art.py (see SourceArt/README.md).
"""
import glob
import os

import unreal

EXPORT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "export", "audio")
FOLDER = "/Game/Audio"
assets = unreal.EditorAssetLibrary


def import_sound(path):
    task = unreal.AssetImportTask()
    for key, value in {"filename": os.path.abspath(path), "destination_path": FOLDER, "automated": True, "replace_existing": True, "save": False}.items():
        task.set_editor_property(key, value)
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    name = os.path.splitext(os.path.basename(path))[0]
    sound = assets.load_asset(f"{FOLDER}/{name}")
    loops = name.startswith("L_")
    sound.set_editor_property("looping", loops)
    if loops:  # keeps its place while silent, so the music layers stay in step
        sound.set_editor_property("virtualization_mode", unreal.VirtualizationMode.PLAY_WHEN_SILENT)
    assets.save_loaded_asset(sound)
    unreal.log(f"AUDIO {name}: {sound.get_editor_property('duration'):.2f} s")


for wav in sorted(glob.glob(f"{EXPORT}/*.wav")):
    import_sound(wav)
