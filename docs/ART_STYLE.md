# How the game looks, and what it may cost

Every object in Misura follows these rules, and `tools/art.sh` checks them. It builds the real game without a window, counts what is drawn, and fails with a named reason if anything breaks a rule. It runs on every pull request, and `tools/app.sh` runs it before it packs the app.

The numbers and lists live in one file, [`game/art/style.gd`](../game/art/style.gd). Change them there, and the check follows.

## Budgets

Counted as drawn. The ink line is a second drawing of the same mesh, so an inked object costs twice its own triangles.

| Kind | What it is | Triangles | Meshes drawn | Ink line |
| --- | --- | --- | --- | --- |
| `fighter` | a man and what he wears | 16,000 | 44 | yes |
| `weapon` | a sword | 8,000 | 12 | yes |
| `prop` | one thing that stands about | 1,500 | 4 | no |
| `place` | everything built round the fight | 48,000 | 45 | no |
| `dressing` | linen on one man's wounds | 3,000 | 20 | no |
| `innards` | organs, drawn only when he is laid open | 14,000 | 50 | yes |
| `effect` | blood, sparks, dust, at their most | 35,000 | 2 | no |
| a whole duel | two men, two swords, the court | 100,000 | 160 | |

## The look: an inked drawing, in the round

1. **One light.** Light falls in three soft steps: full, half and shade. Every lit shader includes `art/style.gdshaderinc`, which holds those steps. Changing them there changes the whole game.
2. **Ink round the fighters and their swords, and nothing else.** So they stand out from the court.
3. **Colours of old cloth, stone and leather.** Brightness (HSV value) between .06 and .90, saturation times value at most .45. The court is brightly lit, so what should look white has a value of about .65.
4. **Marks, not photographs.** Embroidery, seams and folds are a drawn picture of at most 1024 px. It holds no colours: red is silver thread, green is ink, blue is the shade of a fold. The colours come from the model's dyes.
5. **Materials only from `style.gd`:** `plain`, `metal`, `made` and `ink`. No other file makes one.

The check covers the shaders, ink, colours, picture list and size, and materials. Whether a thing looks good still needs a person.

## Adding an object

1. Make it with the materials from `art/style.gd`.
2. Say what it is where you build it: `Style.declare(self,"prop","barrel")`.
3. If it is to have the ink line (fighters and weapons), add `Style.ink(mesh)` beside each mesh.
4. A new shader or picture goes into the list in `style.gd`.
5. If it is not in an ordinary duel, show it in `run()` in `art/check.gd`. The check fails for a script that declares something it never saw.
6. Run `tools/art.sh`.

## The caped duellist

![The duellist from the front and the back](visual/duellist.png)

| File | What it holds |
| --- | --- |
| `game/view/duellist.gd` | the model: measures, cut, and `DRESS`, the colours of each fighter |
| `game/art/duellist.svg` | the marks on it, editable in any vector program |
| `game/view/tailor.gd` | tools for making skinned tubes, panels, plates and buckles, for any later model |
| `game/view/cape.gd` | how the cape hangs and swings |
| `game/view/figure.gd` | the body that moves it, and its wounds |

It is held by the same 29 body parts as the simulation, so movement, wounds, organs and linen work as before. It is 7,300 triangles, 14,600 with the ink. The figure before it had no ink line and about 25,900 with the organs, 12,300 without.

To make another costume, write a file like `duellist.gd` with the same functions and set `model` in `figure.gd`.

Known: no blade cuts the hanging part of the cape, and no blood soaks into it. The part over chest and shoulder does take both.

## Frames a second

Measure with `--qa shown FOLDER`: it keeps its window on top, for a window that is covered is not drawn at all and seems to be quick. `--qa fps FOLDER` says what each thing costs.

The caped duellist first hung on the engine's `Skeleton3D`. On a Mac (OpenGL over Metal) that alone cost more than the rest of the picture: 40 meshes a man, each written out anew every frame. 70 pictures a second in a window and 57 on the whole screen, against 120 without him.
He is now bent as he is drawn, in `art/carried.gdshaderinc`, by the same bones: 120 of 120. Use that for any other costume that is one skin; do not use `Skeleton3D`.

The duel goes in 240 ticks a second, and a screen shows other moments than those. What is drawn stands between the last two ticks (`at` in `bridge/session.hpp`), so that movement is even, and in the slow finish too. If a machine still cannot keep up, the scene is drawn a little coarser (`keep_up` in `game/main.gd`).

