"""Lays side roads and their junctions into /Game/Maps/L_Castle, as ordinary actors to tune by hand.

Run it like build_map.py, after it. Like that tool it only makes a first draft: a road whose Outliner folder
("Roads/Watchtower Hill") has anything in it is left alone. To lay one afresh, delete its folder, save, run again.

Making a junction touches the main road's stretch beside it: the wall and hills there make way (its scenery
module is swapped for one with a gap) and loose scenery standing on the new road is taken away. Each of those
is written to the log.
"""
import bisect
import math
import os
import random
import sys

import unreal

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from map_kit import MAP, MESHES, Folder, actors, find_all, levels, spawn  # noqa: E402

STEP = 25.0                 # cm between two samples of a road's plan
POINT_EVERY = 1600.0        # cm between two points of the finished curve
BEND_EASE = 0.25            # share of a bend spent turning in, and again turning out
LIFT = 3.0                  # cm above the main road's paving, so the two don't flicker where they overlap
SIGN_EVERY = 5000.0
SIGN_SIDE = -400

# Sideways profile of the bank a road is drawn on (blender/roads.py, road_bed): distance from the middle, height.
BANK = ((490, -4), (680, -30), (1500, -640), (2700, -1700))
ROAD_CLEAR = 700            # loose scenery of the main road this close to a side road's middle is taken away
SPLIT = 1500                # ...from this far along it, where the two roads begin to part

ROADS = [{
    "id": "WatchtowerHill", "name": "Watchtower Hill", "turn": unreal.FlingTurn.LEFT,
    "junction": {"id": "CastleFork", "name": "The castle fork", "at": 15000, "sign": (5750, -790)},
    # The main road's modules that make way.
    "modules": {"ModuleCauseway": {15000: "ModuleCausewayFork", 20000: "ModuleCausewayOpen"}},
    # Straights and bends in order: length (m), turn (degrees, left is negative).
    "bends": [(6, 0), (90, -75), (30, 0), (90, 80), (40, 0)],
    # Slope at distances along the road (m): rise per metre, eased from one to the next.
    "slopes": [(0, 0.0), (44, 0.0), (92, 0.15), (128, 0.13), (200, -0.13), (242, 0.0)],
    "walls": (19.0, 47.5),  # where the left and right wall begin (m)
    # Obstacles: metres along, lane (cm, right is positive), group, and for some how many or how high (cm).
    "obstacles": [
        (40, -40, "CoinLine", {"count": 9}), (70, -190, "Haystack", {}), (72, 150, "Crate", {"count": 2}), (84, 0, "CoinArc", {}),
        (98, 190, "Guard", {}), (103, -90, "Guard", {"count": 1}), (116, 190, "Haystack", {}), (120, -200, "Mud", {}),
        (131, -80, "CoinArc", {}), (142, 0, "ShieldPickup", {"height": 380}), (150, -190, "Crate", {"count": 3}), (155, 130, "Haystack", {}),
        (167, 0, "Guard", {"count": 2}), (179, 150, "CoinLine", {}), (186, -190, "Spikes", {}), (194, 70, "Haystack", {}),
        (205, 0, "CoinArc", {"count": 7}), (214, -190, "Guard", {}), (217, 190, "Crate", {"count": 2}), (229, -70, "Haystack", {}),
        (240, 110, "CoinLine", {}), (247, -120, "CoinLine", {})],
    # Loose scenery: model, average gap (m), nearest and farthest from the middle (cm), random turn (degrees).
    "scatter": [("BannerPole", 17, 580, 580, 0), ("GrassTuft", 5, 640, 1500, 180), ("Bush", 21, 1500, 3600, 180), ("Tree", 17, 1700, 4200, 180),
                ("Boulder", 23, 900, 2800, 180)],
    "end": "court",
}]


