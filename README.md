# Misura 0.5.1

Misura is an offline 3D physics game for macOS. Two plain articulated figures fight one continuous duel in a courtyard. **The duel ends only when a fighter dies.** A hit can end a fight, interrupt a step or leave a small mark. Momentum, wounds, stamina, damaged limbs and blood loss carry through the whole fight.

**New in 0.5.1** — Attacks are slower and land with less speed. A lodged point now resists on the way out. Leave it and the arm works free slowly, or press Q or wheel down once for a steady pull. New attacks wait until the point is clear. A confirmed collision can still leave a scratch, cause ongoing loss, disable a limb or end the duel. The [example timeline](docs/HANDOFF.md#watch-the-example) shows all four results.

Movement takes time to start, stop and reverse. A planted foot can push against the floor, a free foot can swing, and contact can interrupt either action. The [pressure comparison](docs/visual/pressure-2400.png) shows the same starting pose and inputs in 0.4.0 and 0.4.1.

## Play

Unzip the Mac build and open **Misura.app**. It targets macOS 12 and later. This ad hoc signed build has no Developer ID signature or Apple notarization, so macOS may prevent launch. The source build instructions are below.

**Start duel** begins immediately. **Match setup** changes opponent difficulty, protection, handling, camera and side. **Tutorial** has eight interactive lessons. **Practice** supports a stationary partner, repeating drills, moving contact and three AI levels. **Watch example** plays a full recorded duel with a knockdown, recovery and final fall.

| Default | Game action |
| --- | --- |
| Mouse | Steer and leave the pose in place. Flick horizontally or diagonally for a swipe. |
| Hold left mouse | Fine steering at 40% gain. Suppresses new swipes. |
| Wheel up or E | Quick thrust, or release the draw. |
| Wheel down or Q | Prepare, cancel the draw, or retract an active thrust. While your point is lodged, one press pulls it free. |
| Right mouse | Lunge. A fresh S before the foot lands checks the step. |
| W A S D | Move in the player's frame. |
| C / H | Cycle the six cameras / toggle the live HUD. |
| V / Esc | Review / pause. |
| R / Z / X | Reset, rewind 1.5 seconds, or switch sides in training. |
| T / period / F | Quarter speed, advance one tick, or inspect Practice targets. Press T to leave single-step mode. |
| Left / right arrow | Previous or next tutorial lesson. |
| G / Shift + G | In Practice, toggle the partner’s muscle control or your own. Press again to restore it. |

## Read a hit

The thick bar shows vitality in points (VP). The adjacent number shows the total lost each second. The thin bar shows stamina, with any reserved amount in gold. The banner names the player, the affected region and the change from this event. A banner showing **+0.44/s** adds that much loss to whatever the player was already losing.

| Message | What changes |
| --- | --- |
| Scratch | A small, pale mark. At most 2 VP are lost. A scratch cannot deliver the last point, add bleeding, interrupt control or disable a limb. Earlier injuries keep draining. |
| Cut | Vitality drops, control briefly weakens and a continuing loss begins. |
| Point contact / Lodged | The impact counts once. A confirmed overlap has an amber mark and a reduced rate while held. |
| Pull free / Pulling free… | Your point is lodged. The first message names the pull control and the second confirms that the pull has started. |
| Withdrawn | The rate increases once as the point clears. The original hit is still the only impact. |
| Disabled | The affected limb changes colour and stays impaired for this duel. The status by the bars identifies the side. |
| Critical hit | A qualifying moving tip contact with a critical game sensor can end the duel, including a graze. A resting touch cannot score. |

When the holding arm fails, attacks pause while the other hand takes over. If both arms fail, the fighter drops the equipment. A disabled leg shortens the stride and prevents a lunge. A fighter with both legs disabled stays down. Surviving fighters can still lose the duel to accumulated blood loss. Simultaneous deaths give a draw.

The figures use broad collision regions and vitality points. A critical result, limb failure and each rate change are rules for these articulated figures. The game does not model individual organs, blood vessels or tendons or predict a person's injuries.

## Try the physics

Enter **Practice**, select a wide starting distance and use **C** to switch to the side view. Hold **W** for about a second, then release it. Watch the next step absorb your momentum. Hold **S** and switch directly to **W** to see the change of direction. Try the weighted handling option to compare steering.

Choose a moving partner. Tap **G** while the partner is moving. Watch the body continue forward and fold at the joints. Tap **G** again to restore muscle control. Use **T** for slow motion, **period** to advance one tick and **V** to inspect the fall. **Shift + G** runs the same experiment on your fighter. **Your feet** and **Partner feet** show the upward force under each player’s soles in newtons. **Floor** includes all the partner’s body contacts, including a knee or hand. **Balance** describes the partner’s stance.

The native simulation runs at 240 Hz. Each fighter uses 17 body masses and four additional masses for the held object. The solver integrates gravity, mass, velocity, joint limits, contact between the figures, selected self contacts, friction and floor support. Player input and AI set muscle targets. Internal forces balance in the air, so a movement command alone cannot accelerate the whole figure in flight. A walking figure needs traction.

A cut or point impact temporarily weakens the balance controller. Recovering fighters flex their legs to find support and rise under muscle power. At death the controller switches off permanently, the grip opens and the body and dropped object keep moving. The result screen waits 3.5 seconds while the simulation continues. Review includes this motion.

This is a game model. The joints use distance constraints, the contact volumes are capsules and the court has a flat floor and a circular boundary. Damage and motor recovery follow gameplay rules. The courtyard scenery is static. See [validation](docs/VALIDATION.md) for measured tolerances and limitations.

## Training

Press **R** to skip a demonstration or retry a step. Use **Enter** to move on after a lesson. Lesson seven continues in the same duel after your first damaging hit. The final lesson is a complete fight against the Rival.

## Replays

Choose **Watch example** on the title screen for a recorded duel. Drag the timeline to scrub, drag the scene to orbit and use the wheel to zoom. Space pauses and resumes. The left and right arrows pause and step by one tick. The contact buttons pause on the previous or next event, including a withdrawal.

During a match, press **V** for Review. **Save replay** writes the entire session up to the latest live tick, even if you are looking at an earlier point. **Watch saved replay** replaces the example on the title screen. Playback starts at normal speed, shows the recorded side and rules, and leaves your preferences alone. Use **Main menu** to exit playback.

One saved replay is kept. Saving again replaces it. The limit is 30 minutes or 32 MiB, whichever comes first. A damaged file produces a message and leaves the example available. Reopened recordings are read-only. You can still use **Take over** in the current practice session or tutorial.

On macOS, settings and saves live under `~/Library/Application Support/Godot/app_userdata/Misura/`. This build uses `last-match-v9.misura`. Earlier recordings stay in place because the updated physics changes how the same inputs play out. Use 0.5.0 for `last-match-v8.misura`, 0.4.1 for `last-match-v7.misura`, 0.4.0 for `last-match-v6.misura`, 0.3.1 for `last-match-v5.misura`, 0.3.0 for `last-match-v4.misura` and 0.2.0 for `last-match.misura`.

## Git project

The source ZIP contains an editable tree named `Misura` and the self-contained `Misura.bundle`. From the extracted folder, restore a working repository with history using the following commands.

```sh
git clone Misura.bundle Misura-dev
cd Misura-dev
git remote remove origin
git status --short --branch
git log --oneline --decorate
```

The clone’s initial origin points at the bundle. The game is on `main`. Tag `v0.5.1-alpha.1` identifies this release. The earlier builds and original LINEA Duel design remain in Git history. No external repository was created or pushed.

From the Git clone, run `python3 tools/package_source.py` on `main` to recreate the two source ZIPs in `outputs` using committed files. The module ZIP includes an independent `Slide-only` folder with a runnable C++17 example.

## Build from source

From either source tree, install Godot **4.8 stable**, its matching export templates, Python 3 and a C++17 toolchain. On a Mac use Apple command line tools. Set `GODOT` to the engine binary if it is outside PATH. The C interface header is included. There is no external game project, asset download or godot-cpp build step.

```sh
export GODOT="${GODOT:-godot}"
./tools/native.sh
"$GODOT" --headless --path game --import
"$GODOT" --path game
```

The native build creates a missing extension list before the first import. To test and package on macOS run the following.

```sh
./tools/test.sh
mkdir -p outputs
"$GODOT" --headless --path game --export-release macOS
python3 tools/verify_mac.py outputs/Misura-macOS.zip
```

For the extended checks, run `python3 tools/endurance.py` after `./tools/test.sh`. This covers 10,000 duels including the standard 500, a separate 2,112 duels across opening distances and equipment settings, and 2,400 independent input sequences. It writes summaries to `docs/checks` and the per-duel data to `build/endurance.csv` and `build/setups.csv`.

In the Git clone, `./tools/attack_motion.sh` compares attack speed and withdrawal time with 0.5.0. `./tools/pressure.sh` compares the original 0.4.0 physics and your working source from the same recorded pose. It leaves the current branch and saved games alone. To check the movement and collision tests with AddressSanitizer and UndefinedBehaviorSanitizer, run `./tools/sanitizers.sh` with a compiler that supports them.

On Linux x86_64, `./tools/native.sh` builds the local library. For the Mac export also run `ZIG=/path/to/zig ./tools/cross-mac.sh` with Zig 0.14.1 before exporting. The two releases share the same native source and extension manifest. The Linux test package can be built with `"$GODOT" --headless --path game --export-release Linux`. Launch `outputs/Misura` beside its PCK and shared library.

See [the design brief](docs/BRIEF.md), [the module guide](docs/MODULES.md), [original 0.1.0 visual comparisons](docs/visual/index.html), [versions and licences](docs/NOTICES.md) and [milestone handoff](docs/HANDOFF.md).
