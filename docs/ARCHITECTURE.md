# Where everything is

```
core/      the fight itself, C++20, no dependencies. Knows nothing of a window
bridge/    hands it to whoever asks: session.hpp (one duel as JSON), spill.hpp (blood on the floor), extension.cpp (Godot)
game/      the window, Godot 4.7+, GDScript. Draws, sounds, menus, the player's hands
tests/     C++ tests of the core and the bridge
tools/     build, test, pack; tools/physics: the score and the gate
docs/      what you are reading
build/     made by the tools, not kept. outputs/: packed apps, not kept
```

## One tick (`Duel::step`, `core/duel.cpp`)

Man 0 first, then man 1; each thinks and is posed (1, 2) before the other does.

1. **Think.** Each man turns his order (player or computer) into what he is doing (`Combatant::think`), and into a `Wish`: where he goes, how he stands, where his sword arm is to be.
2. **Pose.** Called from within `think`, `Performer::step` (`motion.cpp`) draws his whole body from the wish: root, feet, trunk, legs, arms, sword. On the floor `crawls` (`rise.cpp`) does.
3. **Solid.** After the foul acts (`fouls`) and where each is open (`openings`), `Duel::solid` (`solid.cpp`) looks where the blades would go through something, and makes the arms give.
4. **Move.** `World::step` (`physics.cpp`, `touch.cpp`) carries the bodies there and notes what the blades touched. Whoever is let go falls here as rigid bodies.
5. **Meet.** `Duel::meet` decides by rules what the touches were: parry, block, hit, disarm.
6. **After.** Blood, wounds, collapse, death.

A posed body's velocity is only the way it still has to go in this tick. A few systems remember how fast a joint was going, each for itself (`ArmFlow`, `held_v`, `caught.joint`); no one place does. That is the fault the [new movement](movement/PLAN.md) is for. Exact maps, with lines: [arms](movement/map-arms.md), [legs and trunk](movement/map-legs.md), [rigid bodies](movement/map-bodies.md), [what must keep working](movement/map-contracts.md).

## core/

| File | What |
|---|---|
| `duel` | the two men, their acts and times, the rules, the computer's fencer, events |
| `motion` | `Performer`: every standing posture; `ArmFlow`: an arm on its way to a parry |
| `rise` | thrown down, on all fours, up again in stages |
| `footing` | balance: a pendulum on two feet, a table on four props |
| `arms` | an arm goes round its own body |
| `crossed` | the defender's blade seeks the attacker's |
| `solid` | steel is solid: blades against blades, bodies, floor; a thrust keeps its line |
| `caught` | a blade in a man, till it is out |
| `foul` | shove, kick, hilt, dust, tearing the sword away |
| `hurt`, `flesh`, `trauma`, `bowel` | what a wound takes from him; blood and organs; the sum of all harm and the stages of collapse; what comes out |
| `school`, `school_sabre`, `_epee`, `_rapier` | each weapon's guard and attacks, with their sources |
| `weapon` | the swords: mass, balance, reach; also an arm brought to a place (`arm_reach`) |
| `meets.inc` | measured: when each attack lands (`tools/reach.sh meets` makes it) |
| `anatomy`, `human` | the 29 parts, joints and their ranges; one man in the world |
| `physics`, `touch`, `solve`, `math` | rigid bodies and joints, contacts, deterministic maths |
| `control`, `wholebody` | **not used by the game.** The first rebuild's man who balances by muscles. Only tests use them (`body`, `hands`, `keeping`, `reach`, `robust`, `score`, `strokes`, `sword`, `taking`, `walk`) |

Every file says at its head what it is for, or names the header that does. Order of inclusion: `math`, `anatomy`, `physics`, `human`, `weapon`, `motion`, `duel`.

## game/

| File | What |
|---|---|
| `main.gd` | the game: menu, duel, input, camera |
| `lessons.gd` | the tutorial |
| `ui/hud.gd`, `ui/menu.gd` | the display on the other man; the menus |
| `view/figure.gd`, `duellist.gd`, `tailor.gd`, `cape.gd`, `grasp.gd` | the caped fighter: his parts, his clothes, how they are sewn, his cape, his fingers |
| `view/uniformed.gd`, `fighter_model.gd` | the other costume |
| `view/gash.gd`, `organs.gd`, `stains.gd`, `blood.gd` | wounds, what is inside, blood on him, blood in the air and on the floor |
| `view/mesh.gd` | small shapes the others build with |
| `view/sword.gd`, `trail.gd`, `sparks.gd`, `dust.gd`, `court.gd`, `sound.gd` | swords, their trail, sparks, dust, the yard, sounds |
| `art/` | shaders, style and budget, models, fonts |
| `qa.gd` | scripted checks (`--qa`), most of them without a window |

## tests/

`duel.cpp` is the test of the game, in eight parts, and a ninth of one-trick fencers. `session`, `spill`, `cursor` and `round_end` test what the window relies on; `solver`, `honest` and `steel` the physics alone. The other ten test the muscle-driven man that the game does not use.

## tools/physics/

`score.cpp` measures everything that can be wrong with the movement, and `--where` says in which duel and tick. `look.cpp` draws it. `land.sh` is the gate to the branch `movement`: it compares with what is there on three unseen seeds, runs all tests, and lands or refuses. `--mover` (score, look) and `MOVER=1` (tests) switch the new movement on. `areas.txt` says which session owns which files.
