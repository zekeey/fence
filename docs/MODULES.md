# Reuse guide

All paths are relative to the repository root. The standalone C++ kit uses the same directory layout. Preserve relative include paths. Compile with C++17 and `-ffp-contract=off`. The current Godot consumers were tested with 4.8 stable.

| Part and export path | Public contract | Dependencies and first use | Check |
| --- | --- | --- | --- |
| Contact · `native/motion/contact.hpp` | `first(Sweep,Sweep)`, `first_moving(Sweep,MovingSegment)`, `solve(Pair,Pair,Mesh,Mesh,friction=0)`, `Path::sample` | Standard library only. Copy this one header and use the example below. | `examples/slide/run.sh`, `tests/stress.cpp` |
| Commands · `native/input/commands.hpp`, `game/input.gd` | `Command`, `Filter::edge`, `Filter::flick`, `ingest`, `pack` | Import the profile with the header. The optional device adapter uses Godot InputEvent objects. Give it a slot and call ingest in arrival order. | `tests/player.gd`, `inputs()` in regression |
| Deliberate controls · `game/strike.gd`, `native/combat/forecast.hpp` | `move`, `press`, `release`, `commands`, `forecast` | Call `observe` with the player each frame, then add `commands` to the batch. `forecast` works on a copy. | `tests/deliberate.gd` |
| Combat · `native/combat/` | `Fighter::input`, `walk`, `desired`, `targets`, `shape`, `body` | Apply commands and calculate the desired pose. The live pose comes from the physical solver. | `tests/regression.cpp` |
| Physics · `native/physics/` | `physics::BodyState`, `physics::advance`, `physics::ActionReport` | Use `step` in `native/simulation.hpp` to advance both fighters together. Keep joint positions, velocities, grip and controller state across ticks. | `tests/grounding.cpp`, `tests/dynamics.cpp`, `tests/live_contacts.cpp`, `tests/boundary.cpp`, `tests/matches.cpp`, `tests/input_stress.cpp` |
| Injuries · `native/rules/wounds.hpp` | `assess`, `engage`, `separation`, `wither`, `weaken` | Read one resolved contact, vitality, condition and protection. Store the active pair on the holder and the rate change on the recipient. | `tests/wounds.cpp`, `tests/injury_audit.hpp`, `CASE=injuries` |
| Weapons · `native/combat/arms.hpp` | `Weapon`, `armoury` | Add a row, then a mesh in `game/view/mesh.gd`. | `tests/weapons.cpp` |
| Clean cuts · `native/rules/sever.hpp`, `native/physics/pieces.hpp` | `locate`, `sever`, `stump`, `Piece::step` | Call `sever` with a link, a distance along it and the plane of the blade. It changes the fighter and fills a `Piece`. | `tests/slice.cpp` |
| Dropped sword · `native/combat/dropped.hpp`, `native/rules/fetch.hpp` | `can_fetch`, `to_sword`, `sword_near`, `fetch` | Call `fetch` once a tick before the physics. | `tests/slice.cpp`, `tests/deliberate.gd` |
| The drive · `native/rules/clinch.hpp` | `clinch`, `counter`, `chest_passage` | Call `clinch` once a tick before input, and `counter` when a direction is pressed. | `tests/clinch.cpp` |
| Organs · `native/combat/organs.hpp` | `organs`, `Anatomy::cut`, `reach`, `ail` | Build `Anatomy` from any set of joints. `cut` needs the tip, the axis and the edge of the blade. Harm stays on the recipient in `Fighter::vitals`. | `tests/organs.cpp` |
| Passage · `native/physics/world.hpp` | `physics::Channel` | One per passage, prepared each substep and solved in every structural pass within a fixed force budget. Tune with `enter_*`, `leave_*` and `across_*` in `native/combat/profile.hpp`. | `tests/wounds.cpp`, `tests/withdrawal.cpp`, `CASE=pull` |
| Rules · `native/rules/results.hpp` | `Score::apply`, `CountOnly::apply` | Damage is indexed by recipient. The simulation applies blood loss each live tick, then resolves impacts in time order. A verdict becomes final only at zero vitality. | `tests/check.cpp`, `tests/regression.cpp` |
| AI · `native/agents/opponent.hpp` | `observe`, `Agent::drive` | Combat and commands. Feed a public Sight sample and the agent's own fighter. Use level 0 for a command-driven slot. | `tests/matches.cpp`, `tests/patterns.cpp` |
| Tutorial · `game/training/lessons.gd` | `init`, `demonstration`, `observe`, `hint` | Adapter and public state dictionaries. Update once per presented group of ticks. The demonstration restarts before the player takes over. | `tests/player.gd` |
| Recording · `native/record/` | `Tape::advance`, `restore`, `branch`, `load_trace` | Simulation. Keep one tape per match. The checkpoint interval is 48 ticks. | `tests/trace.cpp`, `replay()` in regression |
| Saved replay · `game/replay.gd` | `save`, `begin`, `finish` | Godot file access and a dedicated MisuraCore instance. Join the worker before shutdown. | `CASE=replay-save` followed by `CASE=replay-open` with `-- --qa` |
| Host · `native/bridge/`, `game/bin/misura.gdextension` | `MisuraCore.run(String)` | C interface and simulation. Construct via ClassDB as shown in `game/main.gd`. Build with the native script. | `CASE=smoke godot --headless --path game -- --qa` |
| Presentation · `game/view/`, `game/art/`, `game/ui/` | `Stage.view`, `Figure.animate`, `Sound.update` | Copy the Godot folders preserving res paths. Stage accepts state, camera, slot and optional markers. Interface uses the main controller. | `game/test_view.tscn`, `game/training/verification.gd` |
| Impact markers · `game/view/wounds.gd` | `show_events(state, fighters, level)`, `clear_all` | Read `state.marks` for the surface positions at the displayed tick. Mode 0 keeps marks, 1 removes them after 0.38 s and 2 hides them. | `tests/effects.gd` |

