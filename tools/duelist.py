"""Dress the high-density template in a fitted doublet. All measurements in mm."""
import sys
from math import ceil, cos, exp, pi, sin, tau
from pathlib import Path

import bmesh
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).parent))
import duelist_head
import duelist_leather
from fighter_blend import prepare_scene, refine, save

# Keep these details in the same object and on the same pivot as the cloth.
# Rays from each segment's centre fit the braid to the actual ellipses.
class Tailor:
    def __init__(self, key, axis=0, folds=0):
        self.obj = bpy.data.objects[key]
        self.bm = bmesh.new()
        self.bm.from_mesh(self.obj.data)
        self.centre = Vector((axis, 0, 0))
        self.origin = self.obj.location * 1000
        if folds:
            # Add rows along the sleeve and trouser legs for soft creases.
            long_edges = [e for e in self.bm.edges
                          if abs(e.verts[0].co.z-e.verts[1].co.z) > .012]
            bmesh.ops.subdivide_edges(self.bm, edges=long_edges, cuts=2, use_grid_fill=True)
            for v in self.bm.verts:
                p = v.co * 1000 + self.origin - self.centre
                radial = Vector((p.x, p.y, 0))
                if radial.length < 10:
                    continue
                phase = p.z * .143 + p.x * .037 + .8 * sin(.068 * p.z - .032 * p.y)
                gathering = max(exp(-((p.z-h)/70)**2) for h in (571, 832, 965, 1140))
                depth = folds * (.34 + .66 * gathering) * (sin(phase) + .4 * sin(2 * phase))
                v.co += radial.normalized() * (.001 * depth)
        self.surface = BVHTree.FromBMesh(self.bm)

    def point(self, a, z, height):
        direction = Vector((sin(a), cos(a), 0))
        centre = self.centre + Vector((0, 0, z))
        hit = self.surface.ray_cast((centre-self.origin)*.001 + direction*.3, -direction)[0]
        if hit is None:
            raise ValueError((self.obj.name, a, z))
        return hit + direction * (.001 * height)

    def strip(self, material, rows):
        slots = self.obj.data.materials
        if material.name not in slots:
            slots.append(material)
        slot = slots.find(material.name)
        last = []
        for row in rows:
            current = [self.bm.verts.new(point) for point in row]
            if last:
                for j in range(1, len(row)):
                    f = self.bm.faces.new((last[j-1], last[j], current[j], current[j-1]))
                    f.normal_update()
                    centre = f.calc_center_median() * 1000 + self.origin - self.centre
                    if f.normal.dot(Vector((centre.x, centre.y, 0))) < 0:
                        f.normal_flip()
                    f.material_index = slot
                    f.smooth = True
            last = current

    def band(self, material, lo, hi, lift=1.4, arc=(-pi, pi), n=48, curve=lambda a: 0):
        # Sample across wide bands too, so sleeve folds stay under the cuff.
        steps = max(2, ceil((hi-lo)/8))
        def row(j):
            a = arc[0] + (arc[1]-arc[0]) * j / n
            return [self.point(a, lo+(hi-lo)*k/steps+curve(a),
                               lift-(.7 if k in (0, steps) else 0))
                    for k in range(steps+1)]
        self.strip(material, (row(j) for j in range(n+1)))

    def line(self, material, a, width, lo, hi, lift=1.6, curve=lambda z: 0, n=16):
        def row(j):
            z = lo + (hi-lo) * j / n
            return [self.point(a + curve(z) + t*width, z, lift - abs(t)*.5) for t in (-1, 0, 1)]
        self.strip(material, (row(j) for j in range(n+1)))

    def stud(self, a, z, width=5):
        centre = self.point(a, z, 1.6)
        normal = Vector((sin(a), cos(a), 0))
        across = Vector((cos(a), -sin(a), 0))
        rings = []
        for j in range(11):
            t = tau * j / 10
            tangent = (across*cos(t) + Vector((0, 0, sin(t)))) * width
            rings.append([centre + (normal*d + tangent*r)*.001 for d, r in
                          ((-.8, .85), (1.2, 1), (2.3, .78), (2.6, .01))])
        self.strip(brass, rings)

    def finish(self):
        # Close ring seams while keeping details separate from the base.
        bmesh.ops.remove_doubles(self.bm, verts=list(self.bm.verts), dist=.000001)
        self.bm.normal_update()
        self.bm.to_mesh(self.obj.data)
        self.bm.free()


