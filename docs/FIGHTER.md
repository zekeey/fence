# Edit a Misura fighter in Blender

Open **Fighter HD.blend** for a denser starting mesh. Its 48,560 triangles come from subdividing the original shapes and easing the new vertices toward a smoother surface. **Fighter.blend** has the original rings with the triangle pairs joined into quads. Both files have the same object names, origins, units and UV layout. Save your work under a new name.

The example Mac build has a stock player and the denser opponent in `Models/opponent.glb`. Keep the `Models` folder beside the app. The game reads it once at launch. Moving a GLB out of that folder and restarting restores that fighter.

## Try just the head

1. Select `head` in the Outliner and press **Tab** for Edit Mode. Try a small change to the nose. Leave the object transforms locked.
2. Return to Object Mode with only `head` selected. Choose **File → Export → glTF 2.0**.
3. Set **Format** to **glTF Binary (.glb)**. Enable **Selected Objects**, leave **+Y Up** on and export normals, UVs and materials. If you added a modifier, enable **Apply Modifiers** in the exporter. Leave compression off.
4. Export to `Models/player.glb`. Quit and reopen the app. The game keeps the original hair and the other 28 parts. Use the side view to see your own face, or export to `Models/opponent.glb` to see it facing you. Save a copy of the example GLB first if you want to keep it.
5. To add more parts, select **all** the edited objects together and export again. Each file contains the complete set of replacements for one fighter. The last export replaces the previous file.

## What to preserve

- **Fit.** Edit vertices in metres. Keep the joint overlaps, open ends where the torso sections meet, and the original pose. Aim for a few millimetres of change. The linen sits only 4.5–6.5 mm above the reference rings. Keep details near bandages and the sword grip especially shallow.
- **Attachment.** Keep the 29 rigid objects separate. The `_r` and `_l` suffixes refer to the fighter’s right and left. Each group of four fingers bends in two sections. The thumb has its own two sections. Eyes and nose belong to `head`. Keep `hair` and `belt` separate so cuts can open them. Leave the objects unparented and keep their origins. No armature, shape keys or animation are needed.
- **Colour.** Use Principled BSDF **Base Color** or connect an Image Texture directly to it with the supplied UV map. The game also reads constant roughness and metallic values. The stock palette follows each fighter. Change the base colour or use a texture to override it. Make a shared material single-user first to change just one object. Bake procedural colours to an image. The game uses its own opaque wound shader.
- **Testing.** Try a guard, lunge, first-person view and a first-blood match. Check joints, bandages and the sword grip. The simulation keeps its original hit shapes, so new bulk can make contact or a wound look misplaced. The loader checks origins within 0.5 mm and the six sides of the bounding box within about 1 cm. It cannot check every fold. Unknown names, duplicates, moved pivots and incompatible objects leave their stock parts in place.

## Rebuild from source

In the `misura` worktree, run `tools/app.sh "Misura Models"` to build the app and simulation. Run `tools/fighter.sh` to create fresh Blender files in a new folder under `build/` and test the round trip. Set `GODOT` and `BLENDER` to the executable paths if needed. The tests export a complete figure, a textured head and the denser opponent. A warning about a deliberately misplaced head is expected.

When running Godot directly, put `Models/` beside `game/`. For the Mac app, put it beside `Misura Models.app`. The app does not need Blender installed to load your GLB.
