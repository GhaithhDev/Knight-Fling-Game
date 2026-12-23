# Knight Fling (Unreal Engine 5.9, C++)

Steam game: fling a tiny knight from a catapult through a castle, upgrade, fling further.
Target: a playable demo for Steam Next Fest, June 2027. This file is the map of the code and the
rules for adding to it.

## The loop

Aiming → Charging → Launching → Flying → Landing → Results → Shop → (fade) → Aiming.
`EFlingPhase` in `Core/FlingTypes.h`; `AFlingGameMode` moves between phases.

## Architecture

The game mode decides, actors and widgets present. Everything tunable is in a settings class.

| Folder | What it holds |
|---|---|
| `Core/` | `FlingGameMode` (runs the phases, finds the run's actors in the map, records the run), `FlingGameState` (everything the UI shows + events), `FlingPlayerController` (input routing, screens, fade, dev commands), `FlingInputBuilder` (Enhanced Input built from settings), `FlingCombo` (hits in a row and the gold multiplier), `FlingOptionsSubsystem` (music and sounds on or off, in their own save), `FlingTypes` |
| `Settings/` | One `UDeveloperSettings` per system, all under **Project Settings > Knight Fling**: Launch, Knight, Rig (knight joints and poses), Obstacles, Track, Progress, Combo, Feel, Audio, Camera, UI, Controls, Visuals, Roads, Map. Defaults in constructors, edits saved to `Config/DefaultGame.ini` |
| `Launch/` | `FlingCatapult` (aim, wind-up, arm swing, fires `OnArmReleased`), `LaunchMeter` |
| `Knight/` | `FlingKnight`: physics ball flying along +X, steered left and right inside the lane, dash, slam, smashing, flight ceiling, ground impacts, squash. `FlingLandingMarker`: the ring on the ground where he will come down. `FlingKnightRig`: the modelled knight, one mesh per body part on a small joint tree, blending between the poses in Rig settings |
| `Track/` | `FlingTrack` (solid ground, dust colours, best flag, puts obstacles back for a new run), `FlingObstacle` (placed in the map, everything else from its obstacle row), `FlingDistanceSign` (its number follows where it stands), `FlingEnvironment` (sun, painted sky, backdrops, post-process, blends between zone moods, also in the editor viewport), `FlingSurface` (dust colour interface) |
| `Road/` | `FlingRoad` (a road drawn as a curve in the map, dressed with road and wall pieces), `FlingJunction` (where a side road leaves; puts up its sign and barriers), `FlingRoute` (the way this run goes: turns lane coordinates into world ones and back), `FlingRoadSubsystem` (finds the roads and builds the route from the picks), `FlingChart` (the roads as a map needs them: flat lines, how far each is known, where it ends), `FlingTurn` |
| `Progress/` | `FlingProgressSubsystem` (coins, upgrades, stats, payouts, found junctions and road picks, save) and `FlingSaveGame` |
| `Feel/` | `FlingFeelSubsystem` (named presets: hit-stop, slow-mo, shake, FOV kick, sound, bursts, pulses), `FlingDebris` (physics bursts), `FlingPulse` (a drawn shape that grows and goes: dust ring, sword stroke), `FlingSpring`, `FlingEasing` |
| `Audio/` | `FlingSoundscape`: music (a tune, plus drums while flying) and the wind. One-off sounds belong to feel presets |
| `Camera/` | `FlingCameraRig`: the only camera; third person, behind the target looking down the lane. Three shots: catapult, flight chase, workshop. `FlingSpeedLinesComponent`: streaks past the camera at speed |
| `UI/` | `FlingHUDWidget`, `FlingAbilityWidget`, `FlingComboWidget`, `FlingPowerMeterWidget`, `FlingResultsWidget`, `FlingShopWidget`, `FlingPauseWidget`, `FlingUpgradeRowWidget`, `FlingRoadPickerWidget` (the workshop's Roads page), `FlingRoadArrowsWidget` (its drawn arrows), `FlingMenuWidget` (base of every screen with buttons; hears the map key), `FlingMapScreenWidget` (the map screen), `FlingMapWidget` (the parchment) and `FlingMapSheet` (what stands where on it), `FlingMinimapWidget`, `FlingInkPaint` (inked shapes, pictures, name plates), `FlingUIStyle` (house look), `WidgetTweener` (pops, exits, punches) |
| `Art/` | `FlingModelComponent` draws a model by name, `FlingArtSubsystem` finds and caches meshes, materials and UI pictures, `FlingModelNames` lists the names code uses, `FlingInk` the outline kinds |

World axes: +X is forward (distance), +Y is right, +Z is up. The camera is behind the action looking
along +X, so things meant to be seen face -X. Nothing but obstacles may stand in the lane (Y within ±450)
below the flight ceiling, or it blocks the camera. 1 m = 100 cm; settings say which unit they use.

## The map

`/Game/Maps/L_Castle` is the whole game world, built and saved: catapult, knight, camera, sky, scenery, torches,
signs and every obstacle are actors in it. It opens with the editor and looks there as it does in the game.

- The Outliner folder `Game` holds the actors a run is played with; `Castle/0050 m` and so on hold each 50 m
  stretch: `Scenery`, `Lights`, `Signs`, `Obstacles`.
- Scenery is plain static mesh actors: drag any `SM_` mesh in from `/Game/Art/Meshes`. Obstacles are
  `Fling Obstacle` actors with an `Obstacle Id`. Move, copy or delete them freely, then save the level.
- The layout is the same every run; hit obstacles return for the next one. Keep the catapult at X = 0.
- `SourceArt/unreal/build_map.py` made the first draft. It only fills stretches that are empty, so it never
  undoes hand edits; use it to lay out new ones.

## Roads

- Flight code works in **lane space**: X is distance along the route, Y is across, Z is height over the road.
  `FFlingRoute` turns that into world space, so on a bend only the presentation turns. Never assume world +X is
  forward for something that can be on a side road; ask the route (`UFlingRoadSubsystem::GetRoute` / `GetFacing`).
- A side road unlocks when the knight first reaches its junction. It is picked in the workshop and followed from
  the next fling on. The first pick is free, switching to a side road later costs gold (Roads > Switch Cost), and
  the main road is always free.
- A side road ends in an obstacle whose row has an `EndReason` (the Treasure). The main road runs to the end.
- `SourceArt/unreal/build_roads.py` lays a road that isn't in the map yet; after that it is edited by hand.

## Map and minimap

- Both are drawn from the road actors in the level (`FFlingChart::Survey`), so a new side road is on them without
  being listed anywhere: its line, its name, the chest at its end, its flag and its clouds.
- The parchment bends the main road along Map > Main Road Line; everything else hangs off that line. Landmarks are
  rows in Map > Landmarks, by road and metres. Clouds cover what nobody has reached.
- The minimap is the level itself seen from above, turned with the road. Its ground colour is the zone's `MapColor`.
- Tab opens the map anywhere; it pauses a run but not the workshop. A new screen with buttons should derive from
  `UFlingMenuWidget`, or Tab won't reach the map from it.

## What makes a flight fun

- **Steering** picks what to hit: Knight > Steering (`bSteeringEnabled` turns it off).
- **Smashing:** dashing or slamming into an obstacle whose row says `bSmashable` costs no speed, gives a push
  and refunds a use. Flying into it without either slows him down.
- **Combo:** hits on rows with `bBuildsCombo` count up while the timer lasts and multiply gold (Combo).
- Balance lives in Launch, Knight, Obstacles > Impact, Combo and Progress. When changing one, play several runs
  from a wiped save: early runs should end in the courtyard, and the tower should take upgrades and good play.

## Art

The look comes from `Docs/ArtReference/` (three images and the art guide). Models are flat-shaded and
hand-coloured; the drawn look is made in one place, so new things get it for free:

1. **Models are Python.** `SourceArt/blender/` builds every mesh and pattern texture (`palette.py` holds
   the colours, `kit.py` the shapes) and exports them to `SourceArt/export/`.
2. **One import script.** `SourceArt/unreal/import_art.py` brings them into `/Game/Art` and builds the
   materials: `M_Toon` (lit), `M_Glow` (unlit), `M_Sky`, and `PP_Ink`.
3. **`PP_Ink` does the style** for the whole screen: three flat tones, ink outlines, haze, paper grain.
   Tune it in Project Settings > Visuals, never per object. `EFlingInk` picks a heavier or no outline.

Pictures for the UI (`UI_<Name>`, in `/Game/Art/Pictures`) are painted by `map_art.py`, mostly from the models.
Commands and conventions are in `SourceArt/README.md`. Never edit `/Game/Art` by hand: the next import
overwrites it.

## How to add things

- **Obstacle:** add a row to Project Settings > Obstacles (or `FlingObstacleSettings.cpp`), give it a model, and place
  `Fling Obstacle` actors with its Id in the map. Subclass `AFlingObstacle` only for behaviour a row can't describe.
- **Model:** write a function in `SourceArt/blender/`, list it in `build_art.py`, build, import, then use
  its name (without `SM_`) in a settings row or add it to `FlingModelNames.h`.
- **Zone:** add a row to Track > Zones (name, start distance, mood, minimap colour), and one to Track > Dust if its ground differs.
  Lay it out in the map, by hand or with `build_map.py` (raise `END_METERS`, add its rows). A zone on a side road also names its `Road`.
- **Side road:** in the map, a `Fling Junction` on the main road and a `Fling Road` that starts at it, with its own
  Road Id, name and turn. Give it a zone row with that Road, and a Treasure at its end. Drag the curve's points to
  shape it, keeping bends wide. `build_roads.py` can lay a first draft: add a plan like Watchtower Hill's.
- **Landmark on the map:** a row in Map > Landmarks; for a new picture, a row in `ICONS` in `map_art.py`.
- **Scenery:** place it in the map. Leave the flight ceiling clear over the lane.
- **Mood:** sky, light, haze and tint of a zone are a row in Visuals > Moods; zones name theirs.
- **Pose:** add a row to Rig > Poses and a name in `FlingPoses`.
- **Upgrade:** add a row to Progress > Upgrades, with how the workshop writes its value. A new kind of
  stat also needs an `EFlingStat` value and the code that reads it via `UFlingProgressSubsystem::GetStat`.
- **Feel moment:** add a preset to Feel > Presets and call `UFlingFeelSubsystem::Play(Name, Location)`.
- **Hand-made art:** models are looked up by name, so a mesh made elsewhere can replace one by importing
  it over the same `SM_` name (take it out of `build_art.py` first). For a bigger change, make a Blueprint
  subclass of the actor and place that in the map instead.
- **UI in the editor:** make a Widget Blueprint subclass, name its widgets like the `BindWidgetOptional`
  members, and set the class in Project Settings > UI; the code-built layout is skipped when it has one.
- **Sounds:** write one in `SourceArt/audio/build_audio.py`, build and import it (see `SourceArt/README.md`), then set
  it as the `Sound` of a feel preset (`UFlingFeelSettings::AddSounds`). Any sound asset works there.

## Rules

- **Maps are prebuilt.** Everything that stands in the world is an actor saved in the level, visible and movable
  in the editor before Play. Code never builds or scatters a map at runtime; it only spawns what a moment
  creates (debris, dust, pulses). A tool may lay out a map, but its result is saved in the level, and it
  never overwrites hand edits. Anything new placed in a map must look right in the editor viewport too.
- **Every version stays playable.** Each build handed over goes to `Builds/v1`, `v2`, `v3`... with
  `Tools/package_build.ps1`, with a line in `Builds/README.md`. Never overwrite or delete an old one.
- Every tunable goes in its system's settings class with a comment saying what it does and its unit.
  No magic numbers in gameplay code; layout constants local to one widget are fine in that file.
- Small classes with one job. A function reads as a short list of well-named calls.
- Header comment on every class: what the player sees or what it does, and what it reads.
- The game mode, progress subsystem and game state own the rules; actors and widgets present them.
- After any wait (timer, tween callback, fade), check the phase or run serial before acting.
- Visual moments go through the feel subsystem and the tweener, not ad-hoc timers.
- Leave changes uncommitted unless asked.

## Dev commands (console, `~`)

- `FlingResetProgress`: wipe the save.
- `FlingAddCoins 500`: add coins.

## Packaging a build

Close the editor, then `.\Tools\package_build.ps1 v4 "What is new"` from the project folder.

## Building

Needs Visual Studio with the "Game development with C++" workload. Right-click `KnightFling.uproject`
> Generate Visual Studio project files, or just open the `.uproject` and let it compile.
Command line: `"<UE>\Engine\Build\BatchFiles\Build.bat" KnightFlingEditor Win64 Development -Project="<path>\KnightFling.uproject"`.
