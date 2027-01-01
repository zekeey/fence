"""Exercise the normal Blender export and an edited, textured head on its own."""
import sys
from pathlib import Path

import bpy
from mathutils.bvhtree import BVHTree

folder = Path(sys.argv[sys.argv.index("--") + 1]).resolve()
assert len(bpy.context.scene.objects) == 31
bpy.ops.export_scene.gltf(filepath=str(folder / "whole.glb"), export_format="GLB")

head = bpy.data.objects["head"]
bpy.ops.object.select_all(action="DESELECT")
head.select_set(True)
bpy.context.view_layer.objects.active = head
subdivide = head.modifiers.new("Detail", "SUBSURF")
subdivide.levels = 2
skin = head.data.materials[0]
tex = skin.node_tree.nodes.new("ShaderNodeTexImage")
tex.image = bpy.data.images.new("Test", width=8, height=8)
tex.image.generated_color = (0.25, 0.5, 0.75, 1.0)
tex.image.pack()
shader = skin.node_tree.nodes["Principled BSDF"]
skin.node_tree.links.new(tex.outputs["Color"], shader.inputs["Base Color"])
bpy.ops.export_scene.gltf(filepath=str(folder / "player.glb"), export_format="GLB",
                          use_selection=True, export_apply=True)

# Reopen the denser copy and check the gap to the original on every piece.
def surface(obj):
    vertices = [v.co.copy() for v in obj.data.vertices]
    faces = [face.vertices[:] for face in obj.data.polygons]
    return vertices, BVHTree.FromPolygons(vertices, faces)


reference = {obj.name: surface(obj) for obj in bpy.context.scene.objects}
bpy.ops.wm.open_mainfile(filepath=str(folder / "Fighter HD.blend"), use_scripts=False)
worst = 0
triangles = 0
for obj in bpy.context.scene.objects:
    before, original = reference[obj.name]
    after, detailed = surface(obj)
    worst = max(worst, max(original.find_nearest(v)[3] for v in after),
                max(detailed.find_nearest(v)[3] for v in before))
    triangles += len(obj.data.loop_triangles)
print(f"HD mesh has {triangles} triangles. Maximum sampled distance {worst * 1000:.2f} mm.")
assert worst < 0.0045
bpy.ops.export_scene.gltf(filepath=str(folder / "opponent.glb"), export_format="GLB")
