# Source art

Everything in `/Game/Art` and `/Game/Audio` is generated from here. Change the Python, build, import.
The map, `/Game/Maps/L_Castle`, is different: it is edited by hand in the editor (see "The map" in `CLAUDE.md`).

## Build and import

Close the editor first. From the project folder, in PowerShell:

```powershell
& "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" -b --factory-startup -P SourceArt/blender/build_art.py
```

```powershell
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\KnightFling.uproject" -run=pythonscript -script="$PWD/SourceArt/unreal/import_art.py" -EnablePlugins="PythonScriptPlugin,EditorScriptingUtilities" -AllowCommandletRendering -unattended -nosplash
```

Pictures for the map and the HUD are painted by a second script, from the same models, before importing:

```powershell
& "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" -b --factory-startup -P SourceArt/blender/map_art.py
```

To redo only some models, add ` -- Crate Barrel` to the first command and put the same names after
`import_art.py` in the second. `materials`, `meshes` or `pictures` there rebuilds only that part.

Sounds work the same way:

```powershell
& "C:\Program Files (x86)\Steam\steamapps\common\Blender\blender.exe" -b --factory-startup -P SourceArt/audio/build_audio.py
```

```powershell
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\KnightFling.uproject" -run=pythonscript -script="$PWD/SourceArt/unreal/import_audio.py" -EnablePlugins="PythonScriptPlugin,EditorScriptingUtilities" -AllowCommandletRendering -unattended -nosplash
```

Filling empty stretches of the map (stretches with anything in them are left alone):

```powershell
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\KnightFling.uproject" -run=pythonscript -script="$PWD/SourceArt/unreal/build_map.py" -EnablePlugins="PythonScriptPlugin,EditorScriptingUtilities" -AllowCommandletRendering -unattended -nosplash
```

Laying side roads that aren't in the map yet (roads already there are left alone):

```powershell
& "D:\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "$PWD\KnightFling.uproject" -run=pythonscript -script="$PWD/SourceArt/unreal/build_roads.py" -EnablePlugins="PythonScriptPlugin,EditorScriptingUtilities" -AllowCommandletRendering -unattended -nosplash
```

## Files

| File | What it holds |
|---|---|
| `blender/palette.py` | Every colour, from the art guide |
| `blender/kit.py` | Shape helpers (boxes, lathes, lofts, slabs, arches) and the FBX export |
| `blender/castle.py` | 50 m scenery modules, gates and towers, backdrops |
| `blender/roads.py` | Side roads: road and wall pieces, the fork, signs, trees, the watchtower court, the treasure |
| `blender/props.py` | Catapult, obstacles, loose props, effects |
| `blender/characters.py`, `poses.py` | The knight's parts, the guard, and poses for previews |
| `blender/textures.py` | Painted pattern sheets and the sky's clouds |
| `blender/map_art.py` | The map's parchment and cloud, and an inked icon per landmark |
| `blender/preview.py` | Contact sheets, for looking at models without Unreal |
| `audio/synth.py`, `audio/build_audio.py` | The building blocks of sound, and every sound and the music |
| `unreal/import_art.py` | Imports meshes and textures, builds the materials |
| `unreal/build_map.py` | Lays out stretches of the castle that are still empty |
| `unreal/build_roads.py` | Lays out junctions and side roads that aren't in the map yet |
| `unreal/map_kit.py` | What both layout scripts share: placing actors, folders, obstacle groups |
| `unreal/import_audio.py` | Imports the sounds and marks the loops |

## Conventions

- Units are cm. Models face -X (toward the camera) unless they travel; +X is down the lane, +Y right.
- Vertex colour is the paint; its alpha marks polished steel. UV1.x picks the painted pattern, UV1.y is
  how much the wind moves it (Unreal flips V on import; `M_Toon` accounts for it).
- Material slots are `Toon` or `Glow` and are matched by name on import.
- Arches over the lane leave 1300 cm of headroom, above the knight's flight ceiling.
