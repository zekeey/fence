# LINEA Duel · Build from scratch for macOS

Build and deliver a complete, playable 3D duelling game. Start in an empty project. This brief is the entire design reference. Leave previous projects untouched. Do not open, port, patch, trace or reuse their game code, assets, UI, rigs, animation, tests, recorded inputs, tuning or builds. Create every game-specific element anew. Standard engine tools, SDKs and libraries are fine. Document versions and licences.

**The first milestone is two plain figures, two solid swords and one compelling exchange.** Keep that scene playable throughout development. Continue through the full offline game, testing and packaging. After each milestone, record the project path, launch command, checks and next task in a short handoff.

## The exchange I want to play

My character walks deliberately. My sword reacts to the smallest mouse movement. The other player approaches. Our blades meet with one crisp sound and settle into a moving X. Holding left click, I make a small correction while stepping sideways. I can see the crossing point slide. I release left click and flick too early. The other sword is still there, so my swipe stops.

I scroll back. My opponent can see the draw start. I could spend the stamina to finish it, or let it expire and live with the cost. They move to cover the threat. Neither of us gets a free attack. In the next exchange, a perfectly ordinary swipe wins because the path is clear. Watching the replay, I can point to the movement that decided it.

Keep the controls simple and the skill ceiling high. Reward reading movement, controlling real contact and choosing when to commit. Remove random critical hits, aim correction, automatic defence, comeback bonuses and input-reading opponents. A beginner should learn to block a predictable attack quickly. An experienced player should win consistently through better decisions.

## Official · First Blood

Make Official the default mode. The first player to **three nonfatal round wins** wins on points. Allow other targets in setup. **Death ends the entire match immediately, regardless of the score.** Never award a round for a death. There is no post-death reset, countdown or next round.

Give each player 100 vitality for the match and 100 stamina per round. Carry remaining vitality between rounds. Reset position, stamina, attack state and input history at each new round. Require fresh input. Display round wins and remaining vitality separately. In Official, low vitality imposes no handling penalty and there is no passive bleeding. Keep persistent movement impairments in Continuous Duel.

Process contacts in time order. At the earliest qualifying instant, collect all simultaneous outcomes within a documented, narrow time tolerance. Compute changes for both players from the same pre-impact state. Apply the first matching rule below. Never let a later contact overturn a completed decision.

| At that instant | Result |
| --- | --- |
| Both players die | End the match in a draw. Award no round. |
| Exactly one player dies, including on simultaneous hits | The survivor wins the match. Award no round. |
| Both draw blood and survive | Call a double. Keep the pre-contact vitality and score. Replay the round. |
| One player draws blood without killing | Commit the vitality loss. Award that player one round. End the match at the target score, otherwise reset for the next round. |
| Only a clash, harmless brush, stationary touch or fully stopped contact occurs | Keep playing. |

**Example.** The score is 2–1. The leader has 40 vitality left after an earlier 60-point hit. A confirmed 40-point hit by the trailing player ends the match at 2–1 in the trailing player’s favour. Show “Match won” with the survivor’s name and the finish reason. The scoreboard must never infer the winner from points alone.

Record the timestamp, resolved pose, motion, surface and local contact coordinates at each impact. Use the same record for the reaction, visible mark, sound, scoring and replay. Blood is a simulation event even with effects off. Only qualifying motion of the resolved surface can score. Solver corrections, cursor speed alone and attack labels contribute zero. One motion can score at most once. A short clean swipe can win a round just as decisively as a committed attack.

## Default controls

Treat these as a coherent starting layout. Make every action rebindable. Update the tutorial and prompts from the active bindings. Give trackpad and non-wheel players equivalent discrete inputs.

