# Misura · Handoff

## 08 · Misura 0.3.1

Sustained pressure used to transfer the height difference between a requested and a blocked hand to the whole fighter. A second correction could also separate the players vertically. Movement, velocity and separation now stay on the courtyard plane. The solver can move the wrists independently and checks the proposed motion for new contacts. The walk cycle follows the accepted travel and switches support feet through a moment with both feet down.

The [grounding checks](checks/grounding.txt) cover the original failure, both player slots and Continuous Duel. The [Mac check](checks/misura-mac.txt) measures the visible soles against the paving. The bundled recording and new saves use tuning version 5. Keep 0.3.0 for replays made with tuning version 4.

## 07 · Misura 0.3.0

Build and run from the [README](../README.md). The [validation notes](VALIDATION.md) describe the regression cases. In the example, the first crossing occurs at tick 140. Matteo now scores at tick 844 while the blades are in contact. The earlier result at tick 1128 came from skipping a valid contact. Use the previous release to view the original saved replay. The new example and new saves use tuning version 4.

Both fighters now bring the free hand in front of the torso. The simulation sends joint positions to the renderer and uses them to track contact. The tutorial consumes recorded gesture and contact events. Short inputs persist through a frame and retries establish a new starting point. Tests include free arm contact, both slots, genuine and missed interceptions, and takeover during a move.

## 06 · Misura 0.2.0

Open `game/project.godot` in the extracted Misura directory. See [the README](../README.md) for build and launch commands. The supplied Git bundle was verified against its source before work began. The original six commits and three tags remain in the history. Current Mac exports use `outputs/Misura-macOS.zip`. No earlier installation or preferences are required.

Launch with `"$GODOT" --path game` after compiling and importing. **Watch example** opens `game/training/exchange.misura`. **Save replay** records the current session and **Watch saved replay** reopens it after a restart. Load tests cover both slots, recorded AI commands, continuous and points rules, reverse seeks, invalid commands and a damaged file. See [validation](VALIDATION.md) for Mac checks.

The next playtest should cover real mouse and trackpad input, a longer replay, audio, and frame pacing on both architectures. Keep the original recording fixtures available for comparison.

## Original milestones

Entries 01–05 below describe the source as delivered at `handoff-0.1.0`. Paths, file names and test platforms refer to those revisions.

## 01 · First exchange

Project `game/project.godot`. Run `tools/native.sh`, `godot --headless --path game --import`, then `godot --path game res://plain.tscn`. The side camera and two solid models remain available independently. Move in with W, use a light mouse correction while holding left click, and retreat with S. R restarts. Esc exits.

Checked the engine bridge on Linux, scoring and draw thresholds in both positions, independent motion import and a rendered opening. The initial four AI runs exposed occasional stalls, excessively long rounds and stuck poses during contact. Continue with the courtyard, animation, menu, training, replay, adversarial input and solver tests.

## 02 · Courtyard and character pass

Run `godot --path game res://test_view.tscn` with SHOT set to a writable absolute folder for a camera check. Source geometry lives in `game/view` and the spatial shaders in `game/art`. The side view revealed upper sleeve overlap. The first close view clipped into the collar. The revised cameras hide the near upper body while preserving the solved hand, blade and cuff. Remaining work includes menu integration, trials and reviewing transitions in motion.

## 03 · Offline game and diagnostic runs

The interactive entry is `game/main.tscn`. Launch with `godot --path game`. Select Tutorial or Practice on the title screen. Use `CASE=smoke godot --headless --path game -- --qa` to exercise the application. Run `tools/test.sh` after building. Logs and deterministic exchanges are under `docs/checks`.

The contact-plane solver was extended to resolve multiple normals and angular motion. A body-coordinate sign error uncovered by the reversal case is fixed. Matched runs now complete on both policies. The visible release on death follows a further constrained path. Next, validate the export, package the kit and inspect the final footage.

## 04 · 0.1.0 offline alpha

Use `game/project.godot` from the extracted repository, or open the packaged application. The working root for this pass was `/workspace/scratch/dd4cbeb6d67d/LINEA`. The Mac export is `outputs/LINEA-Duel-macOS.zip` and the delivered copy is `../dist/LINEA-Duel-0.1.0-macOS.zip`. The two MP4 files under `../dist` are silent game captures, 960 by 600 at 24 fps.

The source ZIP includes a Git bundle. Clone the bundle to recover the history, then follow the build section of README.md. The separate module kit exports the native sources and tests, independent example, Godot consumers and module documentation. Its paths match [MODULES.md](MODULES.md).

The final checks cover result priority, per-slot controls, moving contact, replay restoration, scoring substitution, 100,000 contact comparisons, paired AI runs, delayed inputs, training and effects. The Linux export and Mac data were exercised with a Linux executable. Both Mach-O slices and the nested library passed an offline package audit. See [VALIDATION.md](VALIDATION.md) for the unverified work.

To regenerate the two captures, set SHOT to an existing absolute output folder and TRACE to the absolute path of `docs/checks/exchange.linea` or `docs/checks/behind.linea`. Launch `CASE=clip godot --path game --resolution 960x600 -- --qa` for the first and `CASE=end godot --path game --resolution 960x600 -- --qa` for the second. The output uses numbered PNG frames. Encode at 24 frames per second. The exchange includes the onset at tick 140, the blocked swipe at 412, a draw and cancellation at 513 and 590, the check at 687, redirection at 780, a stopped return near 827 and first blood at 1128. The second sequence records death at tick 176 and plays the deciding motion back at quarter speed.

Next, run the Mac playtest protocol on real hardware. Prioritize control latency, hand transitions, torso and limb surface alignment and visual polish. Keep the reference capture camera and tick fixed when changing the rig.

## 05 · Source handoff

The first clean Linux editor import originally finished scanning and then aborted. The native build now registers the extension before that scan when the local list is absent. A fresh import and a headless run through pause, review and practice takeover passed with the list in place. This change affects setup only. The packaged game and captures correspond to the same game code.

From the extracted source archive, run `git clone LINEA.bundle LINEA-dev`. Enter `LINEA-dev` and follow the build steps in README.md. For the standalone example, open `Slide-only` from the module archive and run `./run.sh`. The next platform check is a fresh Apple Silicon and Intel launch using the Mac package.