class Plan:
    """A road's middle line, worked out from its bends and slopes. Also the Frame things are placed with."""

    def __init__(self, road):
        self.points = []            # (x, y, z, yaw, slope) every STEP cm
        x, y, z, yaw = road["junction"]["at"], 0.0, LIFT, 0.0
        for meters, turn in road["bends"]:
            steps = round(meters * 100 / STEP)
            for k in range(steps):
                slope = self.slope_at(road["slopes"], len(self.points) * STEP / 100)
                self.points.append((x, y, z, yaw, slope))
                t = (k + 0.5) / steps
                yaw += turn / steps * min(1.0, t / BEND_EASE, (1 - t) / BEND_EASE) / (1 - BEND_EASE)
                x += math.cos(math.radians(yaw)) * STEP
                y += math.sin(math.radians(yaw)) * STEP
                z += slope * STEP
        self.points.append((x, y, z, yaw, 0.0))
        self.length = (len(self.points) - 1) * STEP

    @staticmethod
    def slope_at(keys, meters):
        i = min(max(bisect.bisect_right([key[0] for key in keys], meters), 1), len(keys) - 1)
        (a, low), (b, high) = keys[i - 1], keys[i]
        t = min(max((meters - a) / (b - a), 0.0), 1.0)
        return low + (high - low) * t * t * (3 - 2 * t)

    def at(self, along):
        return self.points[min(max(round(along / STEP), 0), len(self.points) - 1)]

    def frame(self, along, side, height):
        x, y, z, yaw, slope = self.at(along)
        past = along - min(max(round(along / STEP), 0), len(self.points) - 1) * STEP
        c, s = math.cos(math.radians(yaw)), math.sin(math.radians(yaw))
        return unreal.Vector(x + c * past - s * side, y + s * past + c * side, z + slope * past + height), yaw, math.degrees(math.atan(slope))

    def nearest(self, x, y):
        """Distance along the road and to its middle, of a place in the world."""
        gap, index = min((math.hypot(px - x, py - y), i) for i, (px, py, *_) in enumerate(self.points))
        return index * STEP, gap


class SideRoad(Folder):
    def __init__(self, road):
        self.road = road
        self.plan = Plan(road)
        super().__init__(f"Roads/{road['name']}", self.plan.frame)

    def build(self):
        rng = random.Random(self.road["id"])
        self.make_way()
        curve = self.add_road(self.add_junction())
        for meters, lane, group, options in self.road["obstacles"]:
            self.obstacle_group(group, meters * 100.0, lane, rng, **options)
        self.add_signs(curve.get_spline_length())
        self.add_scatter(rng)
        ENDS[self.road["end"]](self, rng)

    def add_junction(self):
        info = self.road["junction"]
        junction = spawn(unreal.FlingJunction, self.folder, info["name"], unreal.Vector(info["at"], 0, 0))
        junction.set_editor_property("junction_id", info["id"])
        junction.set_editor_property("display_name", unreal.Text(info["name"]))
        junction.set_editor_property("road", next(road for road in find_all(unreal.FlingRoad) if road.get_editor_property("start") is None))
        junction.get_editor_property("sign").set_relative_location(unreal.Vector(*info["sign"], 0), False, False)
        return junction

    def add_road(self, junction):
        actor = spawn(unreal.FlingRoad, self.folder, self.road["name"], unreal.Vector(*self.plan.points[0][:3]))
        for key, value in {"road_id": self.road["id"], "display_name": unreal.Text(self.road["name"]), "start": junction, "turn": self.road["turn"],
                           "left_wall_start_meters": self.road["walls"][0], "right_wall_start_meters": self.road["walls"][1]}.items():
            actor.set_editor_property(key, value)
        curve = actor.get_component_by_class(unreal.SplineComponent)
        count = round(self.plan.length / POINT_EVERY)
        gap = self.plan.length / count
        world = unreal.SplineCoordinateSpace.WORLD
        curve.set_spline_points([unreal.Vector(*self.plan.at(gap * k)[:3]) for k in range(count + 1)], world)
        for k in range(count + 1):
            _, _, _, yaw, slope = self.plan.at(gap * k)
            tangent = unreal.Vector(math.cos(math.radians(yaw)), math.sin(math.radians(yaw)), slope) * gap
            curve.set_tangent_at_spline_point(k, tangent, world)
        return curve

    def make_way(self):
        for actor in find_all(unreal.StaticMeshActor):
            mesh = actor.static_mesh_component.static_mesh
            if not mesh or not str(actor.get_folder_path()).startswith("Castle/"):
                continue
            name, place = mesh.get_name()[3:], actor.get_actor_location()
            swapped = self.road["modules"].get(name, {}).get(round(place.x))
            if swapped:
                actor.static_mesh_component.set_static_mesh(unreal.load_asset(f"{MESHES}/SM_{swapped}"))
                actor.set_actor_label(swapped)
                unreal.log(f"MAP {name} at {place.x / 100:.0f} m became {swapped}")
            elif name in LOOSE:
                along, gap = self.plan.nearest(place.x, place.y)
                if along > SPLIT and gap < ROAD_CLEAR and place.y < -300:
                    unreal.log(f"MAP took away {name} at {place.x / 100:.0f} m, it stood on {self.road['name']}")
                    actors.destroy_actor(actor)
                elif along > SPLIT and gap < BANK[-1][0]:
                    self.settle(actor, along, gap)

    def settle(self, actor, along, gap):
        """Stands the main road's loose scenery on the new road's bank where that covers its old spot."""
        place = actor.get_actor_location()
        place.z = max(place.z, self.plan.at(along)[2] + bank(gap))
        actor.set_actor_location(place, False, False)

    def add_signs(self, curve_length):
        """Signs read the distance along the curve, which cuts its bends a touch differently from the plan."""
        along = SIGN_EVERY * 2          # nearer the junction the main road's own sign is right beside it
        while along < curve_length:
            self.place(unreal.FlingDistanceSign, "Signs", f"Sign {along / 100:.0f} m", along * self.plan.length / curve_length, SIGN_SIDE)
            along += SIGN_EVERY

    def add_scatter(self, rng):
        for name, gap, near, far, turn in self.road["scatter"]:
            for side in (-1, 1):
                along = self.road["walls"][0 if side < 0 else 1] * 100 + gap * 50
                while along < self.plan.length:
                    out = rng.uniform(near, far)
                    self.scatter(name, along + (rng.uniform(-40, 40) * gap if turn else 0), side * out, rng.uniform(-turn, turn), rng.uniform(0.85, 1.15))
                    along += gap * 100

    def scatter(self, name, along, side, yaw, scale):
        spot = self.plan.frame(along, side, 0)[0]
        # Not on the main road or in the barracks' front wall, and not where the road's next bend comes round.
        if spot.y > -1300 or (abs(spot.x - 25200) < 500 and spot.y > -8300) or self.plan.nearest(spot.x, spot.y)[1] < abs(side) - 60:
            return
        self.model(name, along, side, max(bank(abs(side)), -self.plan.at(along)[2]) - 5, yaw, scale)