| Input | In-game action |
| --- | --- |
| Move mouse | Steer continuously in two axes. Small movements adjust position. Vertical motion changes height. Stay where I leave the cursor within reach. |
| Fast horizontal flick | Swipe immediately in either direction without clicking. An angled flick carries its drawn slope into a diagonal cut. Pure vertical adjustments stay usable for defence. |
| Hold left click | Switch to fine steering at roughly 40% sensitivity. Slide the X precisely without starting a new swipe. Thrusts and lunges remain available. Release restores normal gain instantly with no pose jump, stored flick or bonus resistance. |
| Wheel up or E | From neutral, start one short thrust. From a prepared state, release one committed thrust. Keep steering live. |
| Wheel down or Q | During a thrust, retract early. From neutral, visibly draw back to prepare a stronger thrust. One gesture can never do both. |
| Right click | Launch a distinct lunge with a bounded forward step and extension. It works from rest. Movement keys shape the step within limits. Holding the button never repeats it. |
| W / S and A / D | Walk forwards, backwards or sideways around the rival. Tap for a small correction. Pressing W during a regular thrust does not silently convert it into a lunge. |

Read timestamped input in order, including a reversal inside a single display frame. Start steering on the first sample. Detect a swipe from horizontal speed, travel and direction consistency in sensitivity-adjusted units. Start with a rolling 35 ms history without waiting for it to fill. Use separate start and rearm thresholds. Reset gesture history on precision changes, focus loss, pause, camera cuts and round transitions. Keep a stable player-relative control frame in every camera.

### Commitment, preparation and stamina

All numbers below are starting values for experiments. Keep them together in one versioned tuning profile. Use the same profile for both players, AI and replay.

| Action | Stamina cost | Maximum vitality loss | Tradeoff |
| --- | ---: | ---: | --- |
| Horizontal or diagonal swipe | 8 | 20 | Fast to start, depends on the actual drawn path. |
| Quick thrust | 10 | 25 | Small commitment and standard reach. |
| Lunge | 24 | 40 | Moves the whole character forward. A miss leaves the player where the step ended. |
| Prepared thrust | 15 to draw, 20 to release | 60 | Up to 15% more reach than a quick thrust, with a visible preparation and a longer return. |

Scale impact deterministically within each cap using the solved contact. Tune qualifying thresholds independently. Full preparation raises the available drive and reachable extension within the rig. Never scale the mesh, enlarge the hitbox, teleport the player or grant priority through contact. A blocked prepared thrust stays blocked. Avoid random deaths. Verify that both a normal points victory and a death victory are achievable through ordinary inputs.

1. From neutral, one wheel-down gesture starts a visible draw if at least 35 stamina is available. Spend 15 immediately and reserve 20. Only unreserved stamina can be spent on pressure. Show the change in the full character pose from the first tick. Opponents must be able to read it at full speed without a HUD warning.
2. From 350 ms until just before 900 ms, one wheel-up gesture spends the reserved 20 and releases the prepared thrust. Earlier release spends 10 of the reserved 20 for an ordinary thrust and frees the other 10. Total cost is 25. At 900 ms, expire the draw before processing new input. Once neutral, the next fresh wheel-up gesture requests an ordinary thrust.
3. Cancelling with another deliberate wheel-down gesture or letting the draw expire returns the unused reservation only. Never fire automatically. Repeated detents cannot extend the timer, build more power or queue another action. Show available and reserved stamina distinctly.
4. All thrusts return automatically after reaching their solved extension. During a thrust, a wheel-down gesture shortens the remaining extension and starts the return. It cannot undo travel, erase an impact or start a draw. Coalesce wheel bursts, reject inertial tails and require deliberate rearming. Apply the same limits to keyboard repeats and every input device.
5. Allow only one committed attack at a time. While drawing, keep steering and collision live but require a release, cancellation or expiry before another attack. Never stack a lunge with a prepared thrust. Require a return to a controllable pose before rearming. Start with a minimum interval of 300 ms between ordinary launches and 550 ms after a lunge or prepared launch. Discard premature attack inputs. Always allow steering and physical interception.
6. Regenerate 18 stamina per second after 600 ms without exertion, up to 100. Pause regeneration during preparation, committed attacks and sustained pressure. Ordinary walking, steering, resting contact and blocking remain available at zero. A denied attack gives brief feedback and cannot fire later by itself. Use identical timing and costs in training.

## Make the X the heart of the game

A bind is sustained, sliding contact between two solid virtual blades. The X should arise naturally from spacing, starting poses and camera framing. No magnets, forced angle, scripted lock, clash quota or reward timer.

