"""Lays out the castle in /Game/Maps/L_Castle, as ordinary actors to tune by hand in the editor.

Run it like import_art.py (see SourceArt/README.md). The map is the truth, this only gives it a first draft:
it fills the 50 m stretches that are still empty and never touches one that has anything in it. To have a
stretch laid out afresh, delete its folder's actors in the Outliner, save, and run this again. To make the
castle longer, raise END_METERS and add rows to SECTIONS and ZONES.

Every stretch is a folder in the Outliner ("Castle/0050 m") holding Scenery, Lights, Signs and Obstacles.
"""
import random

import unreal

MAP = "/Game/Maps/L_Castle"
MESHES = "/Game/Art/Meshes"
STRETCH = 5000.0            # cm; the length of the scenery modules in blender/castle.py
START_METERS = -50          # one stretch behind the catapult, so the camera never sees an edge
END_METERS = 850

# -- scenery -----------------------------------------------------------------------------------------
# Scatter rows: model, average gap on one side (cm), nearest and farthest from the lane's middle (cm),
# how far each strays from an even row (0 to 1), random turn either way (degrees).

SECTIONS = [
    {"start": 0, "module": "ModuleField", "shadows": True, "scatter": [
        ("BannerPole", 1650, 700, 700, 0.0, 0), ("HayBale", 1650, 780, 1500, 1.0, 25), ("CrateStack", 2500, 600, 800, 1.0, 15),
        ("Barrel", 2500, 520, 700, 1.0, 180), ("GrassTuft", 260, 330, 1500, 1.0, 180), ("Bush", 1700, 1500, 3800, 1.0, 180)]},
    {"start": 100, "module": "ModuleCauseway", "shadows": True, "scatter": [
        ("BannerPole", 2500, 420, 420, 0.0, 0), ("Barrel", 1900, 370, 410, 1.0, 180), ("CrateStack", 3300, 340, 360, 1.0, 12),
        ("Bush", 1700, 1100, 3600, 1.0, 180)]},
    # Roofed: no shadows, so the sun still reaches the floor and shapes read. Torches light it instead.
    {"start": 250, "module": "ModuleBarracks", "shadows": False, "torches": 1250, "scatter": [
        ("Barrel", 1250, 500, 560, 0.5, 180), ("CrateStack", 2500, 500, 540, 0.7, 14), ("Chest", 2500, 520, 560, 0.7, 20),
        ("Bunk", 2500, 560, 590, 0.4, 0)]},
    {"start": 550, "module": "ModuleDragonRoad", "shadows": True, "scatter": [
        ("LavaCrack", 900, 120, 380, 1.0, 180), ("BannerPole", 2500, 420, 420, 0.0, 0)]},
]
SCATTER_SCALE = (0.85, 1.15)

LANDMARKS = {100: "Gatehouse", 250: "BarracksGate", 550: "BarracksExit", 800: "DragonCastle"}

TORCH_SIDE, TORCH_HEIGHT = 480, 400
TORCH = {"intensity": 120.0, "attenuation_radius": 640.0, "cast_shadows": False}
TORCH_COLOR = unreal.LinearColor(1.0, 0.5, 0.16)

SIGN_EVERY_METERS = 50
SIGN_Y = -400

# -- obstacles ---------------------------------------------------------------------------------------
# How likely each group is in each zone. None leaves the place empty.

ZONES = [
    (0, {"CoinLine": 2.5, "CoinArc": 1.5, "Guard": 2.0, "Crate": 1.5, "Haystack": 1.2, "ShieldPickup": 0.5, "Mud": 0.7, None: 1.2}),
    (250, {"CoinLine": 2.5, "CoinArc": 1.0, "Guard": 2.5, "Barricade": 1.5, "Crate": 1.0, "Haystack": 1.0, "Spikes": 0.8, "ShieldPickup": 0.6, None: 0.8}),
    (550, {"CoinLine": 2.0, "CoinArc": 1.5, "Guard": 2.0, "Crate": 1.0, "Haystack": 1.5, "Spikes": 1.8, "ShieldPickup": 0.7, None: 1.0}),
]