## Import only motion

Run `examples/slide/run.sh`. It creates a new temporary directory and copies only the header and example translation unit there. The output shows sliding contact, clearance and separation. The same script accepts the path of another motion directory.

```cpp
#include "contact.hpp"
using namespace motion;
int main() {
    Mesh a = {{{0,-1,0},{0,1,0},.04}};
    Mesh b = {{{-.6,0,0},{.6,0,0},.04}};
    Pair from = {Pose{{0,0,.5}}, Pose{}};
    Pair to = from;
    to[0].p = {.1,0,-.1};
    Path path = solve(from,to,a,b);
    return path.contacts.empty();
}
```

Local positive depth points toward world negative Z at zero yaw. Local Y is up. A Shape has two centreline endpoints and a radius. Supply separated starting shapes. Output points carry normalized substep times. Do not smooth the endpoints independently. This example handles two rigid compounds. The module does not manage an arbitrary many-body world.

For a target with moving endpoints, construct a `MovingSegment` from its initial and final world-space shapes. Keep the radius constant. The two endpoints move independently and the contact routine tests the entire interval.

## Advance the game

Call `step(state, commands)` once per 1/240 second. The input adapter maps Practice muscle toggles to `Release` in the appropriate slot. All controllers request motion. The body solver integrates 17 joint masses and four equipment masses per fighter. It determines the substep count from current velocity, applies joint and contact constraints, and recomputes velocity and support. The held object participates in the same contact solve. Grip release lets it move independently.

Each tick uses 1–64 substeps based on the fastest incoming endpoint. Each substep runs ten joint and contact passes, then extra passes for stretched links, the grip and residual penetration. For clear endpoints, `motion::between` checks linear travel inside the substep once. It requires actual contact before responding. Subsequent passes refine the same instant. Ongoing crossing feedback has 3 mm of hysteresis. `Frame.path.contacts` records the first solved crossing in the tick with its time and local surface indices.

The controller stores requested motion in `wish` and the acceleration-limited step target in `pace`. `turn_speed` limits changes in facing. Only loaded soles drive walking. Contact from beneath a foot can flex a knee without granting traction. Persist `foot_load`, `knee_flex`, `planted` and `holding` alongside the joint state in checkpoints. A handover waits for the receiving palm to reach the handle.

Each player dictionary exposes `vel` for the velocity of the body centre, `support` for the number of sole points within 3 mm of the floor, `sole_load` for the upward force under those feet and `load` for the total body load on the floor. Loads are averaged over the tick and expressed in newtons. While `attached` is true, `holding` selects palm joint `4 + 6 * holding`.

The solver reports crossing, pressure, contact and damage separately. Cuts and thrusts upset the balance. Scratches do not. Foot support, joint velocities and recovering control determine when a fighter stands again. Death disables the affected motors permanently. Keep stepping for 840 ticks after `state.finish` to record the final fall. The presentation reads `p.rig` during every phase.

## Follow a contact through replay

The solver reports the actual hit location and whether the segment endpoint made contact. `decide` sorts impacts, grades them, handles a simultaneous result and records each surviving event under a distinct ID. `Damage` carries immediate VP loss, local wear and additional loss per second. Pre-existing loss is charged once at the start of a live tick. It cannot create another injury.