Give each player a desired pose and a reachable pose. Use a responsive bounded motor with enough damping to settle quickly. Keep the visible hand attached to the solved pose. Use low-latency steering with a bounded rate of direction change, so a committed miss leaves a readable recovery path. Resist motion through the other surface while preserving motion along it. Carry contacts between steps to suppress chatter. Use low bounce and bounded friction. Discard blocked input displacement so releasing contact never launches a sword. Solve both players’ movement, rotation and steering together.

Build these extra choices from the same controls.

- **Pressure and release.** Continuing to push against a blocked direction spends up to 6 stamina per second in proportion to input above a dead zone. With no available stamina, excess input adds no pressure but the blocking surface stays solid. Relaxing the mouse lets the player maintain light contact for free. A change in pressure moves the X only as far as the other player’s motion permits. Show resistance through the poses and scrape sound. Never trigger an automatic guard break.
- **Short feint.** A player can begin the visible draw, cancel it and steer elsewhere. The initial 15 stamina stays spent. The opponent reads the same opening animation as a genuine preparation. Give the AI no hidden cancellation flag.
- **Checked lunge.** A fresh retreat input (S by default) before the visible foot plant brakes the step and shortens the extension. Keep momentum, spent stamina and any contact already made. After the plant it requests normal retreat. No instant reversal, invulnerability or free follow-up.
- **Manual redirection.** If a swipe meets resistance, continued steering can slide into contact, separate or change direction. The blocked attempt cannot score through the obstruction. A new scoring attempt needs genuine new motion and normal recovery. Contact always remains solid during recovery.

**No riposte mechanic.** Never give a block a special reply state, timing window, queued counter, priority, automatic follow-up or bonus. A stationary sword already in the path should stop a predictable attack. A return after a block uses exactly the same rules as any other attack. Its difficulty comes from the two current poses and velocities. With identical physical states and inputs, who blocked last must have no effect.

Play one crisp sound on impact, a quieter scrape that follows actual sliding and silence on release. Keep camera shake and hit pauses out of live control. In Practice, show small markers for the requested pose and the resolved pose.

## Deliberate movement, quick hands, short matches

Aim for the deliberate walking pace of a tactical game such as Valorant. Keep the arena compact. Starting positions should let both players meet after about one second of walking, outside immediate scoring range. Start around 1.8 game metres per second forward, 1.45 sideways and 1.25 backward. Normalize diagonal input. Start moving on the first tick, reach walking speed in about 180 ms and brake visibly. Prevent instant full-speed direction changes, sprinting, dash loops and faster movement from repeatedly missing lunges.

Keep sword response independent of walking speed. Slower footwork gives the opponent more time to read movement under future latency. Preserve local control responsiveness. Tune for a median of 6–12 seconds of live play per round and 30–60 seconds per match between similarly skilled players. Keep resets under two seconds, with optional replay. These are playtest targets. No forced countdown loss, artificial speed-up or scripted result.

## Treat a single pass-through as a release blocker

Target macOS. Start with a fresh Godot 4 project and a standalone double-precision C++ simulation connected through GDExtension. Keep the simulation runnable without rendering. Pin compatible versions. Switch engines if a measured alternative delivers more reliable collisions while meeting the same responsiveness and Mac packaging requirements. Report the evidence.

1. **One source of truth.** Define the visible solid surfaces and collision geometry together. Give the entire blade finite thickness, including its ends. Cover all solid parts of both swords. Fit the collision shapes tightly enough that a visible near miss stays a miss. Never fix tunnelling by inflating an invisible hitbox.
2. **Continuous motion.** Start at a fixed 240 Hz simulation rate independent of rendering. Check the swept volume of both moving objects over each interval, including rotation around moving pivots, rapid reversals and body movement. A tip ray, a straight chord across an arc, discrete overlap checks or a high tick rate alone are insufficient. Split motion at direction changes. Use conservative advancement with bounds on linear and angular travel or an equivalently verified method.
3. **Resolve contacts in time order.** Advance both players to the earliest time of impact. Resolve coincident constraints together, then recompute the remaining trajectories for that step. A clash can invalidate a predicted later body hit. Re-evaluate any body contact coincident with a blocking surface using the constrained path before scoring. A later clash cannot erase earlier first blood. Handle contact already present at the start of the step, including resting and nearly parallel surfaces.
4. **Fail safely.** Before accepting motion, validate the entire path. If a safe step cannot be established, subdivide. If the budget is exhausted, keep the last verified configuration for the affected motion, discard unsafe displacement and record the case for reproduction. Keep legal motion responsive. No teleporting to the far side, post-crossing correction, repeated freezing or collision exemptions during transitions.
5. **Protect every displayed frame.** Record the solved path with contact times and intermediate poses. Sample that path for live play, slow motion, every camera, hit freeze and replay. Independent smoothing between two safe endpoints can show an impossible crossing. Keep animation, hand changes, camera effects and trails from moving the rendered sword away from the solved geometry. Inspect actual rendered surfaces from a second angle to distinguish a projected X from penetration.