def doublet():
    for key, lo, hi, buttons in [("chest", 1254, 1524, [1268, 1308, 1348, 1388, 1428, 1468, 1506]),
                                  ("belly", 1042, 1195, [])]:
        cloth = Tailor(key, folds=.8)
        # A dark facing, two piped edges and hand-set brass clasps.
        if key == "chest":
            cloth.line(facing, 0, .136, lo, hi, 1.3, n=28)
            cloth.band(gold, lo, lo+3, 2.1, (-.13, .13), 6)
        else:
            # Leave the overlap plain. A continuous button line would break
            # across the two rigid shells as the duellist turns at the waist.
            cloth.band(facing, 1052, 1084, 1.6)
            cloth.band(gold, 1078, 1081, 2.2)
        for side in [-1, 1]:
            if key == "chest":
                cloth.line(gold, side*.121, .009, lo, hi, 2.05, n=30)
            cloth.line(facing, side*1.37, .035, lo, min(hi,1432), 1.3,
                       lambda z: side*((z-1080)/570)**2, 28)
            cloth.line(facing, pi + side*.32, .018, lo, min(hi,1422), 1.5,
                       lambda z: side*(z-1035)*.0009, 28)
        for z in buttons:
            cloth.stud(0, z, 5.7)
        if key == "chest":
            # Curved rows of soutache on the breast, each ending in a brass button.
            for z, width in [(1310,.45), (1350,.56), (1390,.66), (1430,.74)]:
                for side in [-1, 1]:
                    arc = (.11*side, width*side)
                    cloth.band(gold, z-2, z+1.5, 2.0, arc, 9, lambda a: 29*a*a)
                    cloth.stud(width*side, z+29*width*width, 4.1)
            # Shallow V across the back of the shoulders.
            for side in [-1, 1]:
                for z, w, m, h in [(1382, 20, facing, 1.5), (1383, 3, gold, 2.3)]:
                    cloth.band(m, z, z+w, h, (pi, pi+side*1.44), 24,
                               lambda a: 54*sin(abs(a-pi)))
            # Eight-pointed star embroidered on the back yoke.
            for j in range(8):
                t = j*pi/4
                length = 30 if j % 2 == 0 else 20
                rows = []
                for r,w in ((2, 1), (8, 4), (14, 3), (length, .25)):
                    rows.append([cloth.point(pi + (r*sin(t)+u*cos(t))/166,
                                             1449+r*cos(t)-u*sin(t), 2.2)
                                 for u in (-w, w)])
                cloth.strip(gold, rows)
            cloth.stud(pi, 1449, 5)
        cloth.finish()

    collar = Tailor("neck")
    collar.band(linen, 1510, 1572, 2.6)
    collar.band(linen, 1566, 1577, 3.6)
    collar.band(facing, 1515, 1545, 3.9)
    collar.band(gold, 1539, 1543, 4.6)
    collar.stud(0, 1526)
    collar.finish()

    belt = Tailor("belt")
    for z in (1011, 1035):
        belt.band(edge, z, z+3, 2)
    for z in (1009, 1035):
        belt.band(brass, z, z+5, 4.4, (-.18, .18), 10)
    for a in (-.17, .17):
        belt.line(brass, a, .017, 1011, 1038, 4.4, n=5)
    belt.band(brass, 1022, 1026, 4, (-.18, .055), 8)
    for a in (-.48, .48, -1.55, 1.55, -2.35, 2.35):
        belt.line(edge, a, .045, 1007, 1040, 3, n=6)
    belt.finish()


def sleeves(side, suffix):
    cap = Tailor("shoulder_" + suffix, 175*side)
    cap.band(facing, 1431, 1447, 2.8, (-.42*side, side*(pi+.42)), 32)
    cap.band(gold, 1436, 1440, 3.6, (-.42*side, side*(pi+.42)), 32)
    for i in range(1, 8):
        cap.line(gold, i*side*pi/8, .04, 1446, 1503, 1.8, n=10)
    cap.finish()
    arm = Tailor("upper_arm_" + suffix, side*185, 2.35)
    arm.band(facing, 1342, 1380, 1.8)
    for z in (1345, 1373):
        arm.band(gold, z, z+4, 2.5)
    for a in (-.8, .8):
        arm.line(facing, side*pi/2+a, .035, 1154, 1345)
    arm.finish()
    cuff = Tailor("forearm_" + suffix, side*185, 2.15)
    cuff.band(linen, 868, 909, 3.1)
    cuff.band(facing, 902, 962, 2.4)
    for z in (906, 952):
        cuff.band(gold, z, z+4, 3.4)
    for z in (918, 932, 946):
        cuff.stud(side*1.37, z, 3.4)
    cuff.finish()
    thigh = Tailor("thigh_" + suffix, side*90, 2.25)
    for a in (-.105, .105):
        thigh.line(facing, side*pi/2 + a, .049, 524, 900, 1.9, n=36)
    thigh.finish()


def build():
    global brass, gold, linen, edge, facing
    duelist_head.build()
    duelist_leather.build()
    brass = bpy.data.materials["Boot brass"]
    edge = bpy.data.materials["Chestnut piping"]
    linen = duelist_leather.leather("Linen", "e3d5b7", .84)
    gold = duelist_leather.leather("Braid", "c19b5d", .64, .15)
    facing = duelist_leather.leather("Velvet", "211f2b", .86)
    doublet()
    sleeves(1, "r")
    sleeves(-1, "l")
    bpy.context.view_layer.update()


if __name__ == "__main__":
    if not bpy.app.background:
        raise RuntimeError("Run from Blender in background mode.")
    out = Path(sys.argv[sys.argv.index("--")+1]).resolve()
    # Measure against the source triangles before fitting any detail.
    objects = list(bpy.context.scene.objects)
    assert len(objects) == 31
    reference = {o.name: BVHTree.FromPolygons([v.co.copy() for v in o.data.vertices],
                                             [p.vertices[:] for p in o.data.polygons])
                 for o in objects}
    for obj in objects:
        refine(obj)
    build()
    # Limit local relief as well as each object's bounds. Hair and scalp
    # share an origin and overlap at the temples and along the hairline.
    for obj in objects:
        surfaces = [reference[obj.name]]
        if obj.name == "hair":
            surfaces.append(reference["head"])
        for vert in obj.data.vertices:
            point, _, _, distance = min((s.find_nearest(vert.co) for s in surfaces),
                                        key=lambda hit: hit[3])
            if distance > .010:
                assert distance < .014, f"Check the fit of {obj.name}"
                vert.co = point.lerp(vert.co, .0099 / distance)
        obj.data.update()
        assert all(t.area > 1e-12 for t in obj.data.loop_triangles), obj.name
    prepare_scene()
    save(out / "Duelist.blend")
    bpy.ops.export_scene.gltf(filepath=str(out / "duelist.glb"), export_format="GLB")
    print("Duelist triangles", sum(len(o.data.loop_triangles) for o in bpy.context.scene.objects))
