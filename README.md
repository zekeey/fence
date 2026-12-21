# Misura 0.18.0

Misura is an offline 3D physics game for macOS. Two plain articulated figures fight one continuous duel in a courtyard. **The duel ends only when a fighter dies.** A hit can end a fight, interrupt a step or leave a small mark. Momentum, wounds, stamina, damaged limbs and blood loss carry through the whole fight.

**New in 0.18.0** — [The point in your hand](#the-point-in-your-hand), the new default controls. The marker is your sword's point: move it slowly to guard, fast to cut, in any direction and over any length. A short, fast cut with the last of the blade now cuts with any sword when its edge leads, and the wrist turns the edge into each stroke, so a wrist cut across the belly is a real technique. The views over the shoulder and through the eyes hold still when you turn, cut or lean; they follow the other man only when he leaves the middle of the screen. Recordings from earlier versions need those versions. **From 0.17.0** — Physics decides. Blades no longer stick to each other or to a body: nothing holds an aim back on contact, steel glances off steel, and a light touch no longer stops a cut. A parry has to turn the blade aside. Nothing slows or separates fighters who come close, and you turn by carrying the aim to the edge of its range. The classic controls are the default again. **From 0.16.0** — A strong cut. With the trackpad controls, let go of the strike with Shift held: the sword is drawn back, carried out to its side and falls across the target. With the classic controls, draw back (Q) and flick once it is ready. It swings about a third faster and reaches in, at a higher cost in stamina, and it is what opens a belly. **From 0.15.0** — A hard cut from a long sword can open the trunk. Across the belly the bowel slides out as a loop that sags, swings and settles on the floor; higher up the stomach and liver show, and through the ribs the lungs swell with each breath and the heart beats. It is for the eye only for now. **From 0.14.1** — Drops of blood move smoothly at every tick instead of every eighth, and a pull frees a lodged sword as quickly as it used to. **From 0.14.0** — A sword lodged in a body stays on the line of its wound. Levering it turns the body with it, a strong enough lever tears the wound wider, and a blade swung round inside no longer opens new wounds. Impaled fighters do not spin. Recordings from earlier versions need those versions. **From 0.13.5** — Blood that lands on a carved channel splashes on top of it and sinks in over a couple of seconds, rather than vanishing straight into the groove. **From 0.13.4** — A wound in the chest or shoulders no longer cuts pieces out of the head as a fighter falls, and blood runs stay on the skin where they flowed instead of sliding over a moving head. **From 0.13.3** — Blood lands as a thick red splash and thins slowly as it drains. In a channel it flows along with a visible front instead of filling it at once. **From 0.13.2** — Blood on the floor behaves like water. A drop leaves a splatter where it strikes; the blood itself runs downhill into the joints and the carved channels and leaves only small puddles in the hollows. **From 0.13.1** — Wounds open only the part that was hit, so an arm or leg passing the line of a blade is no longer cut into. A wound sits on the drawn skin, and blood runs in the engraving as a clean stream. **From 0.13.0** — Blood. Wounds bleed, and the worst places spurt or pour. Swords come out red and shed it as they swing. It runs down the bodies, falls in drops, pools on the stone and runs along a rose engraved in the courtyard floor. The **Hit markers** setting **Off** hides it. **From 0.12.0** — Back on 0.10.0 after 0.11.0 proved unreliable. The deliberate controls only thrust, the longsword is the only weapon offered, and the Master opponent is much harder to beat. **From 0.10.0** — A dropped sword can be picked up again. **From 0.9.0** — [The drive](#the-drive). Fighters drop to their knees, and carry each injury in their own way. **From 0.8.0** — A second weapon, the [scimitar](#weapons). **From 0.7.2** — Steadier aim in the deliberate controls. **From 0.7.1** — An optional control scheme for trackpads, described under [Deliberate controls](#deliberate-controls-preview). **From 0.7.0** — The body has organs. They are never drawn, but the blade’s real path decides what it cuts, from the heart and lungs to the spine. Each one fails in its own way, so a fighter may fall, struggle up, or pass out before dying. **From 0.6.2** — The sword stays in the hand. The wrist has a limit and the palm holds the edge, so a wild spin no longer leaves the blade turned around. **From 0.6.1** — The sword is a flat, tapered blade with a sharp point. Wounds are narrow slits and thin cuts that close up once the blade is out. The skin resists first, then the drag builds with depth. Only an attack can wound. Walking into someone cannot, unless they run onto the point. **From 0.6.0** — Swords are heavier and settle instead of whipping when pressure comes off. A blade enters tip first, can pass right through. No single blow ends a duel. Wounds weaken a limb over several seconds and bleed until the end. Fighters stumble, catch themselves and can still use the sword from the ground.

Movement takes time to start, stop and reverse. A planted foot can push against the floor, a free foot can swing, and contact can interrupt either action. The [pressure comparison](docs/visual/pressure-2400.png) shows the same starting pose and inputs in 0.4.0 and 0.4.1.

## Play

Unzip the Mac build and open **Misura.app**. It targets macOS 12 and later. This ad hoc signed build has no Developer ID signature or Apple notarization, so macOS may prevent launch. The source build instructions are below.

**Start duel** begins immediately. **Match setup** changes opponent difficulty, protection, handling, camera and side. **Tutorial** has eight interactive lessons. **Practice** supports a stationary partner, repeating drills, moving contact and three AI levels. **Watch example** plays a full recorded duel with a knockdown, recovery and final fall.

| Default | Game action |
| --- | --- |
| Mouse | Steer and leave the pose in place. Flick horizontally or diagonally for a swipe. |
| Hold left mouse | Fine steering at 40% gain. Suppresses new swipes. |
| Wheel up or F | Quick thrust, or release the draw. |
| Wheel down or R | Prepare, cancel the draw, or retract an active thrust. While your point is lodged, one press pulls it free. |
| Right mouse | Lunge. A fresh S before the foot lands checks the step. |
| Q / E | Lean left / right while held. |
| W A S D | Move in the player's frame. |
| C / H | Cycle the six cameras / toggle the live HUD. |
| V / Esc | Review / pause. |
| Backspace / Z / X | Reset, rewind 1.5 seconds, or switch sides in training. |
| T / period / I | Quarter speed, advance one tick, or inspect Practice targets. Press T to leave single-step mode. |
| Left / right arrow | Previous or next tutorial lesson. |
| G / Shift + G | In Practice, toggle the partner’s muscle control or your own. Press again to restore it. |

## Weapons

Both fighters carry a longsword. The scimitar from 0.8 to 0.10 is no longer offered. 0.11.0 replaced it with a rapier and a greatsword, but that version was set aside; the rapier will come back on its own.

**Picking up a sword.** Walk up to your own sword and hold **Space** with the deliberate controls, or the thrust key with the classic ones. You go down on your knees, reach for it with a hand you still have, and get up. It takes two to three seconds, and you are open while you do it. It also works after being thrown off a drive.

## The point in your hand

From 0.18.0 these are the controls in every duel and in Practice; the table above is the **Classic** scheme, which the tutorial teaches. Switch **Controls** in Match setup, Practice or Controls & settings between **Point in hand**, **Deliberate** and **Classic**. A profile saved before 0.18.0 moves to Point in hand once; after that your choice is kept.

- **Move** the mouse or a finger and the marker moves: it is where your sword's point is. Slowly, it places the point, which is a guard, a parry or a bind. Fast, it swings the sword along the same path, as far and in whatever direction you move. Nothing chooses the stroke for you, and physics alone says what it does. A cut counts while the blade you set moving is still travelling, a fifth of a second after your hand stops.
- **Space** or the left button thrusts at the marker at once. If the sword cannot go, the marker greys and says why: no hand free, short of stamina, or recovering.
- **R** draws back, **right mouse** lunges, **Q** and **E** lean, and **W A S D** step.
- **Turning.** The point stays where you put it in the world, not on your body. Carry it past the faint arc that shows your reach and your feet come round under it. That is the only way to turn.
- **Point travel** in Controls & settings sets how far the point goes for a movement, from 0.6× to 1.6×, so a small trackpad can make a full stroke.

A short trail shows the line the point has just cut. A thin line runs from the marker to where a thrust would reach: red if it would meet the body, blue if a sword is in the way.

The wrist turns the edge into every stroke made fast, so the edge leads, and the last hand-span of any blade cuts when it moves fast with the edge in front. Fast movement tires the arm: slow guard moves cost next to nothing, but swinging the point round in circles for five seconds leaves you short of breath. Two cuts from the fencing books reach the belly of a man standing still:

- **Riverso ridoppio**, Marozzo's rising backhand: from a low guard on your left, up through the belly under his sword hand. About 20 times in 54 from a clean start.
- **Stramazzone**, Capoferro's wrist cut: at the edge of measure, only the last of the blade crosses his navel, left to right. About 9 times in 54. It never opens the ribs.

Level cuts, the mandritto and riverso tondo, mostly meet his free arm or sword hand, which guard the belly. A cut there has to go under his hands or wait for them to move.

The views over the shoulder and through the eyes keep their own heading. Turning, cutting and leaning never move the screen. Only when the other man walks more than 20 degrees from the middle does it ease round toward him, and it no longer draws back to fit the hands.

## Deliberate controls (preview)

Switch **Controls** to **Deliberate** in Match setup, Practice or Controls & settings. It is meant for a trackpad.

- **Move** a finger to aim. Aiming never swings the sword, however fast. The aim stays where you leave it when you lift the finger.
- **Press and release** Space or the left button to thrust at the target. Moving the finger while holding keeps aiming. Let go with Shift held for a strong cut: the sword is drawn back, carried out to its side and falls across the target.
- **Q** while holding calls it off at no cost.

The drawn path is red where it would meet the body, and names the part. It is blue if a sword is in the way. It shows the opponent as they stand now, so they can still move. A wide thrust past the opponent's guard can be turned aside even when the path shows clear. A release during recovery is ignored, unless less than a quarter of a second is left.

The tutorial uses the classic controls.

## The drive

When your blade is in the body of someone who has gone down, put both hands to it. Hold **Space** with the deliberate controls, or the thrust key with the classic ones. A tap still thrusts.

| Standing | What it does | Loses to |
| --- | --- | --- |
| Advance | Walks the blade in, with your weight forward | A twist |
| Let go of Advance | Sets your feet. Nothing moves, and you save breath | A shove |
| Pull | Draws the sword out | |

| On your knees | What it does |
| --- | --- |
| Hold the same key | Seize the blade. Slows it, and costs the hand |
| Retreat | Shove. Works when he has set his feet |
| Left or right | Twist. Works when he is pushing |

Watch his shoulders. The wrong answer costs breath and does nothing. The right one breaks his hold, and an early one throws him and leaves his sword behind. Breaking free gives you up to twelve seconds of second wind. The weaker you are, the less any of it works.

## Read a hit

The thick bar shows vitality in points (VP). The adjacent number shows the total lost each second. The thin bar shows stamina, with any reserved amount in gold. The banner names the player, the affected region and the change from this event. A banner showing **+0.44/s** adds that much loss to whatever the player was already losing.

| Message | What changes |
| --- | --- |
| Scratch | A small, pale mark. At most 2 VP are lost. No bleeding or weakness. |
| Cut | An edge hit. It costs vitality, starts a loss and weakens the region. |
| Pierced / Lodged / Run through | The point went in. The blade holds back most of the loss while it stays. One thrust can pass through an arm and the body behind it. |
| Pull free / Pulling free… | Your blade is caught. Press the pull control once, or step back. You can also thrust again to go deeper. |
| Withdrawn | The loss increases once. The message says how deep the wound is, or that the hole goes right through. |
| Heart, Right lung, Liver… | The most serious organ the blade has reached. Seconds later the fighter may weaken, fall or pass out. Only the brain and the upper spine drop anyone on the spot. |
| Limb failing / R arm 40% | The weakest limb and the strength it has left. The limb also loses colour. |

Strength drains towards what each wound allows. A torso wound weakens every limb a little. A weak sword arm carries the point lower. When it fails, the other hand takes over. If both fail, the sword drops. A failed leg is a limp, and with two the fighter stays down but can still aim and thrust. A duel ends only when the vitality runs out. If both run out together it is a draw.

The figures use broad collision regions and vitality points. The organs are simple shapes of realistic size and position. How fast each one fails is a rule of the game, with times much shorter than in life. It does not predict a person's injuries.

## Try the physics

Enter **Practice**, select a wide starting distance and use **C** to switch to the side view. Hold **W** for about a second, then release it. Watch the next step absorb your momentum. Hold **S** and switch directly to **W** to see the change of direction. Try the weighted handling option to compare steering.

Choose a moving partner. Tap **G** while the partner is moving. Watch the body continue forward and fold at the joints. Tap **G** again to restore muscle control. Use **T** for slow motion, **period** to advance one tick and **V** to inspect the fall. **Shift + G** runs the same experiment on your fighter. **Your feet** and **Partner feet** show the upward force under each player’s soles in newtons. **Floor** includes all the partner’s body contacts, including a knee or hand. **Balance** describes the partner’s stance.

The native simulation runs at 240 Hz. Each fighter uses 17 body masses and four additional masses for the held object. The solver integrates gravity, mass, velocity, joint limits, contact between the figures, selected self contacts, friction and floor support. Player input and AI set muscle targets. Internal forces balance in the air, so a movement command alone cannot accelerate the whole figure in flight. A walking figure needs traction.

A wound upsets the stance for up to about 1.2 seconds. The feet step after the moving body to catch it. The arms keep working, also in a fall. At death the controller switches off permanently, the grip opens and the body and dropped object keep moving. The result screen waits 3.5 seconds while the simulation continues. Review includes this motion.

This is a game model. The joints use distance constraints, the contact volumes are capsules and the court has a flat floor and a circular boundary. Damage and motor recovery follow gameplay rules. The courtyard scenery is static. See [validation](docs/VALIDATION.md) for measured tolerances and limitations.

## Training

Press **R** to skip a demonstration or retry a step. Use **Enter** to move on after a lesson. Lesson seven continues in the same duel after your first damaging hit. The final lesson is a complete fight against the Rival.

## Replays

Choose **Watch example** on the title screen for a recorded duel. Drag the timeline to scrub, drag the scene to orbit and use the wheel to zoom. Space pauses and resumes. The left and right arrows pause and step by one tick. The contact buttons pause on the previous or next event, including a withdrawal.

During a match, press **V** for Review. **Save replay** writes the entire session up to the latest live tick, even if you are looking at an earlier point. **Watch saved replay** replaces the example on the title screen. Playback starts at normal speed, shows the recorded side and rules, and leaves your preferences alone. Use **Main menu** to exit playback.

One saved replay is kept. Saving again replaces it. The limit is 30 minutes or 32 MiB, whichever comes first. A damaged file produces a message and leaves the example available. Reopened recordings are read-only. You can still use **Take over** in the current practice session or tutorial.

On macOS, settings and saves live under `~/Library/Application Support/Godot/app_userdata/Misura/`. This build uses `last-match-v14.misura`. Earlier recordings stay in place because the updated physics changes how the same inputs play out. Use 0.8.0 for `last-match-v13.misura`, 0.6.2 for `last-match-v12.misura`, 0.6.1 for `last-match-v11.misura`, 0.6.0 for `last-match-v10.misura`, 0.5.1 for `last-match-v9.misura`, 0.5.0 for `last-match-v8.misura`, 0.4.1 for `last-match-v7.misura`, 0.4.0 for `last-match-v6.misura`, 0.3.1 for `last-match-v5.misura`, 0.3.0 for `last-match-v4.misura` and 0.2.0 for `last-match.misura`.

## Git project

The source ZIP contains an editable tree named `Misura` and the self-contained `Misura.bundle`. From the extracted folder, restore a working repository with history using the following commands.

```sh
git clone Misura.bundle Misura-dev
cd Misura-dev
git remote remove origin
git status --short --branch
git log --oneline --decorate
```

The clone’s initial origin points at the bundle. The game is on `main`. Tag `v0.9.0-alpha.1` identifies this release. The earlier builds and original LINEA Duel design remain in Git history. No external repository was created or pushed.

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

In the Git clone, `./tools/attack_motion.sh` compares attack speed with 0.5.1. `./tools/pressure.sh` compares the original 0.4.0 physics and your working source from the same recorded pose. It leaves the current branch and saved games alone. To check the movement and collision tests with AddressSanitizer and UndefinedBehaviorSanitizer, run `./tools/sanitizers.sh` with a compiler that supports them.

On Linux x86_64, `./tools/native.sh` builds the local library. For the Mac export also run `ZIG=/path/to/zig ./tools/cross-mac.sh` with Zig 0.14.1 before exporting. The two releases share the same native source and extension manifest. The Linux test package can be built with `"$GODOT" --headless --path game --export-release Linux`. Launch `outputs/Misura` beside its PCK and shared library.

See [the design brief](docs/BRIEF.md), [the module guide](docs/MODULES.md), [original 0.1.0 visual comparisons](docs/visual/index.html), [versions and licences](docs/NOTICES.md) and [milestone handoff](docs/HANDOFF.md).