## Tutorial · Learn by playing

Put Tutorial on the first screen. Use the real simulation and current bindings. Let players skip, repeat, slow down, switch sides and retry from just before a mistake. Each lesson begins with one short demonstration, then hands control back. Check the result in the simulation. Merely pressing the named key never passes a lesson.

| Lesson | Player task | What the game explains on a miss |
| --- | --- | --- |
| 1 · Follow the cursor | Trace a slow path, flick both ways and draw a diagonal cut. | Show the recorded path, gesture threshold and whether fine steering was held. Offer calibration. |
| 2 · Catch and hold | Block a predictable approach, keep a moving X for two seconds and separate deliberately. | Show requested and actual positions, first contact and the instant of separation. |
| 3 · Move the X | Repeat the same opening using only footwork, then only fine steering. Keep light contact without draining stamina. | Show how the crossing point moved and when pressure began costing stamina. |
| 4 · Choose the distance | Complete a quick thrust, a short retraction, a lunge and a checked lunge in distinct trials. | Show actual travel, recovery and where the step ended. |
| 5 · Read the draw | Try early release, full preparation and a feint. Then identify and block an opponent’s committed attempt. | Replay the visible cue and itemize what was spent, reserved and returned. |
| 6 · Answer manually | Block, make an independently aimed return and catch the partner’s next attempt. | Replay the sequence without a counter prompt. Show what physically interrupted each movement. |
| 7 · Win the match | Win a round on first blood, then play a short 2–1 scenario where the player behind can still win by death. | Explain precisely why the game awarded a round or ended the match. |

Finish with a short unassisted match. Save progress locally. Keep a separate Practice sandbox with a still partner, repeatable attacks, a moving bind partner and free sparring. Include instant reset, adjustable gap, slow motion, frame advance, optional collision overlays and replay takeover. Keep automated demonstrations out of live play.

## Complete the offline game

- **Opponents.** Build three difficulty levels with distinct pacing and error patterns. Use delayed observations of visible state and the same command limits as the player. Keep raw inputs, hidden preparation state and future poses private. Make the AI seek and contest contact, vary its timing, recognize repeated habits, back off and make believable mistakes. Leave genuine openings playable.
- **Continuous Duel.** Offer a separate optional fight until death, with a draw on simultaneous death. Preserve stamina, blood loss, wounds and the condition of each limb, head and torso throughout. Reflect condition in animation and handling. If the active hand becomes unavailable, transfer the grip when the palms meet without breaking collision. Include a continuous fall, two handling styles, cloth and visible optional protection with mobility costs. Keep equipment equal in Official.
- **Cameras.** Offer over-the-shoulder, side, elevated, wide and two first-person views with correctly handed gloves. Keep both swords readable during close movement. Use procedural arm movement and planted feet. Keep the same proportions, clothing details and damage in every view.
- **Review.** Pause, scrub both ways, orbit, zoom, jump to contacts and inspect earlier rounds. Restore the exact score, vitality, stamina, preparation, grip, contacts and visual effects at each instant. Never show a future wound or retrigger sounds while paused.
- **Menu.** Include setup, controls, tutorial, practice, results, review, rematch and quit. Offer sensitivity, wheel direction, contrast, audio, reduced motion and blood settings. Keep the live HUD minimal. Show preparation timing and detailed motion analysis only in training and review.

## Art direction · A Florentine courtyard after rain

Build **lower-poly models with near-photorealistic lighting, materials and motion**. At normal playing distance, aim for the impression of two real people moving in daylight. In close replay, let the broad planes of a cheek, a folded sleeve or a stone arch reveal the geometry.

