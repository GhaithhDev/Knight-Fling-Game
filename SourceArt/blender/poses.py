"""The knight's joints and poses, for previews. The game's copy is in FlingRigSettings.cpp: keep them the same.

A pose lists (pitch, yaw, roll) per joint in degrees, Unreal's FRotator order, each relative to its parent.
"""
from mathutils import Matrix, Vector

from kit import rotator

# joint: (model, parent, offset from the parent joint in cm)
JOINTS = {
    "Pelvis": ("KnightTorso", None, (0, 0, 0)),
    "Skirt": ("KnightSkirt", "Pelvis", (0, 0, 0)),
    "Head": ("KnightHelmet", "Pelvis", (0, 0, 45)),
    "PlumeRoot": ("KnightPlumeRoot", "Head", (-7, 0, 33.5)),
    "PlumeMid": ("KnightPlumeMid", "PlumeRoot", (-26, 0, 5.6)),
    "PlumeTip": ("KnightPlumeTip", "PlumeMid", (-27, 0, -8.6)),
    "ShoulderL": ("KnightUpperArm", "Pelvis", (0, -23, 34)),
    "ElbowL": ("KnightForearmL", "ShoulderL", (0, 0, -30)),
    "ShoulderR": ("KnightUpperArm", "Pelvis", (0, 23, 34)),
    "ElbowR": ("KnightForearmR", "ShoulderR", (0, 0, -30)),
    "HipL": ("KnightThigh", "Pelvis", (0, -10.5, -8)),
    "KneeL": ("KnightShin", "HipL", (0, 0, -54)),
    "HipR": ("KnightThigh", "Pelvis", (0, 10.5, -8)),
    "KneeR": ("KnightShin", "HipR", (0, 0, -54)),
}

POSES = {
    "Stand": {"ShoulderL": (0, 0, 12), "ShoulderR": (0, 0, -12), "ElbowR": (-75, 0, 0), "PlumeRoot": (10, 50, 0)},
    "Crouch": {
        "Pelvis": (-34, 0, 0), "Head": (26, 0, 0), "PlumeRoot": (14, 68, 0), "PlumeMid": (4, 10, 0),
        "ShoulderL": (42, -7, 51), "ElbowL": (18, 44, -9), "ShoulderR": (37, 13, -44), "ElbowR": (9, 52, 23),
        "HipL": (104, -26, 0), "KneeL": (-128, 0, 0), "HipR": (104, 26, 0), "KneeR": (-128, 0, 0), "Skirt": (-30, 0, 0),
    },
    "Flight": {
        "Pelvis": (-66, 0, 0), "Head": (50, 0, 0), "PlumeRoot": (18, 62, 0), "PlumeMid": (6, 12, 0),
        "ShoulderL": (78, 14, 87), "ElbowL": (7, 59, -2), "ShoulderR": (72, 31, -43), "ElbowR": (-19, 38, 0),
        "HipL": (-12, -12, 6), "KneeL": (-14, 0, 0), "HipR": (-4, 12, -6), "KneeR": (-22, 0, 0), "Skirt": (-16, 0, 0),
    },
    "Dash": {
        "Pelvis": (-76, 0, 0), "Head": (62, 0, 0), "PlumeRoot": (14, 40, 0),
        "ShoulderL": (54, -72, 4), "ElbowL": (5, 62, -9), "ShoulderR": (60, -85, -175), "ElbowR": (-20, -13, -12),
        "HipL": (-6, -6, 0), "KneeL": (-6, 0, 0), "HipR": (-6, 6, 0), "KneeR": (-10, 0, 0),
    },
    "Slam": {
        "Pelvis": (-24, 0, 0), "Head": (-14, 0, 0), "PlumeRoot": (60, 20, 0),
        "ShoulderL": (45, 5, 21), "ElbowL": (-15, -28, -90), "ShoulderR": (41, 14, -113), "ElbowR": (-38, -137, 15),
        "HipL": (84, -16, 0), "KneeL": (-104, 0, 0), "HipR": (60, 16, 0), "KneeR": (-110, 0, 0),
    },
    "Landed": {
        "Pelvis": (-88, 0, 0), "Head": (30, 14, 0), "PlumeRoot": (30, 74, 0), "PlumeMid": (-20, 0, 0),
        "ShoulderL": (0, 0, 96), "ElbowL": (0, 0, 10), "ShoulderR": (10, 0, -100), "ElbowR": (10, 0, 0),
        "HipL": (0, -16, 14), "KneeL": (-8, 0, 0), "HipR": (0, 16, -14), "KneeR": (-34, 0, 0), "Skirt": (-10, 0, 0),
    },
}


def assemble(library, pose_name):
    pose = POSES[pose_name]
    world, objects = {}, []
    mirror = Matrix.Diagonal((1, -1, 1, 1))
    for joint, (model, parent, offset) in JOINTS.items():
        local = Matrix.Translation(Vector(offset)) @ rotator(*pose.get(joint, (0, 0, 0))).to_4x4()
        world[joint] = world[parent] @ local if parent else local
        obj = library[model].to_object()
        obj.matrix_world = mirror @ world[joint] @ mirror
        objects.append(obj)
    return objects
