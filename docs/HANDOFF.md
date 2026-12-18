# Misura 0.11.0 handoff

[Play and build](../README.md) covers controls, export and installation. The Git bundle contains the full source on `main`, tagged `v0.11.0-alpha.1`. The [design brief](BRIEF.md) describes the intended duel and the [validation report](VALIDATION.md) lists results and limits.

## Watch the example

Choose **Watch example** on a fresh profile. The [recording](../game/training/exchange.misura) uses two Rival controllers and seed 34101. The [event log](checks/trace.txt) has every tick at 240 Hz.

| Tick | Elapsed | Look for |
| ---: | ---: | --- |
| 1912 | 7.97 s | Luca runs Matteo through the heart. Matteo sinks to his knees. |
| 2048 | 8.53 s | Luca puts his second hand to the sword. |
| 2133 | 8.89 s | Matteo breaks free. Luca is thrown and loses his sword. |
| 2296 | 9.57 s | Matteo cuts the arm of the man on the ground. |
| 2645 | 11.02 s | Luca has his sword again. |
| 2647 | 11.03 s | A chop leaves a wedge in his chest and opens the left lung. |
| 3466 | 14.44 s | Matteo runs him through the belly. |
| 5025 | 20.94 s | Blood loss ends the duel. |

The pictures below are from 0.6.1. Wounds look the same.

![A blade through the upper arm](visual/wound-through.png)
![Weakened limbs, with the loss of colour](visual/wound-weakened.png)

## What changed in 0.11.0

The user wanted the scimitar gone, a rapier that lives on thrusts and ripostes and bends like tempered steel, a slow one-handed greatsword for cutting through bodies, a longsword that cuts harder and leaves a wedge, and swords that stay put in a body instead of swivelling.

- **Weapons.** `armoury` in `arms.hpp` has three rows. `Settings::arms` has two bits per player, so recordings from 0.10 need 0.10.0.
- **Jammed swords.** `Channel` used to resist sideways speed only, so a blade crept round: up to 140 degrees as a body fell. `settle` now remembers the line the blade lies on in the frame of the body, and `seated` holds it there against the body as one solid piece (`Hold`). Past `seat_edge` or `seat_flat` newtons the line itself moves. `separation` then records a `Gash` and adds bleeding.
- **Chops.** A `Slice` has a `core`, the part of the link the blade may not enter. `-1` lets it through. The longsword gets a core in the trunk and skull, and only one part per swing (`Fighter::parted`). `cleaves` lifts that.
- **Wedges.** `Gash` with `wedge` set keeps the deepest place, the blade and the way out. `body.gdshader` removes the wedge and `parted.gd` draws its two faces.
- **The spring.** `BodyState::spring`. The hilt is stiff and the point stands off its line by a force: 60 N/m across the flat, 380 on edge, stiffer the further it goes. Collisions use the straight line from pommel to point. The drawn blade curves to within a few centimetres of it.
- **Riposte.** In `step_with`, a new crossing during an attack sets `Fighter::parried` if the blade was moved to meet it. `start` turns the next thrust into an answer.
- **Opponents.** The rapier answers a parry, the greatsword winds up and cuts, the others step in behind a spent greatsword.
- **Balance.** Over 200 duels a pair: longsword 93 against the rapier and 88 against the greatsword, rapier 121 against the greatsword.

![A rapier under a greatsword: before, at the deepest bend, and after](visual/rapier-bend.jpg)

## What changed in 0.10.0

The user wants to slice a fighter cleanly, with the scimitar only, and found that the blade seemed to turn with the mouse.

- **Going through.** `Weapon::slice` is the slowest swing that does it, 0 for never. In `Patch::mark` a fast swing with the edge in front starts a `Slice` in place of a contact. `follow` in `world.hpp` watches the blade each substep. Once its line has crossed the middle of the link, or half the radius of a limb, the link is in two. Otherwise it was a deep cut.
- **Coming apart.** `native/rules/sever.hpp`. `locate` turns a link and a distance into a part, `sever` takes it off. `Fighter::lost` keeps the level and the length of each stump. `remains` in `body.hpp` is the joint set for a body that has lost something. A whole body never runs it.
- **Pieces.** `native/physics/pieces.hpp`. A few points with their own joints, floor and wall. They do not touch the fighters or each other.
- **Drawing.** `game/view/parted.gd` ends each mesh with a plane and draws the piece with copies ended from the other side. It reads only the displayed tick.
- **Edge.** The sabre used to turn its edge towards the last wind-up. Now it stays down and forward while the hand aims, and only a stroke turns it.
- **Picking up a sword.** `native/rules/fetch.hpp`, with opponents doing the same. `Dynamics::closing` draws the grip into the palm. This is the only change for two longswords.
![Reaching for the sword with the hand that is left](visual/sword-on-the-ground.jpg)