Picture the first frame. Morning light reaches one end of a small Renaissance courtyard. The paving is drying in patches. Under the arcade, the edge of the dry stone traces the roofline. An old repair interrupts the limewash. One duellist wears faded indigo over linen. The other wears unbleached wool with dark walnut leather. A line of uneven stitches repairs one cuff. Reserve saturated red for fresh blood. As they meet, two thin reflections make the moving X easy to follow.

### Character, setting and finish

Study real courtyards, period clothing and material samples. Make a small reference sheet and identify the decision each image informs. Build original, editable assets. Avoid the common signs of AI-generated art by checking how every object is made, how it ages and whether it remains coherent in motion.

- **Shape.** Give the two adult characters different facial structure, posture, hairlines and clothing cuts. Keep proportions natural and competitive collision dimensions equal. Spend polygons on profiles, eyelids, fingers, cuffs and bending joints. Use smooth shading on skin and sharper transitions on masonry. Simplify large, flat areas first. Avoid random faceting on faces.
- **Construction.** Follow a seam around a sleeve. Check what each fastening holds and where each strap ends. Place wear where fabric rubs or a hand grips. Remove floating trim and ornament with no clear construction.
- **Surfaces.** Use the same light to test dull linen, a worn leather crease and damp stone. Keep weave and grain at a consistent scale. Correct waxy skin, plastic cloth, repeated stains and fine textures that shimmer in motion.
- **Light and composition.** Use soft daylight reflected from plaster and clear contact shadows. Keep a quiet mid-tone behind the moving X. Check both blades against sleeves, paving and sky. Preserve their edges through material response and framing. Avoid glowing outlines, heavy colour filters, excessive bloom and focus blur.
- **Motion.** Plant the feet, transfer weight visibly and let fabric settle after the body. Show leather creasing across the knuckles. Check for fused fingers, reversed thumbs and detached gloves in both first-person views. Orbit around the hand transfer and inspect the frames between poses.
- **Interface.** Give the title a distinct wordmark and render the menu portrait with the playable character model. Use typeset labels, aligned numbers and a single consistent layout grid across menus, training, the scoreboard and review. Keep the centre clear. Remove pseudo-lettering, decorative crests and glowing panels.

Use the repaired cuff as a continuity check. Track it from the menu portrait to first person, across a moving bind and into a replay close-up. The same seam should wrap the same arm and deform with the wrist. Fix the source model or texture if the detail swims, flips or melts into the glove.

### High-detail gore

Make **Full** the visual target. At playing distance, the player should immediately see where contact occurred. In close replay, the same injury should have convincing depth, colour and wetness as the character moves.

- Anchor each mark to the recorded contact on the deforming surface. Align broken fibres and torn seams with the surrounding cloth. A light first-blood hit can leave a small split and a spreading stain. Severe injuries should show torn fabric over layered wound geometry, irregular edges, recessed tissue and a fine wet highlight.
- Let cloth absorb a spreading stain, leather hold distinct beads and rough paving break the edge of a pool. Moving droplets should leave small secondary marks where they land. Vary shape, opacity and sheen with the material and elapsed time. Keep older stains darker and duller. Avoid identical bursts, red fog, floating decals and screen splashes that conceal play.
- Spend extra geometry only around visible injuries. At distance, blend to a simpler surface treatment with the same outline and placement. Zoom slowly through the transition. Look for gaps at bending joints and flicker where surfaces overlap.
- Reconstruct damage from the event ID, surface coordinates, recorded pose, simulation time and a visual seed. A harmless clash produces no blood. A death from existing blood loss creates no new impact. Rewinding removes later damage. Resuming or revisiting a tick never duplicates a mark.
- In Official, keep clothing damage from scored hits between rounds. End active spray at reset. When a nonfatal double is reset, restore both players and the ground to their pre-contact appearance. Preserve the original moment in Review. In Continuous Duel, wounds continue to evolve throughout the fight. Clear all damage on rematch.
- Offer Full, Reduced and Off in the blood settings. Reduced retains small stains and hides exposed tissue and spray. Off uses a brief neutral contact cue. Keep the score, reactions, collision results and timing identical across settings.

### Iterate until the game holds up in motion

