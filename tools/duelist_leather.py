"""Fit the boots and gloves to the HD template, in millimetres in Blender's rest pose."""
from math import cos, sin, sqrt, tau

import bmesh
import bpy
from mathutils import Color, Vector


def leather(name, color, rough, metal=0.0):
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name)
    if bpy.app.version < (5, 0, 0):
        mat.use_nodes = True
    shader = mat.node_tree.nodes["Principled BSDF"]
    rgb = Color([n / 255 for n in bytes.fromhex(color)]).from_srgb_to_scene_linear()
    shader.inputs["Base Color"].default_value = mat.diffuse_color = (*rgb, 1.0)
    shader.inputs["Roughness"].default_value = mat.roughness = rough
    shader.inputs["Metallic"].default_value = mat.metallic = metal
    return mat


class Part:
    # Model one side, mirrored at the body centre. Every row belongs to one
    # existing object, so its pivot and its movement in the game stay intact.
    def __init__(self, name, side, centre, materials, keep=False):
        self.obj = bpy.data.objects[name + ("_r" if side == 1 else "_l")]
        self.side = side
        self.centre = centre
        self.bm = bmesh.new()
        if keep:
            self.bm.from_mesh(self.obj.data)
        self.obj.data.materials.clear()
        for m in materials:
            self.obj.data.materials.append(m)

    def loft(self, rings, slots):
        last = None
        for i, ring in enumerate(rings):
            row = [self.bm.verts.new(Vector(((self.centre + x) * self.side, y, z)) * .001
                                     - self.obj.location) for x, y, z in ring]
            if last is None:
                self.bm.faces.new(row)
            else:
                for k in range(len(row)):
                    f = self.bm.faces.new([last[k - 1], last[k], row[k], row[k - 1]])
                    f.material_index = slots[i - 1] if isinstance(slots, list) else slots
                    f.smooth = True
            last = row
        self.bm.faces.new(last)

    def section(self, rows, segments=28):
        # z, width, depth, centre y, material up to the next row.
        self.loft([[(w * cos(a), y + d * sin(a), z) for a in angles(segments)]
                   for z, w, d, y, slot in rows], [r[-1] for r in rows])

    def cord(self, points, radius, slot):
        # A seam or a brass wire on the outward face.
        rings = []
        path = list(map(Vector, points))
        for i, p in enumerate(path):
            tangent = (path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]).normalized()
            v = tangent.cross(Vector((1, 0, 0))).normalized()
            u = tangent.cross(v)
            rings.append([p + radius * (u * cos(a) + v * sin(a)) for a in angles(6)])
        self.loft(rings, slot)

    def finish(self):
        bmesh.ops.recalc_face_normals(self.bm, faces=list(self.bm.faces))
        self.bm.to_mesh(self.obj.data)
        self.bm.free()
        self.obj.data.update()


def angles(n):
    return [tau * i / n for i in range(n)]


def boot(shaft):
    # Folds over the ankle, a low strap and a turned-down cuff below the knee.
    shaft.section([
        (64, 6, 7, -4, 0), (70, 30, 36, -4, 0), (95, 38, 45, -4, 0),
        (98, 40, 47, -4, 1), (100, 41, 48, -4, 1), (116, 41, 48, -4, 1),
        (118, 40, 47, -4, 0), (119, 37, 44, -4, 0), (126, 38, 44, -4, 0),
        (134, 40, 47, -4, 0), (139, 39, 46, -4, 0), (143, 37, 43, -4, 0),
        (150, 40, 46, -5, 0), (156, 40, 46, -5, 0), (163, 37, 43, -5, 0),
        (175, 39, 45, -5, 0), (201, 39, 44, -6, 0), (266, 45, 50, -9, 0),
        (330, 51, 57, -12, 0), (385, 53, 59, -11, 0), (414, 54, 60, -10, 0),
        (416, 58, 64, -10, 1), (419, 59, 65, -10, 1), (422, 58, 64, -10, 0),
        (425, 57, 63, -10, 1), (455, 56, 62, -7, 1), (458, 57, 63, -7, 0),
        (463, 57, 63, -7, 0), (465, 55, 61, -7, 0), (467, 52, 58, -7, 0),
        (508, 53, 58, -1, 0), (515, 52, 57, 0, 0), (545, 34, 40, 0, 0),
        (551, 6, 7, 0, 0),
    ])
    shaft.cord([(40, -5, 119), (41, -5, 180), (41, -6, 201),
                (47, -9, 266), (53, -12, 330), (55, -11, 385), (56, -10, 416)], 2.3, 1)
    # One small tongue in a forged brass frame.
    shaft.cord([(40, -14, 99), (42, -4, 99), (40, 6, 99), (40, 6, 117),
                (42, -4, 117), (40, -14, 117), (40, -14, 99)], 1.9, 2)
    shaft.cord([(42, -14, 108), (43, 0, 108)], 1.3, 2)
    for a in angles(36):
        shaft.loft([[(w * cos(b), -10 + d * sin(b), z) for w, d, z in
                     [(57, 63, 429), (58, 64, 429), (58, 64, 430.3), (57, 63, 430.3)]]
                    for b in (a, a + .09)], 0)
    shaft.finish()


