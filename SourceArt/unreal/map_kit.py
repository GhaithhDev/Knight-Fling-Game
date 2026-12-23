"""What build_map.py and build_roads.py share: placing actors in the level, in Outliner folders, along a road.

A Frame turns a place on a road (cm along it, cm to the right of its middle, cm above it) into a place in the
world, so the same layout code works on the straight main road and on a side road that bends and climbs.
"""
import unreal

MAP = "/Game/Maps/L_Castle"
MESHES = "/Game/Art/Meshes"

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

UPRIGHT = ("Guard",)        # obstacles that stand straight on a slope; everything else lies along it

actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)


def setting(page, name):
    """A value from Project Settings > Knight Fling."""
    return unreal.get_default_object(unreal.load_class(None, f"/Script/KnightFling.Fling{page}Settings")).get_editor_property(name)


def spawn(kind, folder, label, location, rotation=unreal.Rotator()):
    actor = actors.spawn_actor_from_class(kind, location, rotation)
    actor.set_folder_path(folder)
    actor.set_actor_label(label)
    return actor


def find_all(kind):
    return [actor for actor in actors.get_all_level_actors() if isinstance(actor, kind)]


def straight(along, side, height):
    """The main road's frame: world location, yaw and pitch."""
    return unreal.Vector(along, side, height), 0.0, 0.0


class Folder:
    """One folder of the Outliner, filled along a road."""

    def __init__(self, path, frame=straight):
        self.folder = path
        self.frame = frame

    def is_empty(self):
        return not any(str(actor.get_folder_path()).startswith(self.folder) for actor in actors.get_all_level_actors())

    def place(self, kind, group, label, along, side, height=0.0, yaw=0.0, scale=1.0, upright=True):
        location, road_yaw, road_pitch = self.frame(along, side, height)
        rotation = unreal.Rotator(yaw=road_yaw + yaw, pitch=0.0 if upright else road_pitch)
        actor = spawn(kind, f"{self.folder}/{group}", label, location, rotation)
        if scale != 1.0:
            actor.set_actor_scale3d(unreal.Vector(scale, scale, scale))
        return actor

    def model(self, name, along, side=0.0, height=0.0, yaw=0.0, scale=1.0, shadows=True):
        actor = self.place(unreal.StaticMeshActor, "Scenery", name, along, side, height, yaw, scale)
        mesh = actor.static_mesh_component
        mesh.set_static_mesh(unreal.load_asset(f"{MESHES}/SM_{name}"))
        mesh.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)  # scenery never stops the knight
        mesh.set_editor_property("cast_shadow", shadows)

    def obstacle(self, row, along, side, height=0.0):
        self.place(unreal.FlingObstacle, "Obstacles", row, along, side, height, upright=row in UPRIGHT).set_editor_property("obstacle_id", row)

    def obstacle_group(self, name, along, lane, rng, count=None, height=None):
        """A GROUPS row, or a single obstacle by its row name. count and height replace the group's own ranges."""
        group = GROUPS.get(name, {})
        edge = setting("Knight", "LaneHalfWidth")
        count = count or rng.randint(*group.get("count", (1, 1)))
        height = rng.uniform(*group.get("height", (0, 0))) if height is None else height
        sweep = group.get("sweep", 0) * rng.choice((-1, 1))
        jitter = group.get("jitter", 0)
        for index in range(count):
            t = index / (count - 1) if count > 1 else 0.5
            side = lane + sweep * (t - 0.5) + rng.uniform(-jitter, jitter)
            z = height + group.get("arc", 0) * (1 - (2 * t - 1) ** 2)
            self.obstacle(group.get("id", name), along + (index - (count - 1) * 0.5) * group.get("gap", 0), max(-edge, min(edge, side)), z)