Record a small set of repeatable exchanges in the actual Mac build. Save the inputs, camera positions, ticks and exposure. Reuse them for every comparison so an improved angle cannot hide an unresolved problem. Capture a wide opening, the moving X in light and shade, a first-person hand, first blood, a severe wound in motion, the fall and a close replay orbit. Use unretouched game captures throughout.

1. **Form and movement.** Review plain materials first. Fix proportions, silhouettes, foot sliding, hand placement and the readability of the X.
2. **Material and light.** Compare matched colour and greyscale views. Correct scale, material separation, repetitions, lighting continuity and distracting backgrounds.
3. **Damage and finish.** Compare clean and wounded versions of the same pose. Inspect the sequence at normal speed, quarter speed, frame by frame and in reverse. Check seams, clipping, drifting marks, shimmer and visual obstruction.

For each defect, record the shot and tick, the problem, the change and the evidence that it worked. Recapture that shot and its neighbouring frames. Revisit earlier passes when a change breaks something that already worked. Continue until the checks pass, even if that takes several revisions.

Finish with a fresh unscripted duel from the opposite side. With the HUD hidden and audio muted, a viewer should be able to identify who initiated a movement, when contact began and ended, and who drew first blood. Verify that damage never hides the next movement. Deliver matched before-and-after stills and short unedited clips. If the build cannot be rendered or a defect remains, mark that check incomplete.

## Design modules I can take into another game

Build one working game with replaceable parts. Keep a small composition layer that selects implementations. Use explicit data and dependencies. Avoid global game state, hard-coded scene paths, cross-module UI calls and a generic framework with no working consumer.

| Module | Contract and boundary |
| --- | --- |
| Input adapters | Map mouse, keys, wheel and recorded traces into tick-stamped commands. Store ordered motion samples and button edges. No scores, camera objects or physics decisions. |
| Motion and contact | Accept shapes, poses, motion requests and limits. Return solved paths and ordered contacts. No engine nodes, player names, attack names, stamina or match rules. |
| Combat | Translate commands into motion, track stamina and commitments and classify resolved contacts. Load timings and costs from data. No scoring or UI. |
| Rules | Consume confirmed events and produce condition changes, round transitions and one final match result. Swap Official and Continuous Duel without changing contact code. |
| AI and tutorial | Produce ordinary commands or observe events. Run guided scenarios through a separate training controller. No private combat overrides. |
| Recording and review | Save versioned commands, snapshots, event IDs, tuning version and seed. Restore a tick and resume without depending on the camera or audio system. |
| Presentation | Read solved state and events for rigs, cameras, feedback, HUD and sound. Removing it must leave a playable simulation driven by recorded inputs. |
| Wounds and surface effects | Bind recorded events to the current model through a surface map. Keep material responses, wound meshes, decals and particle budgets replaceable. Swapping the model or disabling gore must leave the combat and rules modules untouched. |

Package each reusable module with a public interface, dependencies, minimal integration example, import instructions and standalone tests. Prove reuse in a **second tiny empty project**. Import the motion and contact module, move two plain shapes into sliding contact and separate them. It must run without LINEA art, combat, menus or match rules. Also swap the scoring module for a simple contact counter and verify identical motion under identical input until the first rules decision. Include each module’s export path in the handoff.

## Ranked multiplayer comes later

Ship this version as single-player against AI. Preserve two independent command sources for tests and future opponents. Defer local versus, network transport, online prediction, matchmaking, accounts, leaderboards and live Elo updates. Do not show pretend ranked matches.

Prepare a headless fixed-step simulation now. Keep wall-clock time, frame rate and device polling outside it. Give commands a player slot, tick, within-tick order and sequence number. Use stable ordering for simultaneous events. Save enough state to restore a moving X mid-draw, including contact history, gesture filters, reservations, recovery, input latches, rules and random seeds. Test save, restore and re-simulation against uninterrupted play. Version state and command formats. Document any platform-dependent divergence.

Use an offline test harness to delay recorded inputs by 0, 40, 80 and 120 ms. Test both fixed delay and bounded jitter. Measure how many recorded blocks still succeed, how far bodies travel during the delay and how often outcomes change. In human playtests, compare how reliably people recognize the preparation. Swap delayed sides. Keep these experiments separate from live controls. They test readability under delay and cannot certify future networking.