- **Profile 15.** Recordings from 0.9 need 0.9.0. The last duel is kept under a new name.
- **Balance.** `slice` in `arms.hpp` is the number to change. At 2.5 m/s the scimitar won 85 of 100 duels against the longsword, at 5.5 it won 57. It is 4.2.

## What changed in 0.9.0

The user had a duel where an opponent dropped to his knees, his sword arm failed and he walked the blade in with both hands. He wants that as something players choose, and injuries that change how a body behaves.

- **The drive.** `native/rules/clinch.hpp`. `clinch` decides each tick whether the moment is there, closes the second hand, and sets `commit` from Advance. `counter` answers a shove or a twist with equal and opposite pushes. The constants are together in `profile.hpp`.
- **Both hands.** `Dynamics::paired` adds a second grip constraint. If the sword arm has failed, the other hand takes over there and then.
- **Kneeling.** `Dynamics::kneel`. A sunk figure buckles over planted feet, folds its shins and stays up until `vigor` drops under about .15.
- **Injury poses.** `ail` eases in how each group of organs hurts. `targets` turns that into a lean, a side, a hanging head, breathing, coughing and a free hand on the wound. `walk` shortens the steps.
- **Second wind.** `Vitals::surge` and `clot`. Bleeding flows at 40% while it lasts.
- **Opponents** use both sides of it. Better ones take the chance more often and read it more truly.
- A spine limit in `targets` keeps stacked leans from asking for an impossible pose.

## What changed in 0.8.0

The user asked for a one-handed scimitar that cuts sharp, hard and fast.

- **Weapons.** `native/combat/arms.hpp` is the table. `Settings::arms` has one bit per player. The grip and guard sit at the same share of every blade, so the solver only needs the length. The longsword is bit for bit what it was, and recordings from 0.7 still open.
- **Edge.** `Fighter::edge` turns the sabre so that its edge faces the way back during a wind-up and leads in the stroke. `Patch::mark` grades a cut by how well it leads.
- **Deep cuts.** `slash` in `wounds.hpp` follows a hard cut inwards and hurts the organs it meets.
- **Opponent.** With a sabre it plays closer, winds up, steps in with the cut and follows with a backhand.
- **Drawn blade.** The solver uses a straight line from grip to point. The drawn edge bellies up to 5 cm past it, so it can sink slightly into what it touches.

## What changed in 0.7.2

The user likes the deliberate controls but found the aim slightly jittery. The aim followed every raw pixel from the trackpad. `settle` in `game/strike.gd` now ignores movement under 1.5 pixels and smooths the rest in two stages, less as the finger speeds up. `TREMOR`, `STEADY` and `QUICK` tune it. Only input and drawing changed.

## What changed in 0.7.1

The user plays on a trackpad and found accurate swings very hard. In the classic scheme a slide of .30 aim in 120 ms always fires a swipe.

- **Deliberate controls.** `game/strike.gd` keeps an aim and a drag, and sends ordinary commands. Fine steering stays held, and a cut is one flick between releasing and pressing it. The simulation, tuning profile and replay format are unchanged.
- **Preview.** `native/combat/forecast.hpp` sweeps the arm's own target pose over a copy of the fighter. Session command `P` returns it. `plan` in `interface.gd` draws it.
- **Input.** A reset now always takes effect before anything sent after it.
- **Waiting for feedback.** Aim gain, drag length and wind-up speed are constants at the top of `strike.gd`.

## What changed in 0.7.0

