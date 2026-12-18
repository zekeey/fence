# Misura 0.9.0 design

Two plain, articulated figures share a courtyard. The player should be able to watch a contact at quarter speed, see where the force went, and understand why a fighter held their balance or fell.

## One continuous duel

Each fighter starts a standard duel with 100 vitality. A contact can be a light touch, an interruption of balance or a damaging hit. A surviving fighter remains in play, including while down. Damage, limb condition, stamina, blood loss, position and momentum all carry through recovery. The player can still move while the opponent gets up.

Only death ends the duel. Vitality can reach zero through impact or ongoing blood loss. If both fighters die together, the result is a draw. Once the result is decided, the simulation continues for another 3.5 seconds so the bodies and loose equipment can settle. Starting over requires an explicit choice.

## Moments

Nothing is a canned animation. A moment opens when the bodies are really in that position. The player chooses to enter it, target poses ask the ordinary muscles for a shape, and the other fighter can answer. No dice. Skill makes the opening, and the weaker player always has an answer that can work, for a while.

## Consequences

A scratch, a cut, a thrust through a limb and one that reaches an organ should all feel different. Use the contact actually solved in motion. A blade goes in only point first, along its own length, and then meets resistance at the skin, gives way and drags more the deeper it goes. Only an attack can wound. It should be possible to put a hole through an arm without killing anyone.

Only the brain and the upper spine drop anyone on the spot. Any other fatal wound starts a heavy loss, and the fighter weakens until it wins. Strength leaves a wounded limb gradually and some of it leaves the parts around it. Resist the withdrawal, and open the wound once when the blade is out. Show each wound on the figure and preserve it when stepping backward or taking over a replay.

A blow makes a fighter stumble. The feet try to catch the body and the arms keep working, even in a fall.

## Movement and contact

Use a fixed simulation tick and one physical model for both players. Input and AI request motion. Gravity, mass, muscle forces, contact, joint limits and traction determine the positions displayed. Preserve the figures’ momentum when control weakens. Let the feet find support before the torso rises. When a fighter dies, remove muscle power and release the grip. The final pose should depend on the motion and contacts at the time.

Attacks should read as weight being moved. Slow the arm and the lunge without slowing the clock, walking or gravity. A direction change should take part of a step. Carry velocity through braking and a reversal. Drive the body through the load on each sole and let a free foot swing over obstacles. Give the knees room to flex under pressure. Stand up only after the soles have taken weight for several ticks.

Keep the hands, feet and held objects visible in the side view. Use the same solved joints in the other cameras. As a player falls, pull the close cameras back to show the body and hands. Give sustained contact friction and let later body contact register even when the two held objects are still touching. Prevent repeated damage from a single resting contact.

## Learn by doing

Use plain teal and ochre figures so the player can read the joints. Show vitality, stamina, blood loss and recovery state. Practice lets the player turn muscle power off and on, slow down time, step one tick and inspect a fall from another angle. The last two lessons should show the difference between landing a hit and finishing a duel.

## Acceptance

Verify both player slots. Include a full example with a knockdown, recovery, further hits and a death. Verify that seeking and replaying the same commands reproduce the change of balance and final fall. Run pressure tests and measure residual overlap. See [the validation notes](VALIDATION.md) for results and limitations.

The original LINEA Duel brief is preserved in the Git bundle at `v0.3.1-alpha.1:docs/BRIEF.md`.