Later, an authoritative server should resolve player commands using this same simulation. Only completed ranked human-versus-human matches affect Elo. A win increases rating and a loss decreases it according to the expected result. Use a draw score of 0.5. Feed the rating service one confirmed match ID, participant IDs, rules version, winner or draw and finish reason. Apply each result once. A death victory counts as one match win regardless of the round score. Individual contacts, round wins, abandoned test runs, AI games and training never award Elo.

## Release checks and evidence

Keep the initial plain-figure scene as a regression test. Run all scenarios from both player slots. Preserve failing seeds and input traces. Fix the causes and rerun.

| Test | Pass condition |
| --- | --- |
| Result priority | A nonfatal third point wins on score. A player trailing 1–2 can win by death without earning a round. Test simultaneous lethal, mixed and nonfatal contacts, two distinct impacts in one tick, round resets and one final result per match. |
| Input abuse | Repeated keys, wheel bursts, inertial scrolling, alternating bindings, focus changes and holding buttons cannot stack preparations, duplicate charges, bypass recovery or queue a later attack. Test just before, at and after both preparation thresholds. |
| Moving X | Replay the same opening. Sustain contact while moving for three seconds. Change only the mouse path, then only footwork, then withdraw. Show distinct outcomes, one onset cue per contact and clean release. |
| Manual defence | The same flick or thrust is stopped in a closed path and can score in an open one. A placed intercept stops an identical return after a block. With no fresh attack input, blocking never triggers a reply. |
| Collision stress | Run at least 100,000 seeded motion pairs against an independent high-precision reference. Include moving pivots, mid-blade contacts with clear tips, grazing misses, crossings entirely inside a tick, crowded contacts, reversals, long binds, checked lunges and hand changes. Fail on any missed crossing, false block in verified clear space or visible penetration. |
| Rendering and replay | Replay at 30, 60, 120 and 144 fps with injected stalls. Require identical events and results on the same machine. Inspect between ticks, reverse seeks and a case where naive interpolation would cross. Log worst clearance, solver fallbacks, stalls, input delay and frame times. Compare Full and Off in the busiest close replay and live exchange on the tested Mac. If effects cause stalls, reduce distant detail and particle cost while preserving local wound detail, input timing and the simulation rate. |
| Visual fidelity | Inspect matched shots across all three art passes. Check motion, both first-person hands, contact visibility and a camera orbit during a hand change. Reject visible pose drift, clipping, repeated texture artefacts or a missed clash masked by effects. |
| Gore and replay | Compare identical inputs with Full, Reduced and Off. Require identical contact events and scores. Scrub across the first wound, a double, a round reset and a death. Verify that marks follow the model, vanish before their recorded tick and never accumulate twice. |
| Tutorial and reuse | Complete every lesson using remapped controls and a wheel-free layout. Show at least one real failure and retry per lesson. Build the independent import example and run the rules swap test. |

Run 100 seeded even-skill AI matches and a matched comparison with sustained contact behaviour disabled. Report round and match duration, moving binds, distinct recontacts, attack mix, death finishes, doubles and stalemates. Aim for moving contact in most even rounds while leaving a clear opening immediately playable. Test repeated swipes, constant retreat, stationary defence and repeated prepared thrusts against adaptive opponents. No single repeated input should dominate.

Test skill with people when available. Aim for a new player to block four of five predictable approaches after a minute of practice. Across at least 30 short matches with sides swapped, target an experienced player winning at least 85% against clear beginners. Also test closely matched players. Report actual sample sizes and results separately from simulated games. Treat these numbers as design targets. Never alter match outcomes based on player history. If human testing is unavailable, provide a short playtest script and mark the results unverified.

Deliver a clean source archive, editable art assets, playable macOS app ZIP, reusable modules and sample project, build and test commands, controls, tuning notes, visual comparisons and a brief uncut capture. Show the moving X, a blocked swipe, a prepared feint, a checked lunge, a manually blocked return and first blood. Include a separate clip of a death victory from behind. Review the deciding contact in slow motion. Verify the packaged app independently of the editor. Give exact project and output paths, Mac hardware, architectures tested, signing status and unresolved issues. Never claim unrun tests passed or that a finite suite proves every possible trajectory safe.