# Groups that are more than one obstacle standing on the ground. "id" is the obstacle's row in Project
# Settings; "height" a range (cm); "count" a range; "gap" between them; "arc" how much higher the middle is;
# "jitter" how far each strays sideways; "sweep" how far the line slants across the lane.
GROUPS = {
    "CoinLine": {"id": "Coin", "height": (70, 110), "count": (5, 8), "gap": 260, "sweep": 260},
    "CoinArc": {"id": "Coin", "height": (200, 480), "count": (5, 7), "gap": 280, "arc": 260, "sweep": 200},
    "Guard": {"count": (1, 2), "gap": 240, "jitter": 35},
    "Crate": {"count": (1, 3), "gap": 150, "jitter": 45},
    "ShieldPickup": {"height": (260, 560)},
}

ROWS_PER_STRETCH = 4        # rows of groups in one stretch
GROUPS_PER_ROW = 2          # side by side, so there is always a choice of where to steer
LANES = (-190, 0, 190)
SAFE_START_METERS = 30      # nothing closer to the catapult
LANDMARK_CLEAR_METERS = 7   # nothing in the gateways
FINISH_METERS = 800         # the Dragon's Tower: hitting it ends the demo
FINISH_CLEAR_METERS = 40
OBSTACLE_SEED = 1           # another number draws another layout

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def setting(page, name):
    """A value from Project Settings > Knight Fling."""
    return unreal.get_default_object(unreal.load_class(None, f"/Script/KnightFling.Fling{page}Settings")).get_editor_property(name)


def row_at(rows, meters, start):
    """The last row that starts at or before a distance."""
    return [row for row in rows if start(row) <= max(meters, 0)][-1]


class Stretch:
    """One 50 m folder of the castle."""

    def __init__(self, meters):
        self.meters = meters
        self.x = meters * 100.0
        self.folder = f"Castle/{meters:04d} m"

    def is_empty(self):
        return not any(str(actor.get_folder_path()).startswith(self.folder) for actor in actors.get_all_level_actors())

    def place(self, kind, group, label, x, y, z=0.0, yaw=0.0, scale=1.0):
        actor = spawn(kind, f"{self.folder}/{group}", label, unreal.Vector(x, y, z), unreal.Rotator(yaw=yaw))
        if scale != 1.0:
            actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
        return actor

    def model(self, name, x, y=0.0, yaw=0.0, scale=1.0, shadows=True):
        actor = self.place(unreal.StaticMeshActor, "Scenery", name, x, y, yaw=yaw, scale=scale)
        mesh = actor.static_mesh_component
        mesh.set_static_mesh(unreal.load_asset(f"{MESHES}/SM_{name}"))
        mesh.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)  # scenery never stops the knight
        mesh.set_editor_property("cast_shadow", shadows)

    def obstacle(self, row, x, y, z=0.0):
        self.place(unreal.FlingObstacle, "Obstacles", row, x, y, z).set_editor_property("obstacle_id", row)

    def build(self):
        section = row_at(SECTIONS, self.meters, lambda row: row["start"])
        self.add_scenery(section, random.Random(f"scenery {self.meters}"))
        self.add_torches(section.get("torches", 0))
        self.add_signs()
        self.add_obstacles(random.Random(f"obstacles {OBSTACLE_SEED} {self.meters}"))

    def add_scenery(self, section, rng):
        self.model(section["module"], self.x, shadows=section["shadows"])
        for name, gap, near, far, jitter, turn in section["scatter"]:
            for side in (-1, 1):
                along = gap * 0.5
                while along < STRETCH:
                    self.model(name, self.x + along + rng.uniform(-0.5, 0.5) * jitter * gap, side * rng.uniform(near, far),
                               rng.uniform(-turn, turn), rng.uniform(*SCATTER_SCALE), section["shadows"])
                    along += gap
        for meters, name in LANDMARKS.items():
            if self.covers(meters):
                self.model(name, meters * 100.0)

    def covers(self, meters):
        return self.x <= meters * 100.0 < self.x + STRETCH

    def add_torches(self, gap):
        along = gap * 0.5
        while gap and along < STRETCH:
            for side in (-1, 1):
                light = self.place(unreal.PointLight, "Lights", "Torch", self.x + along, side * TORCH_SIDE, TORCH_HEIGHT).point_light_component
                light.set_mobility(unreal.ComponentMobility.MOVABLE)
                light.set_editor_property("intensity_units", unreal.LightUnits.CANDELAS)
                light.set_light_color(TORCH_COLOR)
                for key, value in TORCH.items():
                    light.set_editor_property(key, value)
            along += gap

    def add_signs(self):
        for meters in range(self.meters, self.meters + int(STRETCH / 100), SIGN_EVERY_METERS):
            if meters > 0:
                self.place(unreal.FlingDistanceSign, "Signs", f"Sign {meters} m", meters * 100.0, SIGN_Y)

    def add_obstacles(self, rng):
        weights = row_at(ZONES, self.meters, lambda row: row[0])[1]
        for row in range(ROWS_PER_STRETCH):
            for lane in rng.sample(LANES, GROUPS_PER_ROW):
                x = self.x + STRETCH / ROWS_PER_STRETCH * (row + 0.5 + rng.uniform(-0.3, 0.3))
                name = rng.choices(list(weights), list(weights.values()))[0]
                if name and may_stand_at(x / 100.0):
                    self.add_group(name, x, lane, rng)
        if self.covers(FINISH_METERS):
            self.obstacle("DragonTower", FINISH_METERS * 100.0, 0.0)

    def add_group(self, name, x, lane, rng):
        group = GROUPS.get(name, {})
        count = rng.randint(*group.get("count", (1, 1)))
        height = rng.uniform(*group.get("height", (0, 0)))
        sweep = group.get("sweep", 0) * rng.choice((-1, 1))
        jitter = group.get("jitter", 0)
        for index in range(count):
            t = index / (count - 1) if count > 1 else 0.5
            y = lane + sweep * (t - 0.5) + rng.uniform(-jitter, jitter)
            z = height + group.get("arc", 0) * (1 - (2 * t - 1) ** 2)
            self.obstacle(group.get("id", name), x + (index - (count - 1) * 0.5) * group.get("gap", 0), max(-LANE_EDGE, min(LANE_EDGE, y)), z)