- **Organs.** `native/combat/organs.hpp` holds 19 ellipsoids and tubes in a table: centre, half size, the length of cut that ruins the part, loss per second and pain. `Anatomy` places them on the live skeleton. `Anatomy::cut` intersects the middle and both edges of the blade exactly. They never collide and are never drawn.
- **Cost.** Checked once a tick, only for a blade inside the torso, neck or head. 0.34 microseconds on the Linux VM, against 12.7 for a whole tick.
- **Harm.** `reach` in `wounds.hpp` counts only new length of cut. 35% of the loss starts at once and the rest when the blade comes out.
- **Failing.** `ail` turns harm into blood flow, breath, pain and one number, `vigor`. Below .42 the figure sinks and struggles on the floor. Above .56 it can rise, more slowly the weaker it is. Below .10 it passes out and drops the sword. Damaged lungs also cap the stamina.
- **Spine.** A cut chest cord takes the legs, and a cut neck cord takes the arms as well. The brain and upper spine drop the figure at once.
- **Lost swords.** A blade whose owner has lost it is drawn out by the fighter it is stuck in. See the end of `Channel::solve`.
- **Grading.** `Injury::Critical` and `core_sensor` are gone. A thrust is `Point` until it reaches something.

## What changed in 0.6.2

The user saw the sword turn around the hand and lose its angle after a spin. Three causes, all in `native/physics/body.hpp`.

- **Turning about its own length.** Nothing held the edge. `hold_edge` now turns the guard back to where the palm holds it, at no more than 26 rad/s, weaker with a weak grip. It sets the turning speed from the last substep and never adds to a spin.
- **Folding at the wrist.** Only the aim had a limit, not the sword. `joints` now keeps the angle between forearm and blade under 70 degrees (`tune.wrist`). It eases back at 1.5 m/s when a contact has forced it past, and is left out of the final polish so it cannot throw the body.
- **Cutting through the hand.** When the aim jumped, the target went in a straight line through the grip. `prepare` now swings it through an arc.

A dropped or limp sword is still free. `grip()` in `tests/dynamics.cpp` covers swirls and hard flicks.

## What changed in 0.6.1

- **Only attacks wound.** `Patch::mark` needs an outgoing thrust or lunge, or someone running onto the point at 3.4 m/s or more. Cuts are judged by the motion of the arm, without footwork. Before this, walking into a still fighter wounded them in 164 of 180 trials.
- **Slim blade.** The collision radius fell from 14 to 7 mm. The drawn blade is flat, 33 mm wide at the guard, and tapers to a point. The edge is held 25 degrees off vertical.
- **Resistance.** `Channel::prepare` applies 340 N over the first 22 mm, then a force that grows with the length inside. Going back over an open channel is easier.
- **Wounds.** `Impact::flat` records the direction of the edge. The shader cuts an ellipse of 21 by 3 mm once the blade is out, and cuts are thin gashes along the motion.
- **Distance.** Walking slows inside about 2 m. Lunges do not. The AI now counter-attacks when it is crowded.

## What changed in 0.6.0

- **Heavier swords.** 2.1 kg, up from 1.25 kg, with stronger damping. While a blade is touched or caught, its aim can run only a few centimetres ahead of it. Separating contacts keep no rebound speed. See `BodyState::prepare`, `integrate` and `Patch::settle`.
- **Entry.** `Patch::mark` lets a point in when it closes along the blade at 0.55 m/s or more and meets the surface steeply enough. The pair stops colliding at once. Sideways, slow, shallow and edge contacts stay solid.
- **Passage.** `Channel` grips across the blade and drags along it, more on the way out. It only removes relative motion. One blade can hold four regions.
- **Wounds.** `native/rules/wounds.hpp` sets the loss and wear. `wither` drains strength towards the limit and spreads part of it to the neighbours. No single hit can take the last point of vitality.
- **Balance.** A hit sets `shaken` and `lurch`. Muscles stay on and the feet follow the body.
- **Getting clear.** A steady pull loosens the blade over time. A blade left for 2.5 s is pulled automatically, and a fighter who is pulling shoves the other off.
- **Holes.** `game/art/body.gdshader` removes the channel from every part it crosses.

## Next

Agreed with the user, in this order unless he says otherwise.

- **A wider skill gap.** Master beats Apprentice in 115 of 200 duels and Rival in 98. The aim is about nine in ten against the Apprentice.
- **Bones** that stop or turn a blade.
- **Getting up like a person.** Kneeling exists now, so start from there. Roll to the front or side, push up on a hand or elbow, bring a knee under, plant the other foot, then rise and step. Use target poses for the existing muscles, and move on only once the hand, knee or foot carries load. `vigor` and limb strength should decide how hard each stage is. At present a fallen figure rises evenly through its legs at about 0.3 m/s.

Recordings use input format 1, tuning profile 14 and `last-match-v14.misura`. Older versions remain as Git tags.
