# Misura 0.5.1 design

Two plain, articulated figures share a courtyard. The player should be able to watch a contact at quarter speed, see where the force went, and understand why a fighter held their balance or fell.

## One continuous duel

Each fighter starts a standard duel with 100 vitality. A contact can be a light touch, an interruption of balance or a damaging hit. A surviving fighter remains in play, including while down. Damage, limb condition, stamina, blood loss, position and momentum all carry through recovery. The player can still move while the opponent gets up.

Only death ends the duel. Vitality can reach zero through impact or ongoing blood loss. If both fighters die together, the result is a draw. Once the result is decided, the simulation continues for another 3.5 seconds so the bodies and loose equipment can settle. Starting over requires an explicit choice.

## Consequences

A light touch, a scratch, a damaging impact and a critical event should feel distinct. Use the contact actually solved in motion. An ordinary scratch can never finish a duel or cause new blood loss. An active tip touching a critical sensor can finish the duel even on a glancing contact. The sensors are gameplay abstractions on the figure.

Track immediate vitality loss, local limb condition and continuing loss separately. For a lodged point, keep a reduced rate until verified separation. Resist the withdrawal without ever pulling separated figures back together. A deliberate pull or a step back should clear it sooner than waiting. A release changes the rate only once. Preserve any previous loss. An impaired arm should change the grip or leave the player empty-handed. Leg impairment should reduce mobility or leave the figure unable to stand. Show each event in the HUD and preserve it when stepping backward or taking over a replay.

## Movement and contact

Use a fixed simulation tick and one physical model for both players. Input and AI request motion. Gravity, mass, muscle forces, contact, joint limits and traction determine the positions displayed. Preserve the figures’ momentum when control weakens. Let the feet find support before the torso rises. When a fighter dies, remove muscle power and release the grip. The final pose should depend on the motion and contacts at the time.

Attacks should read as weight being moved. Slow the arm and the lunge without slowing the clock, walking or gravity. A direction change should take part of a step. Carry velocity through braking and a reversal. Drive the body through the load on each sole and let a free foot swing over obstacles. Give the knees room to flex under pressure. Stand up only after the soles have taken weight for several ticks.

Keep the hands, feet and held objects visible in the side view. Use the same solved joints in the other cameras. As a player falls, pull the close cameras back to show the body and hands. Give sustained contact friction and let later body contact register even when the two held objects are still touching. Prevent repeated damage from a single resting contact.

## Learn by doing

Use plain teal and ochre figures so the player can read the joints. Show vitality, stamina, blood loss and recovery state. Practice lets the player turn muscle power off and on, slow down time, step one tick and inspect a fall from another angle. The last two lessons should show the difference between landing a hit and finishing a duel.

## Acceptance

Verify both player slots. Include a full example with a knockdown, recovery, further hits and a death. Verify that seeking and replaying the same commands reproduce the change of balance and final fall. Run pressure tests and measure residual overlap. See [the validation notes](VALIDATION.md) for results and limitations.

The original LINEA Duel brief is preserved in the Git bundle at `v0.3.1-alpha.1:docs/BRIEF.md`.
