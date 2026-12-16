# Reuse guide

All paths are relative to the repository root. The standalone C++ kit uses the same directory layout. Preserve relative include paths. Compile with C++17 and `-ffp-contract=off`. The current Godot consumers were tested with 4.8 stable.

| Part and export path | Public contract | Dependencies and first use | Check |
| --- | --- | --- | --- |
| Contact · `native/motion/contact.hpp` | `first(Sweep,Sweep)`, `first_moving(Sweep,MovingSegment)`, `solve(Pair,Pair,Mesh,Mesh,friction=0)`, `Path::sample` | Standard library only. Copy this one header and use the example below. | `examples/slide/run.sh`, `tests/stress.cpp` |
| Commands · `native/input/commands.hpp`, `game/input.gd` | `Command`, `Filter::edge`, `Filter::flick`, `ingest`, `pack` | Import the profile with the header. The optional device adapter uses Godot InputEvent objects. Give it a slot and call ingest in arrival order. | `tests/player.gd`, `inputs()` in regression |
| Combat · `native/combat/` | `Fighter::input`, `walk`, `motor`, `skeleton`, `body`, `encounter`, `separate` | Commands, contact, profile. Apply inputs and solve both motors. Sweep the resulting paths against the moving joints and resolve any remaining contact. See `native/simulation.hpp`. | `tests/check.cpp`, `tests/grounding.cpp`, `guard()` in regression |
| Rules · `native/rules/results.hpp` | `Score::apply`, `CountOnly::apply` | Standard library only. Damage is indexed by the recipient. Set target and continuous before the first decision. | `events()`, `attrition()` and `replay()` in regression |
| AI · `native/agents/opponent.hpp` | `observe`, `Agent::drive` | Combat and commands. Feed a public Sight sample and the agent's own fighter. Use level 0 for a command-driven slot. | `tests/matches.cpp`, `tests/patterns.cpp` |
| Tutorial · `game/training/lessons.gd` | `init`, `demonstration`, `observe`, `hint` | Adapter and public state dictionaries. Update once per presented group of ticks. The demonstration restarts before the player takes over. | `tests/player.gd` |
| Recording · `native/record/` | `Tape::advance`, `restore`, `branch`, `load_trace` | Simulation. Keep one tape per match. The checkpoint interval is 48 ticks. | `tests/trace.cpp`, `replay()` in regression |
| Saved replay · `game/replay.gd` | `save`, `begin`, `finish` | Godot file access and a dedicated MisuraCore instance. Join the worker before shutdown. | `CASE=replay-save` followed by `CASE=replay-open` with `-- --qa` |
| Host · `native/bridge/`, `game/bin/misura.gdextension` | `MisuraCore.run(String)` | C interface and simulation. Construct via ClassDB as shown in `game/main.gd`. Build with the native script. | `CASE=smoke godot --headless --path game -- --qa` |
| Presentation · `game/view/`, `game/art/`, `game/ui/` | `Stage.view`, `Figure.animate`, `Sound.update` | Copy the Godot folders preserving res paths. Stage accepts state, camera, slot and optional markers. Interface uses the main controller. | `game/test_view.tscn`, `game/training/verification.gd` |
| Surface effects · `game/view/wounds.gd` | `show_events(state, fighters, level)`, `clear_all` | Godot and mesh helper. Supply 12 anchors in order. Use torso, head, right upper arm, right forearm, left upper arm, left forearm, right and left thighs, right and left shins, then right and left hands. Level 0 is Full, 1 Reduced and 2 Off. | `tests/effects.gd` |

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

For a target with moving endpoints, construct a `MovingSegment` from its initial and final world-space shapes. Keep the radius constant. The two endpoints move independently and the contact routine tests the entire interval. The game sweeps against 17 shapes per player. Player translation and velocity stay on the XZ plane. In crowded contacts the solver proposes a horizontal stance correction of up to 2 mm per player and up to 4 mm of independent wrist movement. It accepts the proposal only after sweeping the adjusted poses again. A moving arm can make contact even when its centre is stationary.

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

The host calls `N` for a new game, `A` for a batch, `S` to inspect, `B` to branch and `T` to export the trace. See `native/bridge/session.hpp` for field order. A trace starts with MISURA, format version, tuning version, seed, duration, initial gap, both controller levels, target, continuous flag, scenario, protection and handling. Rows store tick, slot, order, sequence, action, X, Y and device. Timed commands are portable text. Snapshots, resolved impacts and actor state are retained in memory for the current session. The exported trace reconstructs them by running the simulation. It does not serialize a native memory image.

For playback, prefix the raw trace returned by `T` with `L` and pass the resulting string to `MisuraCore.run`. A successful load returns JSON with duration in ticks, target and continuous mode. Seek with `S <tick>`. An invalid load returns an error code and leaves the previous tape untouched. The loader uses the recorded commands for both slots, including the original AI's decisions. It checks the format and tuning versions, ranges, row order and input density.

The file written by the game includes an additional `END <slot> <sha256>` line. The digest covers every byte up to the first character of the digest. The file adapter verifies the digest and removes the footer before invoking `L` in a worker thread. The bundled example is a raw trace and does not need a player slot. Checkpoints are rebuilt locally. Reproducing the same result across platforms or future tuning changes is unverified.

The scoring substitution test compares both solved paths through the first decision. No rating, accounts or multiplayer are implemented. A future authoritative host can reuse the two command streams. Confirm one terminal match result per unique match ID before any ranked rating update.
