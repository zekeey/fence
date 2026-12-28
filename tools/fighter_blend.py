"""Build an editable .blend from the reference shells written by fighter.gd.

Run Blender in background mode with --python tools/fighter_blend.py followed
by -- build/fighter.json outputs/Fighter.blend [outputs/Fighter-HD.blend].
"""
import json
import sys
from math import radians
from pathlib import Path

import bmesh
import bpy
from mathutils import Color, Euler


def blender_xyz(point):
    # Inverse of Blender's glTF +Y Up export. Keep the simulation's metres.
    x, y, z = point
    return x, -z, y


def material(piece):
    name = piece["material"]
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    mat = bpy.data.materials.new(name)
    if bpy.app.version < (5, 0, 0):
        mat.use_nodes = True
    shader = mat.node_tree.nodes["Principled BSDF"]
    rgba = (*Color(piece["color"]).from_srgb_to_scene_linear(), 1.0)
    shader.inputs["Base Color"].default_value = mat.diffuse_color = rgba
    shader.inputs["Roughness"].default_value = mat.roughness = piece["roughness"]
    return mat


def add_piece(bm, piece, slot):
    verts = [bm.verts.new(blender_xyz(v)) for v in piece["vertices"]]
    faces = [bm.faces.new([verts[i] for i in tri]) for tri in piece["triangles"]]
    for face in faces:
        face.material_index = slot
        face.smooth = True
    # Weld each shell independently, including the repeated sphere poles.
    # Joining across pieces would fuse neighbouring fingers.
    bmesh.ops.remove_doubles(bm, verts=verts, dist=1e-6)
    # Both shell() and Godot's primitives emit each quad as two consecutive
    # triangles. Keep the fans around the end centres (more than six edges).
    diagonals = []
    for a, b in zip(faces[::2], faces[1::2]):
        if not a.is_valid or not b.is_valid:
            continue
        for edge in a.edges:
            if edge in b.edges and all(len(v.link_edges) <= 6 for v in edge.verts):
                diagonals.append(edge)
    bmesh.ops.dissolve_edges(bm, edges=diagonals)


def build_part(part):
    mesh = bpy.data.meshes.new(part["name"])
    bm = bmesh.new()
    for piece in part["pieces"]:
        mat = material(piece)
        if mat.name not in mesh.materials:
            mesh.materials.append(mat)
        add_piece(bm, piece, mesh.materials.find(mat.name))
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new(part["name"], mesh)
    obj.location = blender_xyz(part["origin"])
    obj.lock_location = obj.lock_rotation = obj.lock_scale = (True, True, True)
    bpy.context.scene.collection.objects.link(obj)


def prepare_scene():
    bpy.context.scene.unit_settings.system = 'METRIC'
    bpy.context.view_layer.objects.active = bpy.data.objects["head"]
    # One atlas across all objects, so even pieces sharing a material can
    # be painted independently.
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')
    bpy.ops.uv.smart_project(island_margin=0.002, margin_method='FRACTION')
    bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.select_all(action='DESELECT')

    for area in bpy.context.screen.areas:
        if area.type == 'VIEW_3D':
            space = area.spaces.active
            space.shading.color_type = 'MATERIAL'
            space.overlay.show_floor = space.overlay.show_cursor = False
            space.overlay.show_axis_x = space.overlay.show_axis_y = False
            view = space.region_3d
            view.view_location = (0, 0, 0.905)
            view.view_rotation = Euler((radians(85), 0, radians(159))).to_quaternion()
            view.view_perspective = 'ORTHO'
            view.view_distance = 2.8


def refine(obj):
    # Full Catmull-Clark smoothing pulls some end rings out of the joint.
    # Get both shapes on the same topology and use a quarter of the offset.
    bpy.context.view_layer.objects.active = obj
    sub = obj.modifiers.new("Detail", "SUBSURF")
    sub.levels = sub.render_levels = 1
    evaluated = obj.evaluated_get(bpy.context.evaluated_depsgraph_get())
    smooth = [v.co.copy() for v in evaluated.data.vertices]
    sub.subdivision_type = 'SIMPLE'
    sub.uv_smooth = 'NONE'
    bpy.ops.object.modifier_apply(modifier=sub.name)
    for vertex, target in zip(obj.data.vertices, smooth, strict=True):
        vertex.co = vertex.co.lerp(target, 0.25)
    obj.data.update()


def save(path):
    path.parent.mkdir(parents=True, exist_ok=True)
    bpy.context.view_layer.objects.active = bpy.data.objects["head"]
    bpy.ops.wm.save_as_mainfile(filepath=str(path), compress=True)


if __name__ == "__main__":
    if not bpy.app.background:
        raise RuntimeError("Run this script in a fresh background Blender process.")
    paths = [Path(arg).resolve() for arg in sys.argv[sys.argv.index("--") + 1:]]
    source, target = paths[:2]
    parts = json.loads(source.read_text())["objects"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for part in parts:
        build_part(part)
    prepare_scene()
    save(target)
    if len(paths) == 3:
        for obj in bpy.context.scene.objects:
            refine(obj)
        save(paths[2])
