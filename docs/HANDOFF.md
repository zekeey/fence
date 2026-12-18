# Misura 0.6.1 handoff

[Play and build](../README.md) covers controls, export and installation. The Git bundle contains the full source on `main`, tagged `v0.6.1-alpha.1`. The [design brief](BRIEF.md) describes the intended duel and the [validation report](VALIDATION.md) lists results and limits.

## Watch the example

Choose **Watch example** on a fresh profile. The [recording](../game/training/exchange.misura) uses two Rival controllers and seed 34113. The [event log](checks/trace.txt) has every tick at 240 Hz.

| Tick | Elapsed | Look for |
| ---: | ---: | --- |
| 2254 | 9.39 s | Matteo cuts Luca's sword arm. |
| 2411 | 10.05 s | He runs the same arm through. |
| 2531 | 10.55 s | The blade comes out. The slit closes over the next 0.3 s. |
| 2654 | 11.06 s | A vital torso wound, 30 cm deep. Luca fights on for 14 seconds. |
| 3290 | 13.71 s | Luca goes down, then is back on his feet at 3663. |
| 4198 | 17.49 s | Weakened, he still runs Matteo's leg through. |
| 6062 | 25.26 s | Blood loss ends the duel. |

![A blade through the upper arm](visual/wound-through.png)
![Weakened limbs, with the loss of colour](visual/wound-weakened.png)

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

## Next, 0.7

Agreed with the user. Add these on top of the present system.

- **Organs** as simple shapes in the chest and head frames, tested against the stored passage. Heart: collapse within seconds. Lungs: stamina and breath fail. Stomach, liver and kidneys: doubled over, slow death from bleeding. Throat and major arteries: very fast loss.
- **Spine:** everything below the hit stops working. A blade through the brain or the upper spine drops the fighter on the spot. This is the only exception to the rule that nobody dies instantly.
- **Bones** that stop or turn a blade.
- **Getting up like a person.** Roll to the front or side, push up on a hand or elbow, bring a knee under, plant the other foot, then rise and step. Use target poses for the existing muscles, and move on only once the hand, knee or foot carries load. Organ and limb wounds should decide how hard each stage is. At present a fallen figure rises evenly through its legs at about 0.3 m/s.

Recordings use input format 1, tuning profile 11 and `last-match-v11.misura`. Older versions remain as Git tags.