For an active entry, the blade stops colliding with that region and `passage` measures how much of it is inside. `separation` tracks the depth, wears the region down and reports one opening when the whole blade has left. `Tape` hides future openings on a backward seek and removes them on a branch.

| Field | Meaning at the requested tick |
| --- | --- |
| `marks[].injury` | 0 cut, 1 scratch, 2 pierced, 3 severed |
| `marks[].off` | The wound was on something that has since come off |
| `p[].cuts[]`, `p[].pieces[]` | Each stump and each piece: part, level, link, how much is left, tick, and the direction of the cut |
| `p[].gashes[]` | Wedges and widened wounds: link, deepest place or middle, direction of the blade, way out, and depth |
| `p[].parried`, `riposte`, `ring`, `kink` | Ticks of the last parry and answer, and the shiver and kept bend of a rapier |
| `p[].can_fetch`, `near_sword`, `fetching`, `closing` | Whether the sword can be picked up, is in reach, for how long he has reached, and what the fingers still have to close |
| `marks[].organ` | The most serious organ reached so far, as an index into `organs`, or −1 |
| `p[].offer`, `brace`, `commit`, `paired`, `driven`, `resist`, `countered`, `freed`, `kneel` | The state of a drive on each side, and how far down on the knees |
| `p[].vigor`, `p[].air`, `p[].sunk`, `p[].out` | What the body can still do and its breath, from 0 to 1, too weak to stand, and unconscious |
| `marks[].deep`, `chord`, `through`, `heading`, `flat` | Depth so far, length inside the body, whether it came out, and the directions of the channel and the edge |
| `p[].function`, `p[].wounds`, `p[].shaken` | Strength left by region, event IDs of blades now in this fighter, and loss of balance from 0 to 1 |
| `marks[].tip_hit`, `marks[].disabled` | Endpoint involved and new limb impairment, respectively |
| `marks[].bleed` | Initial rate contribution in VP per second |
| `marks[].opened`, `marks[].increase` | Tick of release and extra rate. Values before release are −1 and 0. |
| `p[].pulling` | On the holder, whether a deliberate pull is in progress |
| `p[].impaired`, `p[].ready_hand` | Bit mask by region and whether the current holding hand is usable |
| `p[].embedded`, `p[].entry`, `p[].depth` | On the recipient, the active lodged event ID or 0, the contact start tick and the measured overlap |
| `p[].opened`, `p[].increase` | The recipient’s most recent release and extra rate |

For a focused playback check, run `CASE=injuries "$GODOT" --headless --path game -- --qa` after building and importing. See `tests/injury_audit.hpp` for an independent reconstruction of vitality and accumulated rates on every tick. `python3 tools/endurance.py` repeats those checks across both large samples and randomized input runs.

## Supply two independent command streams

```cpp
#include "native/record/tape.hpp"
using namespace misura;
int main() {
    Settings cfg;
    cfg.levels[0] = cfg.levels[1] = 0;
    Tape tape(cfg);
    tape.advance({{0,1,0,1,Forward,1}, {1,1,1,2,Fine,1}});
    State saved = tape.restore(1);
    CountOnly counter;
    Frame paths = step_with(saved, {}, counter);
    return paths.path.points.empty();
}
```

The host calls `N` for a new game, `A` for a batch, `S` to inspect, `B` to branch and `T` to export the trace. See `native/bridge/session.hpp` for field order. A trace starts with MISURA, format version, tuning version, seed, duration, initial gap, both controller levels, target, continuous flag, scenario, protection and handling. In profile 16, the target and continuous fields remain for the file layout. The state constructor always sets them to 1 and true. Rows store tick, slot, order, sequence, action, X, Y and device. Timed commands are portable text. Snapshots, resolved impacts and actor state are retained in memory for the current session. The exported trace reconstructs them by running the simulation. It does not serialize a native memory image.

For playback, prefix the raw trace returned by `T` with `L` and pass the resulting string to `MisuraCore.run`. A successful load returns JSON with duration in ticks, target and continuous mode. Seek with `S <tick>`. An invalid load returns an error code and leaves the previous tape untouched. The loader uses the recorded commands for both slots, including the original AI's decisions. It checks the format and tuning versions, ranges, row order and input density.

The file written by the game includes an additional `END <slot> <sha256>` line. The digest covers every byte up to the first character of the digest. The file adapter verifies the digest and removes the footer before invoking `L` in a worker thread. The bundled example is a raw trace and does not need a player slot. Checkpoints are rebuilt locally. Reproducing the same result across platforms or future tuning changes is unverified.

The regression test runs the alternate counting policy through the first damaging contact to check that the solver follows the same path. Normal play always uses `Score` and one continuous duel.