def bank(out):
    """Height of a road's bank, from the road, at a distance from its middle."""
    for (a, high), (b, low) in zip(BANK, BANK[1:]):
        if out <= b:
            return high + (low - high) * max(out - a, 0) / (b - a)
    return BANK[-1][1]


def add_court(road, rng):
    """The end of the line: a round court in a ruined watchtower, with the treasure that ends the run."""
    middle = road.plan.length + 1790            # the court's gate stands where the road's curve stops
    road.model("WatchCourt", middle)
    road.model("RuinedTower", middle + 1050, -1080)
    road.model("SignTurnBack", middle + 150, 900, yaw=-12, scale=0.85)
    road.obstacle("Treasure", middle + 400, 0)
    for along, side, scale in ((420, -270, 1.0), (330, 285, 1.15), (560, 240, 0.8), (120, -150, 0.6)):
        road.model("CoinPile", middle + along, side, yaw=rng.uniform(-180, 180), scale=scale)
    for along, side in ((1250, 620), (300, -1450), (-700, 1400), (1050, 1100)):
        road.model("Boulder", middle + along, side, yaw=rng.uniform(-180, 180), scale=rng.uniform(0.6, 0.9))
    for _ in range(22):
        angle = rng.uniform(-2.6, 2.6)
        road.model("GrassTuft", middle + math.cos(angle) * 1560, math.sin(angle) * 1560, yaw=rng.uniform(-180, 180), scale=rng.uniform(1.0, 1.6))


LOOSE = ("BannerPole", "HayBale", "CrateStack", "Barrel", "GrassTuft", "Bush")
ENDS = {"court": add_court}


def add_country():
    """The fields the side roads cross."""
    folder = Folder("Roads/Country")
    if folder.is_empty():
        folder.model("SideField", 0.0)
        unreal.log("MAP added the country beside the castle")


def main():
    levels.load_level(MAP)
    add_country()
    for row in ROADS:
        road = SideRoad(row)
        if road.is_empty():
            road.build()
            unreal.log(f"MAP laid {road.folder}, {road.plan.length / 100:.0f} m long")
        else:
            unreal.log(f"MAP kept {road.folder} as it is")
    levels.save_current_level()
    unreal.log(f"MAP saved with {len(actors.get_all_level_actors())} actors")


main()
