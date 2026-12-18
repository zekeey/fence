# Misura 0.6.0 handoff

[Play and build](../README.md) covers controls, export and installation. The Git bundle contains the full source on `main`, tagged `v0.6.0-alpha.1`. The [design brief](BRIEF.md) describes the intended duel and the [validation report](VALIDATION.md) lists results and limits.

## Watch the example

Choose **Watch example** on a fresh profile. The [recording](../game/training/exchange.misura) uses two Rival controllers and seed 34252. The [event log](checks/trace.txt) has every tick at 240 Hz.

| Tick | Elapsed | Look for |
| ---: | ---: | --- |
| 1468 | 6.12 s | Matteo runs Luca through the right arm. |
| 1626 | 6.78 s | The blade comes out and leaves a hole right through. |
| 1826 | 7.61 s | Luca gives Matteo a vital chest wound. Matteo fights on for 15 seconds. |
| 3281–3290 | 13.7 s | Both are run through the body within ten ticks. |
| 4222 | 17.59 s | Matteo's leg gives way. He keeps the sword up from the ground. |
| 5370 | 22.38 s | He is back on his feet. |
| 5476 | 22.82 s | Blood loss ends the duel. |

![A blade through the upper arm](visual/wound-through.png)
![Weakened limbs, with the loss of colour](visual/wound-weakened.png)

## What changed

- **Heavier swords.** 2.1 kg, up from 1.25 kg, with stronger damping. While a blade is touched or caught, its aim can run only a few centimetres ahead of it. Separating contacts keep no rebound speed. See `BodyState::prepare`, `integrate` and `Patch::settle`.
- **Entry.** `Patch::mark` lets a point in when it closes along the blade at 0.55 m/s or more and meets the surface steeply enough. The pair stops colliding at once. Sideways, slow, shallow and edge contacts stay solid.
- **Passage.** `Channel` grips across the blade and drags along it, more on the way out. It only removes relative motion. One blade can hold four regions.
- **Wounds.** `native/rules/wounds.hpp` sets the loss and wear. `wither` drains strength towards the limit and spreads part of it to the neighbours. No single hit can take the last point of vitality.
- **Balance.** A hit sets `shaken` and `lurch`. Muscles stay on and the feet follow the body.
- **Getting clear.** A steady pull loosens the blade over time. A blade left for 2.5 s is pulled automatically, and a fighter who is pulling shoves the other off.
- **Holes.** `game/art/body.gdshader` removes the channel from every part it crosses.

## Next

The user wants fighters to get up like people do: roll to the front or side, push up on a hand or elbow, bring a knee under, plant the other foot, then rise and step. Use target poses for the existing muscles, and move on only once the hand, knee or foot carries load. At present a fallen figure rises evenly through its legs at about 0.3 m/s.

Recordings use input format 1, tuning profile 10 and `last-match-v10.misura`. Older versions remain as Git tags.