def shoe(part, toes):
    # Cross sections from heel to tip, overlapping over the flexing toe joint.
    # Each has a flattened outsole and a raised welt.
    rows = ([(106, 13, 19, 39), (119, 29, 9, 48), (135, 37, 3, 54),
             (158, 45, 1, 55), (180, 45, 1, 51), (202, 37, 3, 45),
             (217, 24, 7, 37), (225, 13, 12, 29), (227, 5, 17, 24)]
            if toes else
            [(-87, 6, 29, 53), (-79, 19, 19, 65), (-64, 30, 5, 75),
             (-40, 38, 1, 86), (-10, 40, 3, 89), (1, 42, 6, 90),
             (34, 43, 8, 88), (64, 42, 6, 82), (94, 39, 5, 73),
             (115, 35, 9, 68), (133, 29, 16, 61), (151, 15, 26, 51),
             (158, 5, 33, 43)])
    rings = []
    for y, w, z, top in rows:
        edge = z + min(10, (top - z) * .32)
        half = [(.53 * w, z), (.68 * w, z + 1), (.82 * w, edge - 1),
                (.82 * w, edge), (.79 * w, edge + 1)]
        upper = [(w * cos(a), edge + .28 * (top - edge) + .72 * (top - edge) * sin(a))
                 for a in [tau * i / 24 for i in range(13)]]
        profile = half + upper + [(-x, h) for x, h in reversed(half)]
        rings.append([(x, y, h) for x, h in profile])
    part.loft(rings, 0)
    part.bm.faces.index_update()
    for face in part.bm.faces:
        if len(face.verts) != 4:
            continue
        # Keep the tread darker than the rim in raking light.
        k = (face.index - 1) % len(rings[0])
        if k in (0, 1, 2, 21, 22):
            face.material_index = 2
        if k in (3, 4, 19, 20):
            face.material_index = 1
    part.finish()


def glove(part):
    # Three tapered points on the back of the glove, gathered under the wrist.
    part.section([(846, 19, 35, 2, 1), (848, 21, 39, 2, 1), (858, 22, 38, 1, 1),
                  (861, 20, 36, 1, 0)], 24)
    for sign in (-1, 0, 1):
        points = []
        for z, width, depth, offset in [(791, 15, 40, 20), (800, 16, 41, 19),
                                        (815, 17, 42, 16), (835, 18, 39, 11),
                                        (848, 19, 36, 8)]:
            x = width * sqrt(1 - (sign * offset / depth) ** 2)
            points.append((x, 2 + sign * offset, z))
        part.cord(points, 1.3, 1)
    part.loft([[(x, 1 + r * cos(a), 854 + r * sin(a)) for a in angles(10)]
               for x, r in [(20, 3), (22, 3.6), (23, 2)]], 2)
    part.finish()


def build():
    hide = leather("Oiled hide", "34221c", .50)
    trim = leather("Chestnut piping", "59392a", .41)
    sole = leather("Stacked sole", "1c1413", .72)
    brass = leather("Boot brass", "bb8644", .32, .66)
    for side in (-1, 1):
        boot(Part("shin", side, 90, (hide, trim, brass)))
        for name in ("foot", "toes"):
            shoe(Part(name, side, 90, (hide, trim, sole)), name == "toes")
        glove(Part("hand", side, 185, (hide, trim, brass), keep=True))
        for name in ("thumb", "thumb_tip", "fingers", "fingertips"):
            part = Part(name, side, 185, (hide,), keep=True)
            part.finish()