def may_stand_at(meters):
    if meters < SAFE_START_METERS or meters >= FINISH_METERS - FINISH_CLEAR_METERS:
        return False
    return all(abs(meters - landmark) >= LANDMARK_CLEAR_METERS for landmark in LANDMARKS)


def spawn(kind, folder, label, location, rotation=unreal.Rotator()):
    actor = actors.spawn_actor_from_class(kind, location, rotation)
    actor.set_folder_path(folder)
    actor.set_actor_label(label)
    return actor


def place_run_actors():
    """The actors the game is played with: one of each, where the first run starts."""
    placed = {}
    for kind in (unreal.FlingEnvironment, unreal.FlingTrack, unreal.FlingCatapult, unreal.FlingKnight, unreal.FlingCameraRig, unreal.FlingSoundscape):
        found = [actor for actor in actors.get_all_level_actors() if isinstance(actor, kind)]
        name = kind.__name__.replace("Fling", "")
        placed[name] = found[0] if found else spawn(kind, "Game", name, unreal.Vector())
        if not found:
            unreal.log(f"MAP placed {name}")
            if name == "Knight":
                cup = next(part for part in placed["Catapult"].get_components_by_class(unreal.SceneComponent) if part.get_name() == "Cup")
                placed[name].set_actor_transform(cup.get_world_transform(), False, False)
            if name == "CameraRig":
                view = setting("Camera", "AimView")
                camera, look = view.get_editor_property("camera_offset"), view.get_editor_property("look_offset")
                placed[name].set_actor_location_and_rotation(camera, unreal.MathLibrary.find_look_at_rotation(camera, look), False, False)


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        levels.load_level(MAP)
    else:
        levels.new_level(MAP)
    place_run_actors()
    for meters in range(START_METERS, END_METERS, int(STRETCH / 100)):
        stretch = Stretch(meters)
        if stretch.is_empty():
            stretch.build()
            unreal.log(f"MAP built {stretch.folder}")
        else:
            unreal.log(f"MAP kept {stretch.folder} as it is")
    levels.save_current_level()
    unreal.log(f"MAP saved with {len(actors.get_all_level_actors())} actors")


LANE_EDGE = setting("Knight", "LaneHalfWidth")
main()
