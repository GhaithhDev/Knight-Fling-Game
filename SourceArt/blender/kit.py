"""Modelling kit: builds low-poly storybook models from code and exports them for Unreal.

A Model collects faces. Every face carries:
  colour   painted into the vertex colours (sRGB, straight from palette.py); alpha is the steel mask
  detail   which painted pattern the master material lays over it (see DETAILS), stored in UV1.x
  sway     how much the wind moves it (0 to 1), stored in UV1.y
  slot     "Toon" (lit, cel shaded) or "Glow" (unlit: flames, lava, sky)

Everything is authored in Unreal's space: centimetres, +X forward, +Y right, +Z up.
"""
import math
from contextlib import contextmanager

import bpy
from mathutils import Matrix, Vector

# Order must match the channel order in textures.py (T_DetailA rgba, then T_DetailB rgba); 0 is plain.
DETAILS = {"plain": 0, "wood": 1, "flagstone": 2, "blocks": 3, "grass": 4, "hay": 5, "wash": 6, "cloth": 7, "rope": 8}

# Size of one repeat of each pattern, in cm.
DETAIL_SIZE = {"plain": 100, "wood": 120, "flagstone": 800, "blocks": 600, "grass": 1600, "hay": 90, "wash": 900, "cloth": 200, "rope": 60}

SMOOTH_ANGLE = 38.0


def srgb(hex_color):
    value = hex_color.lstrip("#")
    return tuple(int(value[i:i + 2], 16) / 255.0 for i in (0, 2, 4))


def shade(color, amount):
    return tuple(min(1.0, c * amount) for c in color)


def rotator(pitch=0.0, yaw=0.0, roll=0.0):
    """The same matrix Unreal builds from FRotator(pitch, yaw, roll)."""
    sp, cp = math.sin(math.radians(pitch)), math.cos(math.radians(pitch))
    sy, cy = math.sin(math.radians(yaw)), math.cos(math.radians(yaw))
    sr, cr = math.sin(math.radians(roll)), math.cos(math.radians(roll))
    x = (cp * cy, cp * sy, sp)
    y = (sr * sp * cy - cr * sy, sr * sp * sy + cr * cy, -sr * cp)
    z = (-(cr * sp * cy + sr * sy), cy * sr - cr * sp * sy, cr * cp)
    return Matrix(((x[0], y[0], z[0]), (x[1], y[1], z[1]), (x[2], y[2], z[2])))


def frame_along(direction):
    """Two axes across a direction, for placing rings along it."""
    d = Vector(direction).normalized()
    helper = Vector((0, 0, 1)) if abs(d.z) < 0.95 else Vector((1, 0, 0))
    side = d.cross(helper).normalized()
    return side, side.cross(d).normalized()


