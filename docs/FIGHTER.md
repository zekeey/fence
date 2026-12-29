# Misura Duelists

This is the "Uniform" of the start menu (Costume). Both fighters use the same detailed model with their own colours and wound materials. The app includes the model. You can play without installing Blender or adding any files.

## Choose a starting point

| Blender file | Use it for |
| --- | --- |
| **Duelist.blend** | Edit the finished in-game model, including its sculpted head, swept hair, doublet, gloves and boots. |
| **Fighter HD.blend** | Sculpt your own fighter on a denser version of the original shape. |
| **Fighter.blend** | Check the original proportions, overlaps and pivots. The original triangle pairs form editable quads. |

Save your work under a new name. The three files share object names and origins. The dressed figure has a separate UV layout for its additional detail.

## Try just the head

1. Open **Duelist.blend** and select `head` in the Outliner. Press **Tab** for Edit Mode. Make a small change to the nose. Leave the object transforms locked.
2. Return to Object Mode with only `head` selected. Choose **File → Export → glTF 2.0**.
3. Choose **glTF Binary (.glb)** and enable **Selected Objects**. Leave **+Y Up** on and export normals, UVs and materials. Enable **Apply Modifiers** if you added a modifier. Leave compression off.
4. Export to `Models/opponent.glb` beside **Misura.app**. Quit and reopen the app. The opponent will have the new head and keep the bundled hair, body and clothes. Use `Models/player.glb` for your own fighter.
5. Each GLB holds all the replacements for one fighter. Select all the objects you changed together before exporting again. Move a GLB out of the folder and restart to restore the bundled fighter.

## Fit and materials

- **Keep the shape close.** Edit vertices in metres. Preserve the joint overlaps and the open ends where the torso sections meet. The linen sits only 4.5–6.5 mm above the reference rings. Keep details near bandages and the sword grip especially shallow.
- **Keep the parts separate.** Each fighter has 29 rigid segments. The `_r` and `_l` suffixes refer to the fighter’s right and left. Each group of four fingers bends in two sections. The thumb has its own two sections. Eyes, brows, beard and nose belong to `head`. Keep `hair` and `belt` separate so cuts can open them. Leave objects unparented. No armature, shape keys or animation are needed.
- **Paint the surface.** Use Principled BSDF **Base Color** or connect an Image Texture directly to it. The game also reads constant roughness and metallic values. Unchanged template colours follow the fighter’s palette. Make a shared material single-user first to change just one object. Bake procedural colours to an image. The game uses its own opaque wound shader.
- **Check it in motion.** Try a guard, lunge, first-person view and first-blood match. Rigid joints still show seams. The simulation keeps its original hit shapes, so new bulk can make contact or a wound look misplaced. The loader checks origins within 0.5 mm and the six sides of the bounding box within about 1 cm. It cannot check every fold. Unrecognised and duplicate names are ignored. If an object fails the fit check, its original procedural shell appears.

## Build and verify

In the source worktree, run `tools/app.sh` to build the local Mac app and simulation. The build copies the raw `game/art/fighters/duelist.glb` into the app. The adjacent `.gdignore` prevents a second import as a Godot scene. When running from source, place the optional `Models/` folder beside `game/`.

Run `tools/fighter.sh` to regenerate all three Blender files, the dressed GLB and test fixtures in a fresh folder under `build/`. Set `GODOT` and `BLENDER` to executable paths if needed. A warning about a deliberately misplaced head is expected. The script leaves the checked-in asset untouched. To ship a new version, replace `game/art/fighters/duelist.glb` with the generated `duelist.glb` and rebuild.

The generator fits the clothing to the original shells and checks vertex distances against their triangles. At the hairline it uses the nearer of hair and scalp. This is a sampled check. The loaded game only checks the pivots and bounds.

Run these commands from the source worktree with Godot on your path.

```sh
godot --headless --path game --script "$PWD/tests/duelist.gd"
godot --headless --path game -- --qa hands "$PWD/build"
godot --headless --path game -- --qa hands "$PWD/build" --classic-fighters
```

For a visual comparison, launch the app with `open -n "Misura.app" --args -- --classic-fighters` from its folder. This skips the bundled model and all overrides for that launch.