class Model:
    def __init__(self, name):
        self.name = name
        self.verts = []
        self.faces = []
        self.stack = [Matrix.Identity(4)]

    # -- placement -------------------------------------------------------------------------------

    @contextmanager
    def at(self, location=(0, 0, 0), pitch=0.0, yaw=0.0, roll=0.0, scale=1.0):
        """Everything added inside the block is moved, turned and scaled."""
        local = Matrix.Translation(Vector(location)) @ rotator(pitch, yaw, roll).to_4x4()
        scales = (scale, scale, scale) if isinstance(scale, (int, float)) else scale
        self.stack.append(self.stack[-1] @ local @ Matrix.Diagonal((*scales, 1.0)))
        yield self
        self.stack.pop()

    @contextmanager
    def mirrored(self):
        """Everything added inside the block is mirrored left to right (across Y = 0)."""
        self.stack.append(self.stack[-1] @ Matrix.Diagonal((1, -1, 1, 1)))
        yield self
        self.stack.pop()

    def both_sides(self, build):
        """Runs build() once as authored on +Y and once mirrored to -Y."""
        build()
        with self.mirrored():
            build()

    # -- faces -----------------------------------------------------------------------------------

    def add(self, points, faces, color, detail="plain", steel=0.0, sway=None, slot="Toon", detail_size=None):
        """Adds a closed or open shell. color may be one colour or a list with one per face; sway(point) gives 0-1."""
        matrix = self.stack[-1]
        flip = matrix.determinant() < 0
        base = len(self.verts)
        self.verts += [matrix @ Vector(p) for p in points]
        weights = [sway(Vector(p)) if sway else 0.0 for p in points]
        for index, face in enumerate(faces):
            order = tuple(reversed(face)) if flip else tuple(face)
            face_color = color[index] if isinstance(color, list) else color
            self.faces.append({
                "verts": [base + i for i in order],
                "sway": [weights[i] for i in order],
                "color": (*face_color[:3], steel),
                "detail": detail,
                "size": detail_size or DETAIL_SIZE[detail],
                "slot": slot,
            })

    def loft(self, rings, color, cap_start=True, cap_end=True, closed=True, **look):
        """Skins a list of equally sized rings of points."""
        count = len(rings[0])
        points = [p for ring in rings for p in ring]
        faces = []
        span = count if closed else count - 1
        for r in range(len(rings) - 1):
            for i in range(span):
                j = (i + 1) % count
                faces.append((r * count + i, r * count + j, (r + 1) * count + j, (r + 1) * count + i))
        if cap_start:
            faces.append(tuple(reversed(range(count))))
        if cap_end:
            faces.append(tuple((len(rings) - 1) * count + i for i in range(count)))
        self.add(points, faces, color, **look)

    # -- shapes ----------------------------------------------------------------------------------

    def box(self, center, size, color, pitch=0.0, yaw=0.0, roll=0.0, bevel=0.0, taper=1.0, **look):
        """A box; bevel (cm) chamfers its edges along Z, taper scales the top."""
        hx, hy, hz = (s * 0.5 for s in size)
        b = min(bevel, hx * 0.9, hy * 0.9)

        def ring(z, inset, scale):
            x, y = (hx - inset) * scale, (hy - inset) * scale
            if b <= 0:
                return [(x, y, z), (-x, y, z), (-x, -y, z), (x, -y, z)]
            c = b * scale
            return [(x, y - c, z), (x - c, y, z), (-x + c, y, z), (-x, y - c, z),
                    (-x, -y + c, z), (-x + c, -y, z), (x - c, -y, z), (x, -y + c, z)]

        rings = [ring(-hz, 0, 1), ring(hz, 0, taper)] if b <= 0 else [
            ring(-hz, b * 0.6, 1), ring(-hz + b * 0.6, 0, 1), ring(hz - b * 0.6, 0, taper), ring(hz, b * 0.6, taper)]
        with self.at(center, pitch, yaw, roll):
            self.loft(rings, color, **look)

    def beam(self, start, end, width, height, color, bevel=2.0, **look):
        """A squared timber between two points."""
        a, b = Vector(start), Vector(end)
        side, up = frame_along(b - a)
        w, h, c = width * 0.5, height * 0.5, min(bevel, width * 0.3, height * 0.3)
        outline = [(w, -h + c), (w, h - c), (w - c, h), (-w + c, h), (-w, h - c), (-w, -h + c), (-w + c, -h), (w - c, -h)]
        rings = [[p + side * x + up * y for x, y in outline] for p in (a, b)]
        look.setdefault("detail", "wood")
        self.loft(rings, color, **look)

    def tube(self, path, radii, color, sides=10, flatten=1.0, cap=True, **look):
        """A round tube through points, with one radius per point. flatten squashes it along its 'up'."""
        path = [Vector(p) for p in path]
        rings = []
        for i, point in enumerate(path):
            ahead = path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]
            side, up = frame_along(ahead)
            rings.append([point + side * (math.cos(a) * radii[i]) + up * (math.sin(a) * radii[i] * flatten)
                          for a in (2 * math.pi * k / sides for k in range(sides))])
        self.loft(rings, color, cap_start=cap, cap_end=cap, **look)

    def cylinder(self, start, end, radius, color, end_radius=None, sides=14, **look):
        self.tube([start, end], [radius, radius if end_radius is None else end_radius], color, sides, **look)

    def lathe(self, profile, color, center=(0, 0, 0), sides=16, squash=(1.0, 1.0), cap=True, arc=360.0, **look):
        """Spins a profile of (radius, z) around Z. color may be a list with one colour per band."""
        closed = arc >= 360.0
        steps = sides if closed else sides + 1
        angles = [math.radians(arc) * k / sides for k in range(steps)]
        rings = [[(center[0] + math.cos(a) * r * squash[0], center[1] + math.sin(a) * r * squash[1], center[2] + z)
                  for a in angles] for r, z in profile]
        if isinstance(color, list):
            for band in range(len(rings) - 1):
                self.loft(rings[band:band + 2], color[band], cap_start=cap and band == 0,
                          cap_end=cap and band == len(rings) - 2, closed=closed, **look)
        else:
            self.loft(rings, color, cap_start=cap, cap_end=cap, closed=closed, **look)

    def ball(self, center, radii, color, sides=14, stacks=8, **look):
        rx, ry, rz = (radii,) * 3 if isinstance(radii, (int, float)) else radii
        rings = []
        for s in range(stacks + 1):
            a = math.pi * (s / stacks - 0.5)
            c = max(math.cos(a), 0.02)
            rings.append([(center[0] + math.cos(t) * rx * c, center[1] + math.sin(t) * ry * c, center[2] + math.sin(a) * rz)
                          for t in (2 * math.pi * k / sides for k in range(sides))])
        self.loft(rings, color, **look)

    def slab(self, outline, thickness, color, plane="yz", center=(0, 0, 0), **look):
        """A flat shape cut from an outline of 2D points. plane 'yz' faces X, 'xz' faces Y, 'xy' lies flat."""
        h = thickness * 0.5
        place = {
            "yz": lambda u, v, d: (d, u, v),
            "xz": lambda u, v, d: (u, d, v),
            "xy": lambda u, v, d: (u, v, d),
        }[plane]
        rings = [[Vector(place(u, v, d)) + Vector(center) for u, v in outline] for d in (-h, h)]
        self.loft(rings, color, **look)

    def arch_wall(self, x, depth, half_width, height, opening_half, spring, color, rise=None, segments=14, base=0.0, **look):
        """A wall across the lane (in the YZ plane) with an arched opening. The arch springs at 'spring' cm up."""
        rise = opening_half if rise is None else rise
        arc = [(opening_half * math.cos(math.pi * k / segments), spring + rise * math.sin(math.pi * k / segments))
               for k in range(segments + 1)]
        inner = [(opening_half, base)] + arc + [(-opening_half, base)]
        outer = []
        for y, z in inner:
            if z <= spring:
                outer.append((math.copysign(half_width, y), z))
            else:
                # Push arch points out to the wall's rectangle along rays from the arch centre.
                dy, dz = y, z - spring
                t = min(half_width / abs(dy) if abs(dy) > 1e-3 else 1e9, (height - spring) / dz if dz > 1e-3 else 1e9)
                outer.append((dy * t, spring + dz * t))
        n = len(inner)
        points = []
        for d in (-depth * 0.5, depth * 0.5):
            points += [(x + d, y, z) for y, z in inner] + [(x + d, y, z) for y, z in outer]
        faces = []
        for i in range(n - 1):
            a, b, c, d = i, i + 1, n + i + 1, n + i
            k = 2 * n
            faces += [(a, b, c, d), (k + a, k + d, k + c, k + b), (a, k + a, k + b, b), (d, c, k + c, k + d)]
        self.add(points, faces, color, **look)
        # Corner fillers where the arch rays skip the rectangle's top corners.
        corners = [(sign * half_width, height) for sign in (1, -1)]
        for corner in corners:
            near = sorted(range(n), key=lambda i: (Vector(outer[i]) - Vector(corner)).length)[:2]
            p, q = outer[near[0]], outer[near[1]]
            if (Vector(p) - Vector(corner)).length > 1 and (Vector(q) - Vector(corner)).length > 1:
                self.slab([p, corner, q], depth, color, center=(x, 0, 0), **look)

    # -- output ----------------------------------------------------------------------------------

    def to_object(self):
        """Creates the Blender object. Blender is right-handed, so Y is mirrored on the way in (the FBX import mirrors it back)."""
        mesh = bpy.data.meshes.new(self.name)
        points = [(v.x, -v.y, v.z) for v in self.verts]
        mesh.from_pydata(points, [], [list(reversed(f["verts"])) for f in self.faces])
        slots = []
        for face in self.faces:
            if face["slot"] not in slots:
                slots.append(face["slot"])
        for slot in slots:
            mesh.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot))

        uv0 = mesh.uv_layers.new(name="Pattern")
        uv1 = mesh.uv_layers.new(name="Paint")
        colors = mesh.color_attributes.new("Color", "BYTE_COLOR", "CORNER")
        for polygon, face in zip(mesh.polygons, self.faces):
            polygon.material_index = slots.index(face["slot"])
            sway = list(reversed(face["sway"]))
            normal = polygon.normal
            axis = max(range(3), key=lambda i: abs(normal[i]))
            for k, loop in enumerate(polygon.loop_indices):
                p = mesh.vertices[mesh.loops[loop].vertex_index].co
                # Box projection: patterns keep one real-world size on every model.
                u, v = ((p.y, p.z), (p.x, p.z), (p.x, p.y))[axis]
                uv0.data[loop].uv = (u / face["size"], v / face["size"])
                uv1.data[loop].uv = (DETAILS[face["detail"]] / 10.0, sway[k])
                colors.data[loop].color_srgb = face["color"]

        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.scene.collection.objects.link(obj)
        self._finish_normals(obj)
        return obj

    @staticmethod
    def _finish_normals(obj):
        import bmesh
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.02)
        bmesh.ops.dissolve_degenerate(bm, edges=bm.edges, dist=0.01)
        _point_shells_outward(bmesh, bm)
        limit = math.radians(SMOOTH_ANGLE)
        for face in bm.faces:
            face.smooth = True
        for edge in bm.edges:
            edge.smooth = len(edge.link_faces) == 2 and edge.calc_face_angle(math.pi) < limit
        bm.to_mesh(obj.data)
        bm.free()


def _point_shells_outward(bmesh, bm):
    """Turns closed shells right side out. Open sheets (ground, cloth) keep the side they were drawn with:
    they have no outside, so Blender would guess, and the ground could end up facing down."""
    bm.faces.ensure_lookup_table()
    drawn = [face.normal.copy() for face in bm.faces]
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    seen = set()
    for start in bm.faces:
        if start.index in seen:
            continue
        shell, queue, is_open = [], [start], False
        seen.add(start.index)
        while queue:
            face = queue.pop()
            shell.append(face)
            for edge in face.edges:
                is_open = is_open or len(edge.link_faces) == 1
                for other in edge.link_faces:
                    if other.index not in seen:
                        seen.add(other.index)
                        queue.append(other)
        if is_open:
            for face in shell:
                if face.normal.dot(drawn[face.index]) < 0:
                    face.normal_flip()


def export(obj, folder):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.export_scene.fbx(
        filepath=f"{folder}/SM_{obj.name}.fbx", use_selection=True, object_types={"MESH"},
        global_scale=0.01, apply_unit_scale=True, apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y", axis_up="Z", mesh_smooth_type="FACE", use_tspace=False,
        colors_type="SRGB", prioritize_active_color=True, bake_anim=False, use_triangles=True)
