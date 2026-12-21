# Misura 0.18.0 handoff

[Play and build](../README.md) covers controls, export and installation. 0.14.0 holds a lodged blade to its wound. 0.13 added blood to 0.12.0, which is built on 0.10.0. 0.11.0 is kept as the tag `v0.11.0-alpha.1` and is not part of this line. The [design brief](BRIEF.md) describes the intended duel and the [validation report](VALIDATION.md) lists results and limits.

## Watch the example

The table below is the 0.17.0 example. For 0.18.0 the recording was made again on Linux, where the duel differs from the Mac's; make it again on the Mac with `tools/test.sh` before release and update the table from `game/training/exchange.ticks`.

Choose **Watch example** on a fresh profile. The [recording](../game/training/exchange.misura) uses two Rival controllers and seed 35477. The [event log](checks/trace.txt) has every tick at 240 Hz. Luca is player 0 (blue), Matteo player 1.

| Tick | Elapsed | Look for |
| ---: | ---: | --- |
| 1580 | 6.58 s | Matteo runs Luca through the left lung. |
| 1759 | 7.33 s | He pulls it out, right through. |
| 1801 | 7.50 s | Luca cuts Matteo's sword arm. |
| 2107 | 8.78 s | Matteo runs Luca through the right lung, and Luca goes down. |
| 2224 | 9.27 s | Matteo puts both hands to the sword and drives. |
| 2683 | 11.18 s | Luca twists free. Matteo falls and loses his sword. |
| 3032 | 12.63 s | Matteo is on his feet first. |
| 3613 | 15.05 s | Matteo, down again, takes his sword up. |
| 3791 | 15.80 s | Luca cuts Matteo across the trunk. |
| 5503 | 22.93 s | Matteo cuts Luca's head. |
| 6487 | 27.03 s | Luca passes out. |
| 7800 | 32.50 s | Blood loss ends the duel. Matteo wins. |

`tests/make_trace.cpp` makes the recording: it searches seeds from 34086 for the first duel that shows every moment the injuries scenario checks, and writes where each happens and to whom to `game/training/exchange.ticks`, which `verification.gd` reads. A change to the duel only needs the recording made again.

The pictures below are from 0.6.1. Wounds look the same.

![A blade through the upper arm](visual/wound-through.png)
![Weakened limbs, with the loss of colour](visual/wound-weakened.png)

## What changed in 0.18.0

The user wanted the screen not to move when they turn, controls as intuitive as the deliberate cursor on a 2D plane but with real swings, and cuts at the belly, even a flick with the tip, to be common, as real techniques are. Four control schemes were designed and judged against the code; the user chose the point in your hand with a still camera. Profile 22; recordings from 0.17.0 do not play.

**The point in your hand** (`strike.gd`, `point`; `Adapter.scheme`, now `CLASSIC`, `DELIBERATE` or `POINT`). The marker is the sword's point, kept as a bearing in the world and a height, not as an aim on the body, so turning never moves it. A finger moving slower than 1.5 aim/s is smoothed as in the deliberate scheme; faster passes straight through, so a fast swing is a fast swing. Every tick the scheme sends the plain `Motion` that puts the arm's aim where the point is held, with Fine steering, so the simulation, the opponent and replays know nothing of it. The strike key taps a thrust at once; if the simulation refuses it (`deny`), the marker greys for 84 ticks with the reason. Carried past the sword's reach, the point clamps there and the aim goes past `turn_from`, so the feet come round; that is the only way to turn. A trail shows the last 60 ticks of the point, a faint arc at its height shows the reach before the feet turn, and the forecast line shows where a thrust would go. **Point travel** (0.6× to 1.6×) scales the finger for small trackpads. It is the default; a profile saved before it, with only the old `deliberate` switch, moves to it once (`main.gd`, `restore`). The tutorial keeps the classic controls, and the scripted checks (`--qa`) use them.

**Physics, with no aid that steers the sword:**

- **A stroke made by hand lasts as long as the blade it set moving.** A cut by moving the aim counted only on ticks the aim itself moved, so a quick flick was over before the blade arrived and scored nothing (0 of 540 fast flicks at the belly). It now counts for `tune.carry` (48) ticks after the aim stops (`Fighter::moved`, `stroking`). Walking a still blade into him still never marks him.
- **The edge leads the stroke, for every sword.** The wrist turns the edge towards the way the hand is moving the point once that is faster than `edge_flow` (1.5 aim/s), and towards a flick's stroke; slow aiming leaves it, and it comes back to rest after. `Weapon::hang` is where each sword's edge rests (the longsword 25 degrees off vertical, the scimitar down and forward, as before) and `Fighter::edge` is the turn from there. A straight blade leads with the nearer of its two edges, changing only when the other is nearer by 0.6 rad (`swap`), and no sword's edge turns more than 1.92 rad from rest (`roll`): the forearm goes no further. A stroke by hand turns it at most 0.12 rad a tick (`wrist_turn`, about 29 rad/s), as fast as a longsword with its long cross follows in the hand; a scimitar's flick, set before it starts, turns at 0.24 as before. Built first at 0.24 for everything, the longsword lagged its own edge by up to 113 degrees and the grip test failed.
- **The last of any blade cuts when it moves fast with the edge in front** (`world.hpp`, `tipped`), if less deeply; with the flat in front it scratches. Before, only the scimitar and a strong cut did, a strong cut whichever way the edge faced.
- **Speed costs stamina.** In a stroke by hand the arm pays `arm_cost` (0.7) a second for the square of the point's speed above the slide speed, and above 3 m/s (`arm_rest`) he does not get his breath back. Five seconds of circles at two turns a second leave him below 30; slow guard moves cost next to nothing.

`tests/techniques.cpp` makes cuts from the fencing books the way the point does, from clean starts (nothing is cut on the way to the start of the stroke, the flaw behind the 0.17.0 belly figures). Against a man standing still, 54 placements: the riverso ridoppio opens the belly 20 times at 6 aim/s and 20 at 20 (9 and 0 in 0.17.0), the stramazzone 9 and 10 (2 and 0); most stramazzoni that miss meet his sword arm first, and none opens the ribs. Level cuts (mandritto and riverso tondo) mostly meet his free arm or sword hand. Against the computer, 30 seeds a level, the stramazzone opens it 5 to 9 times against Apprentice and Rival and 1 to 5 against Master, the ridoppio up to 14 against Apprentice and none against Master. Short flicks across the belly from out of line, 180 each: ordinary ones open 18 (none in 0.17.0), strong ones 21 (24, when a strong cut's tip bit whichever way the edge faced). The design had hoped for 11 stramazzoni in 54 and kept the 24; the checks now hold 8 and 20.

**The camera** (`stage.gd`, `follow`). The views over the shoulder and through the eyes keep their own heading. Turning, cutting and leaning never move it, and it reads nothing of the player's own facing. Only when the other man's chest is more than 20 degrees from the middle does it ease toward him, at most 1 rad/s, stopping about 8 degrees short. While he fences it no longer draws back to fit the hands; the eye view is six degrees wider instead. On the ground or without his sword it still does (`frame_hands`, eased in and out over 0.4 s), as the brief asks of a fall: built without it, the hands scenario found an empty hand hanging below the eye view in the example. `tests/camera.gd`.

Tests changed to say what is true now: `scimitar.cpp` (aiming slower than the edge turns leaves it still; fast circles keep it within the forearm's reach), `dynamics.cpp` (the hold is judged once the hand has stopped turning the edge, since in fast swirls it never stops), `clinch.cpp` (his guard comes up over 100 ticks: put there in one tick it is a stroke at 1.45 m whose tip now cuts the scimitar man, and the scimitar drive is given 700 ticks, since from the squarer stance that leaves it takes longer; 0.17.0 does the same from there). `player.gd` (the second interception parries the partner's thrust when it comes: before, it passed only because the blades still lay crossed from the first, and the edge turning into the parry and back now slides them apart; the final lesson's scripted win thrusts 60 ticks into each cycle, where 120 now lost in slot 1). `effects.gd` judged a cut link by the end at its own +y, but the trunk is drawn turned over, so a waist cut in the new seed 90024 read 27 cm below the floor while the drawn end was 14 cm above it. `deliberate.gd` sets the scheme. `tools/test.sh` runs `techniques full`, `point.gd` and `camera.gd`.

**Open question: the wrist in a bind.** After a quick move the wrist brings the edge back to rest of its own accord (0.045 rad a tick), and in a bind that roll slides one blade off the other within about 70 ticks. Freezing the edge while steel touches kept the bind, but it also stopped a longsword cutting in `scimitar.cpp` (0 of 12, from 6), so it is not in. A bind that holds better, without an aid, is still to be found.

Still to come from the design: the strong cut in the point scheme as a real move (draw back with R, then cut fast; the Shift sequence is the deliberate scheme's), and a decision on the free hand, which stays across the chest, so belly cuts are earned by going under the hands or by timing; on the hip, as in sabre and rapier guards, they would be far more common but every opponent would change.

## What changed in 0.17.0

The user found the trackpad controls not to their liking, blades sticky "like a magnet", and asked for physics to decide everything, with nothing helping a player block. The classic controls are the default again (the trackpad scheme stays in the settings, off). Profile 21.

What made blades stick, and what changed:

- **The contact leash is gone.** Any steel contact set `resting` on both fighters, and while resting a fighter's aim could not run more than 5.5 cm or 0.15 rad ahead of the real sword and the sword moved towards it at no more than 1.9 m/s, for about 0.4 s after contact ended. That held a sword to the other's blade or body, and it was also the main block aid: a light touch stopped a cut. It now applies only to a blade lodged in a body (`body.hpp`).
- **Steel glances off steel.** `Patch::settle` cancelled any separating speed after a contact, so blades never bounced or slid away. It now does so only for steel on a body.
- **Real friction, once.** Steel on steel was 0.73 and was applied in each of up to ten solver passes a step. It is now 0.35 (`tune.steel_friction`), once per contact per step; steel on a body is 0.42, also once. Body on body keeps its grip in every pass. Under light steady pressure two blades now slide for about 40 ticks before coming to rest, instead of under 15.
- **No automatic spacing.** Walking in was slowed near the other fighter and the two were pushed apart below about 1.2 m. Both are gone; bodies meet as bodies. Two fighters walking straight at each other can now be run through by a point, by the existing rule for running onto a blade.
- **Turning.** Each fighter used to turn to face the other. Now only a computer fighter does, by its own choice (`Settings::faces`, kept in recordings even though their levels are set to nought). A player turns by carrying the aim past 0.8 of its range, up to 3.2 rad/s at the edge (`tune.turn_from`, `turn_rate`). Under a two-handed drive the driver's body squares up behind the blade as before.
- **A blade cannot hang a body.** The 0.14 hold now bears at most the weight of the part it is in, and once nothing of the wounded man is on the floor it lifts him no further. A hand on a blade holds back up to 500 N (`resist_force`, was 170).

**Leaning, keys, camera and the belly cut.** Q and E lean the body to the left and right while held (commands 11 and 12, `Fighter::leaning` and `tilt`, up to 0.2 of roll in `targets`), about 16 cm at the chest, over in a quarter of a second. To free them, thrust moved to F, draw and pull free to R, reset to Backspace and inspect to I; `Adapter.upgrade` moves a saved profile that still has the old defaults. The shoulder and first-person cameras look where the player faces instead of along the line to the other man, so looking away no longer swings the view round and draws it back. In the deliberate scheme a strong cut aimed low (below -0.35) runs level from the left across the belly instead of the diagonal, which lands on the chest. It seldom opens the belly by itself: from a clean start it opened none of 48 against a man standing still, because his sword hand and free arm guard it. The higher figures first measured for it came from the wind-up cutting his sword arm before the stroke, and the deliberate test that a low strong cut opens the belly passes the same way.

**A wound follows the blade in it.** A lodged blade levered hard tears its channel wider (`Engagement::torn`, since 0.14), and in the example it moves 6 cm through the chest, but the hole stayed where the point first went in. Each passage now also keeps, for drawing only, where the blade crossed the skin when it went in and the furthest it has been worked from there, front and back, in the frame of the link it struck (`follow` and `link_frame` in `wounds.hpp`; kept in `Opening` once it is out). While the blade is in, the hole is drawn where it crosses the skin now; the tear between is drawn as a slit and stays after the blade comes out. It changes nothing in the simulation: a torn wound does not yet bleed more.

Measured over 40 Rival and 40 Master duels: binds last a median of 0.40 s and 0.22 s (0.53 and 0.28 before), the longest 5.3 s (8.0); about as many hits land between Rivals and 11% more between Masters. In the tutorial, turning a prepared thrust aside now takes a firmer move into it, and the lessons say so; the scripted final duel in `player.gd` turns towards its opponent by aim, since nothing does it for it now.

Tests that had locked in the old stickiness were changed to say what is true now: `live_contacts.cpp` (steel slides a while under pressure), `slice.cpp` (a swing can take an arm), `dynamics.cpp` (a foot may stand on a sword rather than shove it; a handover at reach short of the turning zone), `wounds.cpp` (walking onto a point, and a duel with a blade in two parts), `clinch.cpp` (a thrust already in to the guard, and a second hand trailing by up to 8 mm in a harder drive). `tools/test.sh` now checks the blood after the example is made.

## What changed in 0.16.0

A strong cut, asked for by the user for the deliberate (trackpad) controls, so that a player can open a trunk.

- **In the duel.** A flick made while the sword is drawn back and ready (the same draw as a prepared thrust: `Pull`, then `tune.ready` ticks) is a strong cut, a `Swipe` with `Fighter::hew`. Before, such a flick did nothing. While it is on its way the arm drives the blade 1.3 times as fast and 1.8 times as hard (`tune.hew_rate`, `hew_drive` in `physics/body.hpp`), the arm reaches 22 cm into it instead of 4.5 (`hew_reach`), and it costs 12 stamina more (`hew_cost`) on top of the draw. The last of a fast strong cut bites, as a sabre's does (`world.hpp`). A strong cut opens a trunk from grade 0.35 instead of 0.5 (`viscera::open`). `tests/hew.cpp`: a strong cut's point reaches 13.8 m/s against 10.5, costs 20 stamina against 8, and opens a belly at grade 0.42 where an ordinary cut does not.
- **Trackpad controls.** Letting go of the strike with Shift held plans a strong cut instead of a thrust (`strike.gd`): a stroke 1.7 long from out on the sword's side, falling at about 27 degrees across the aim and on past it. The scheme draws the sword back as soon as it may, carries it out to the start, and flicks once the draw is ready; a draw left 200 ticks is given up. A drag still never plans a cut. The help line says so, and `deliberate.gd` checks it with Space and with the click in both slots.
- **Classic controls.** Draw back (Q), then flick once it is ready.
- Against someone standing in guard a strong cut usually meets the hands, forearms or shoulders first (at 5 to 7.5 m/s in practice); the belly opens when the guard is out of the way.
- **Profile 20**, since a flick out of a ready draw now cuts.

## What changed in 0.15.0

Organs, as the user asked: a forceful cut to the trunk with a big enough blade opens it, and what is inside shows. For the eye only for now, but the user wants fighters to pick organs up later and even hold on to someone by the bowel, so it lives in the duel's state with the bodies (`State::viscera`, `native/rules/viscera.hpp`). Nothing in it pushes on a fighter, so duels, recordings and the example are unchanged and the profile stays 19.

- **When.** A cut (not a thrust) to the trunk or the hips, from a sword at least a metre long, of grade 0.5 or more at 1.5 m/s or more, across the front or the side above the pelvis (`viscera::open`). Below 0.20 m above the pelvis it opens the belly; to 0.30 m the upper belly; above that the chest, which needs grade 0.75 through the ribs. At most three a fighter. It is rare between computer fighters: two in 263 Master duels opened anything, both bellies, and no chest in 2000. A fighter cutting with the classic controls can do it.
- **The bowel** is a loop of 28 links 4.5 cm long, both ends held in the wound (`Gut`). It slides out quickly at first, then as its own weight draws it, swings with the body, stays out of the trunk it came from, and lies on the floor with a little grip. Verlet links, twelve passes a tick: about 3 microseconds a tick. A hand can later hold any link, and pulling the loop would pull the man.
- **Drawn.** The gash is a wide opening cut through the trunk's shell along the line of the cut (`wounds.gd`), the inside of the body is dark flesh, and behind it `figure.gd` shows what the gash reaches: coils of bowel behind a belly wound, the stomach and liver higher up, the ribs with the lungs and heart behind them in the chest. Organs sit where `organs.hpp` has them. The lungs swell with each breath and the heart beats, both faster as the fighter weakens and not at all once he is dead. The bowel is drawn as a tube of links and swellings.
- `tests/viscera.cpp` finds a duel that opens a belly and checks that the bowel comes out, keeps its link lengths, rests on the floor, is the same after a seek and in a replay, and its cost. `verification.gd` can pretend a gash of any kind in a captured frame (`GASH`), and the free camera can follow a fighter's pelvis or chest (`FOCUS=4`, `5`).

## What changed in 0.14.1

- **Smooth drops.** The blood is worked out every eighth tick (30 times a second) and the game draws 60 or more frames a second, so drops in the air stood still and then jumped about 15 cm. `Spills::json` now carries each drop on along its path, under gravity, to the tick on screen: a falling drop moves 18 to 19 mm every tick. Nothing in the blood itself changes.
- **Pulling a lodged sword.** The hold from 0.14.0 resisted the sideways part of a pull, so a pull took about 1.6 s instead of 0.86. While pulling, the hold is now at 30% (`tune.seat_pull`) and a pull takes 0.7 to 0.85 s. This changes duels slightly, so the example is again a new one (seed 34194, above), and the profile is 19 so that a recording from 0.14.0 is refused rather than replayed wrongly.

## What changed in 0.14.0

From the user's play: a lodged sword rotated, pivoted and moved in ways the wound could not allow, and seemed to cut new wounds from inside. Over 100 Master duels on 0.13.5 (`lodge.cpp` in the scratch tools, measured in the frame of the torso) a lodged blade turned a median 17 degrees in the body, 61 degrees for the worst tenth and 147 at worst.

- **The wound holds the blade to its line.** Brought back from 0.11.0 (`Hold`, `Seat` and `Channel::settle` / `seated` in `physics/world.hpp`). When a blade is more than 12 mm in, the wound records its line in the frame of the part it is in (`Engagement::seat`). The blade gets about a millimetre of play and bends a little outside the wound, then the flesh holds it there, harder against the flat than against the edge (`tune.seat_*`): levering the hilt turns the whole wounded part, which keeps momentum and spin, instead of turning the blade inside it. A lever strong enough to beat that tears the channel wider and the blade stays where it got to. The flat turns with the body. Now: median 13 degrees, worst tenth 34, worst 69. A curved blade, which cannot follow a straight line in, is not held this way.
- **No spinning.** 0.11.0 spun impaled fighters because each kept turning to face the other while the hold tied them together. A fighter with a blade held in him now does not turn to face its owner, except under a two-handed drive, which turns him square to it as it goes in. The holder still turns normally, as a drive needs. Over the same 100 duels no impalement turns either body more than half a turn.
- **Pulling it out.** While a fighter pulls a lodged blade out he works it along the wound, so the hold is at 30% (`tune.seat_pull`) and a pull clears it about as quickly as before.
- **No new wounds from a blade swung round inside.** From inside a wound the point goes on into the next part only when it moves along its own line (no more sideways than half its forward speed), so a blade levered or pivoted in a wound does not open new ones. Every new entry from inside in those duels is a thrust carrying on into the next part, such as through an arm into the chest; none re-enters the part it is in.
- **Driving.** Both hands rock a straight blade along the line the wound holds it to, so a committed drive meets about half the resistance (as in 0.11.0). The eight drives in `clinch.cpp` still go right through.
- **Left alone, a blade takes longer to work loose**: a lunge about 5.8 s instead of 3.3 s. A pull still clears it in about a third of a second.
- **Profile 18.** Every duel after its first lodged blade plays differently, so recordings need 0.14.0; `last-match-v18.misura`. The example is a new duel, seed 34194 (above). `verification.gd` checks the example's moments where `exchange.ticks` says they are. `regression.cpp` gives the first wound 50 s instead of 40 to end a duel, and `withdrawal.cpp` allows 8% of the time a blade takes to work loose by itself between the two slots. The skill-gap figures below are from profile 17 and have not been measured again.

## What changed in 0.13.5

From the user's play of 0.13.4: blood seemed to avoid the channels until enough had built up to spill over them. Blood landing in a channel cell went straight to the bottom of the groove, and its splatter mark was skipped because the groove already held liquid.

- **Blood lies on top of a channel first.** `pour` puts blood that lands on a channel cell into `perch`, a layer at the level of the stone, which sinks into the groove at about 2% a step plus a little, so most of it is in within a second and a half and all of it within three or four. A stream onto a channel builds a pool across it, which shrinks as the channel fills and runs. Only tiles with something lying on them are visited.
- **Splatter on channels always shows.** Only a drop into a pool on open stone leaves no mark.
- **Drawn.** The floor texture's third channel, the old stain, now carries `perch`, and the paving shader shows it as fresh red liquid across the groove with a wandering edge.

## What changed in 0.13.4

From the user's own duel (seed 6302474, Matteo run through the chest and across the shoulders into the neck cord): as he fell, his head flickered.

- **Trunk wounds no longer open the head.** `opens` in `figure.gd` gave a wound in the chest, hips or shoulders to every part whose joints are all in the trunk, and the head (joint 14) counted. As the head swung across the line of the blade, the slot cut pieces out of it from frame to frame. Only a wound in the neck itself now reaches the head.
- **Runs stay where they flowed.** A run was drawn straight down in the world from the wound, so it slid across a moving part and stood on the head of a fighter lying with his head below the wound. Each mark now records which way was down at the hit, in the frame of the link that was hit (`Mark::fall`, view only), and the session gives it back turned with that link. `body.gdshader` draws the run along it. The head never takes a run from a wound below it.
- `verification.gd` can capture any recording (`TRACE`), from either side (`SLOT`), and the free camera can follow a fighter's head (`FOCUS=3`).

## What changed in 0.13.3

From the user's play of 0.13.2: blood spread too fast, looked dark the moment it landed, and a stream that landed on a channel filled it at once, like a line being traced.

- **Thick layers flow, thin ones creep.** In `flow_floor` the flow out of a cell is scaled by the cube of its depth, as in a viscous film, up to full speed at 1.9 mm on open stone and 0.9 mm in a channel (`Ground::ease`). Fresh blood stays thick and red, moves, and slows almost to a stop as it thins. In a channel it also needs 0.05 mm of head to move, so it travels as a body with a front, at about 15 cm a second, instead of a thin trace racing ahead.
- **A drop lands as a splash.** `splash` spreads a landing drop over a disc up to 12 cm across, wider the bigger and faster it is, so a stream makes a pool on the stone around where it strikes, and that pool shrinks over a few seconds as it drains into a channel close by.
- **Colour follows thickness.** On the floor a thin layer is a dark stain the stone shows through, and it turns red as it thickens past half a millimetre. Fresh splatter marks are a brighter red.
- **The joints** hold in the water model what a 9 mm joint holds, not what a whole 3 cm cell would at 2.4 mm. They are still drawn at full depth.
- In the example, 61% of the blood is in the channels at the end and the rest in the joints, the hollows and the film it leaves; a minute later about 80% has drained into the channels and two minutes later 85%, the rest staying as thin layers under 0.4 mm.

## What changed in 0.13.2

The user asked for blood on the floor to act like water: a splatter where it lands, then running to the lowest point and into the engraving once there is enough of it, leaving only small puddles.

- **Water.** `flow_floor` is the same height-field model, run four times a step, but blood now wets the stone with a film of 0.035 mm (0.01 in a channel) and needs only 0.05 mm of head to move (0.005 in a channel). A pool on open stone runs off downhill into the joints and channels instead of staying as a sheet. The court drains outwards at 8 mm a metre, the joints are 2.4 mm deep, and the stones lean more and sit less unevenly, so few hold water. In the example, about half the blood ends in the channels and the rest in the joints and small hollows (`tests/spill.cpp` reports where).
- **Splatter.** Each drop that lands leaves a mark (`Splat`): a body stretched the way it was going, with spines and smaller drops thrown ahead, drawn by `splat.gdshader` on flat quads just above the stone. A drop into a pool leaves none, and a drop on a mark already there only adds to it. Each mark carries a hash of all the marks before it, so the core sends the view only the new ones, or all of them again after a seek back. At most 8000 are kept; the example reaches that near the end.
- **What the floor shows.** Only liquid that actually stands above the stone, compared with a smoother version of its surface so a small puddle reads as one piece. Stone that blood has run over stays a little darker.

## What changed in 0.13.1

From the user's play of 0.13.0.

- **Holes no longer cut other parts.** A wound is a slot along the blade's line, cut out in the body shader. In 0.13.0 every part of the figure got every wound, so an arm, a shoulder ball, a thigh or the groin that passed through a slot lost a piece. `figure.gd` now records the joints each part's material spans, and `opens` gives a wound only to the parts around its link: a trunk wound opens the chest, hips, neck and the balls of the shoulders and hips; a limb wound opens that limb and the joints at its ends. Runs of blood follow the same rule.
- **Wounds on the drawn skin.** The simulation places a wound on its capsule, which can be a few centimetres outside or inside the drawn shell, most of all on the trunk, which is drawn as an oval. `skin_point` in `figure.gd`, and `Spill::skin` natively, walk along the blade's line to where it meets the drawn shape and put the wound mark, its blood and the drops there. The runs also used the blade's direction as the outward one, so they ran down the far side; that is fixed.
- **Blood in the channels.** The floor no longer paints a film or a stain over whole 3 cm cells. Blood shows wherever the stone is below the liquid's level, within 0.4 mm, so a channel holds a clean ribbon between its walls. The cells are blended with a cubic B-spline over the nearest 16, which rounds the edges of pools. Only pools on open stone wander a little at the edge.
- **Drops** are rounder, stretched by at most three and a half times along their path.

## What changed in 0.13.0

Blood, for the eye only. Nothing in it is read by the duel, so recordings, replays, profile 17 and the opponents are unchanged.

- **Where it is worked out.** `native/view/spill.hpp`, every eighth tick, from the displayed state and the marks alone. `Spills` in `session.hpp` keeps a copy every 960 ticks. A seek starts from the copy before it and plays the duel forward with the blood alongside, so the same tick always shows the same blood however it was reached. `tests/spill.cpp` checks this, that the blood is all accounted for, and that it finds the channels. The whole example takes about a quarter of a second.
- **Wounds.** Each fighter's real loss per second (`score.bleed`) is shared among their open wounds by how bad each is, at 20 ml a vitality point. The heart, aorta, carotids and a deep cut to a limb spurt in time with a pulse that weakens as the fighter does. The vena cava, liver, spleen, kidneys and the head pour. These two kinds lose at least 38 and 12 ml a second on screen, more than the vitality they cost suggests. Other wounds run down the skin and drip. While a blade is still in, it holds most of it back and the rest runs onto the steel. Pulling it out lets it go at once. A stump spurts. After death the flow dies away.
- **Swords.** Red from the point back as far as each went in, or the last 30 cm for a cut. Fresh blood is glossy and dries brown over about a minute and a half (`blade.gdshader`). A quick stroke throws it off as drops. Otherwise it runs to the lowest end and drips.
- **Drops** fly under gravity and air drag and land on the floor. A fast one throws smaller ones ahead of it. They are drawn as one MultiMesh, stretched along their path.
- **The floor** is a 384 by 384 grid of 3.125 cm cells over the middle 12 m. Each cell knows the lowest point of the stone in it: the court is crowned and drains outwards, every paving stone sits a little proud or sunk and leans, the joints are 1.6 mm deep, and a rose is carved into it. The rose has five rings and twelve meandering spokes from the second ring to the edge, with twelve more from the fourth ring, all getting deeper outwards. Blood moves to lower neighbours. On rough stone it keeps a 0.28 mm film and needs 0.3 mm of head to move, so it pools. In the smooth channels it needs far less, so it runs along them like a stream. The paving shader carves the same rose and shows blood wherever the stone is below the liquid's level, so a pool keeps to the joints and channels at full resolution.
- **Bodies.** `body.gdshader` draws up to twelve runs straight down from bleeding wounds, longer as each loses more, glossy while it still flows.
- **Getting it to the view.** Each reply from the core carries the drops, the swords, the wounds and only the floor tiles that changed, as half floats. `main.send` passes every reply's tiles to `view/blood.gd`, even a reply that is never shown. Tests that compare whole replies leave the tiles out.

## What changed in 0.12.0

The user found 0.11.0 broken in play: V-shaped wedges all over the body, a buggy greatsword, impaled fighters spinning, and planned cuts in the trackpad controls that did not work. 0.12.0 goes back to 0.10.0 and keeps only what came after it that worked.

- **Thrusts only with the trackpad controls.** `move` in `strike.gd` no longer turns a drag into a planned cut. A drag while holding aims like any other movement, and letting go thrusts. The classic controls still cut with a flick. The scheme sends ordinary commands, so the simulation is unchanged.
- **Longsword only.** `WEAPON` in `interface.gd` lists one sword and the menu hides the choice. The scimitar is still in the simulation and in the tests. A profile from 0.11.0 that names another weapon is clamped on loading.
- **A wider skill gap.** In `opponent.hpp` the Master keeps just out of reach while measuring, strikes as soon as he is in range instead of waiting there, meets someone who walks into reach, holds a stroke he is too far away to land, and goes in when the other is recovering, winding up a thrust or reeling (`master`). The Apprentice sees 96 ticks late instead of 84 and aims more loosely. The Rival is bit for bit what he was, so the example is unchanged. Over 800 duels a pairing on macOS, Master beat Apprentice in 76% (61% before) and Rival in 61% (55%). Rival beat Apprentice in 63% (56%). `tests/skill.cpp` measures this.
- **Profile 17.** Duels against Master or Apprentice replay differently, so recordings from 0.10 need 0.10.0. 16 belonged to 0.11.0.
- **Tests on a Mac.** The tests ran on Linux before. `deliberate.gd` and `player.gd` loaded the player's saved preferences, so on a Mac where the game had been played they fought with other weapons and failed. `tools/native.sh` replaces the library instead of overwriting it, which macOS punishes by killing Godot. The late checks of the example in `verification.gd` follow the macOS timeline.

### Why impaled fighters spun in 0.11.0

Measured over 100 duels between Rivals with rapiers, 27 of 320 impalements turned a body more than half a turn, and one turned it 19 times. 0.10.0 never went past 64 degrees. The cause is `Channel::seated` together with the automatic turn towards the other fighter in `step_with`. The hold made the blade and the body one stiff piece, so each fighter turning to face the other dragged the pair round, which made them turn again. With the turn stopped while a blade joins them, no impalement turned a body more than 116 degrees and the hold could stay at full strength. Weakening the hold to a tenth also stopped it, but the blade then swivels in the body as it did in 0.10.0.

## What changed in 0.10.0

The user wants to slice a fighter cleanly, with the scimitar only, and found that the blade seemed to turn with the mouse.

- **Going through.** `Weapon::slice` is the slowest swing that does it, 0 for never. In `Patch::mark` a fast swing with the edge in front starts a `Slice` in place of a contact. `follow` in `world.hpp` watches the blade each substep. Once its line has crossed the middle of the link, or half the radius of a limb, the link is in two. Otherwise it was a deep cut.
- **Coming apart.** `native/rules/sever.hpp`. `locate` turns a link and a distance into a part, `sever` takes it off. `Fighter::lost` keeps the level and the length of each stump. `remains` in `body.hpp` is the joint set for a body that has lost something. A whole body never runs it.
- **Pieces.** `native/physics/pieces.hpp`. A few points with their own joints, floor and wall. They do not touch the fighters or each other.
- **Drawing.** `game/view/parted.gd` ends each mesh with a plane and draws the piece with copies ended from the other side. It reads only the displayed tick.
- **Edge.** The sabre used to turn its edge towards the last wind-up. Now it stays down and forward while the hand aims, and only a stroke turns it.
- **Picking up a sword.** `native/rules/fetch.hpp`, with opponents doing the same. `Dynamics::closing` draws the grip into the palm. This is the only change for two longswords.
![Reaching for the sword with the hand that is left](visual/sword-on-the-ground.jpg)

- **Profile 15.** Recordings from 0.9 need 0.9.0. The last duel is kept under a new name.
- **Balance.** `slice` in `arms.hpp` is the number to change. At 2.5 m/s the scimitar won 85 of 100 duels against the longsword, at 5.5 it won 57. It is 4.2.

## What changed in 0.9.0

The user had a duel where an opponent dropped to his knees, his sword arm failed and he walked the blade in with both hands. He wants that as something players choose, and injuries that change how a body behaves.

- **The drive.** `native/rules/clinch.hpp`. `clinch` decides each tick whether the moment is there, closes the second hand, and sets `commit` from Advance. `counter` answers a shove or a twist with equal and opposite pushes. The constants are together in `profile.hpp`.
- **Both hands.** `Dynamics::paired` adds a second grip constraint. If the sword arm has failed, the other hand takes over there and then.
- **Kneeling.** `Dynamics::kneel`. A sunk figure buckles over planted feet, folds its shins and stays up until `vigor` drops under about .15.
- **Injury poses.** `ail` eases in how each group of organs hurts. `targets` turns that into a lean, a side, a hanging head, breathing, coughing and a free hand on the wound. `walk` shortens the steps.
- **Second wind.** `Vitals::surge` and `clot`. Bleeding flows at 40% while it lasts.
- **Opponents** use both sides of it. Better ones take the chance more often and read it more truly.
- A spine limit in `targets` keeps stacked leans from asking for an impossible pose.

## What changed in 0.8.0

The user asked for a one-handed scimitar that cuts sharp, hard and fast.

- **Weapons.** `native/combat/arms.hpp` is the table. `Settings::arms` has one bit per player. The grip and guard sit at the same share of every blade, so the solver only needs the length. The longsword is bit for bit what it was, and recordings from 0.7 still open.
- **Edge.** `Fighter::edge` turns the sabre so that its edge faces the way back during a wind-up and leads in the stroke. `Patch::mark` grades a cut by how well it leads.
- **Deep cuts.** `slash` in `wounds.hpp` follows a hard cut inwards and hurts the organs it meets.
- **Opponent.** With a sabre it plays closer, winds up, steps in with the cut and follows with a backhand.
- **Drawn blade.** The solver uses a straight line from grip to point. The drawn edge bellies up to 5 cm past it, so it can sink slightly into what it touches.

## What changed in 0.7.2

The user likes the deliberate controls but found the aim slightly jittery. The aim followed every raw pixel from the trackpad. `settle` in `game/strike.gd` now ignores movement under 1.5 pixels and smooths the rest in two stages, less as the finger speeds up. `TREMOR`, `STEADY` and `QUICK` tune it. Only input and drawing changed.

## What changed in 0.7.1

The user plays on a trackpad and found accurate swings very hard. In the classic scheme a slide of .30 aim in 120 ms always fires a swipe.

- **Deliberate controls.** `game/strike.gd` keeps an aim and a drag, and sends ordinary commands. Fine steering stays held, and a cut is one flick between releasing and pressing it. The simulation, tuning profile and replay format are unchanged.
- **Preview.** `native/combat/forecast.hpp` sweeps the arm's own target pose over a copy of the fighter. Session command `P` returns it. `plan` in `interface.gd` draws it.
- **Input.** A reset now always takes effect before anything sent after it.
- **Waiting for feedback.** Aim gain, drag length and wind-up speed are constants at the top of `strike.gd`.

## What changed in 0.7.0

- **Organs.** `native/combat/organs.hpp` holds 19 ellipsoids and tubes in a table: centre, half size, the length of cut that ruins the part, loss per second and pain. `Anatomy` places them on the live skeleton. `Anatomy::cut` intersects the middle and both edges of the blade exactly. They never collide and are never drawn.
- **Cost.** Checked once a tick, only for a blade inside the torso, neck or head. 0.34 microseconds on the Linux VM, against 12.7 for a whole tick.
- **Harm.** `reach` in `wounds.hpp` counts only new length of cut. 35% of the loss starts at once and the rest when the blade comes out.
- **Failing.** `ail` turns harm into blood flow, breath, pain and one number, `vigor`. Below .42 the figure sinks and struggles on the floor. Above .56 it can rise, more slowly the weaker it is. Below .10 it passes out and drops the sword. Damaged lungs also cap the stamina.
- **Spine.** A cut chest cord takes the legs, and a cut neck cord takes the arms as well. The brain and upper spine drop the figure at once.
- **Lost swords.** A blade whose owner has lost it is drawn out by the fighter it is stuck in. See the end of `Channel::solve`.
- **Grading.** `Injury::Critical` and `core_sensor` are gone. A thrust is `Point` until it reaches something.

## What changed in 0.6.2

The user saw the sword turn around the hand and lose its angle after a spin. Three causes, all in `native/physics/body.hpp`.

- **Turning about its own length.** Nothing held the edge. `hold_edge` now turns the guard back to where the palm holds it, at no more than 26 rad/s, weaker with a weak grip. It sets the turning speed from the last substep and never adds to a spin.
- **Folding at the wrist.** Only the aim had a limit, not the sword. `joints` now keeps the angle between forearm and blade under 70 degrees (`tune.wrist`). It eases back at 1.5 m/s when a contact has forced it past, and is left out of the final polish so it cannot throw the body.
- **Cutting through the hand.** When the aim jumped, the target went in a straight line through the grip. `prepare` now swings it through an arc.

A dropped or limp sword is still free. `grip()` in `tests/dynamics.cpp` covers swirls and hard flicks.

## What changed in 0.6.1

- **Only attacks wound.** `Patch::mark` needs an outgoing thrust or lunge, or someone running onto the point at 3.4 m/s or more. Cuts are judged by the motion of the arm, without footwork. Before this, walking into a still fighter wounded them in 164 of 180 trials.
- **Slim blade.** The collision radius fell from 14 to 7 mm. The drawn blade is flat, 33 mm wide at the guard, and tapers to a point. The edge is held 25 degrees off vertical.
- **Resistance.** `Channel::prepare` applies 340 N over the first 22 mm, then a force that grows with the length inside. Going back over an open channel is easier.
- **Wounds.** `Impact::flat` records the direction of the edge. The shader cuts an ellipse of 21 by 3 mm once the blade is out, and cuts are thin gashes along the motion.
- **Distance.** Walking slows inside about 2 m. Lunges do not. The AI now counter-attacks when it is crowded.

## What changed in 0.6.0

- **Heavier swords.** 2.1 kg, up from 1.25 kg, with stronger damping. While a blade is touched or caught, its aim can run only a few centimetres ahead of it. Separating contacts keep no rebound speed. See `BodyState::prepare`, `integrate` and `Patch::settle`.
- **Entry.** `Patch::mark` lets a point in when it closes along the blade at 0.55 m/s or more and meets the surface steeply enough. The pair stops colliding at once. Sideways, slow, shallow and edge contacts stay solid.
- **Passage.** `Channel` grips across the blade and drags along it, more on the way out. It only removes relative motion. One blade can hold four regions.
- **Wounds.** `native/rules/wounds.hpp` sets the loss and wear. `wither` drains strength towards the limit and spreads part of it to the neighbours. No single hit can take the last point of vitality.
- **Balance.** A hit sets `shaken` and `lurch`. Muscles stay on and the feet follow the body.
- **Getting clear.** A steady pull loosens the blade over time. A blade left for 2.5 s is pulled automatically, and a fighter who is pulling shoves the other off.
- **Holes.** `game/art/body.gdshader` removes the channel from every part it crosses.

## Next

Agreed with the user, in this order unless the user says otherwise.

- **Edge leads the swing** (agreed): the wrist turns the edge into the direction of each movement, with a wider wrist range, for every sword.
- **Low-poly hands and fingers** that grip the handle and follow the wrist and the edge (agreed).
- **Organs to hold.** A hand closing on a link of an opened bowel, carrying it, and pulling on the man it hangs from; then other organs. See 0.15.0.
- **The rapier**, from 0.11.0, without the greatsword, the chops or the wedges. The hold it relies on is in (0.14.0); the rapier's springy blade bent more in 0.11.0 (`flat`).
- **A wider skill gap.** Master beats Apprentice in 76% of duels. The aim is about nine in ten. In the duels he still loses he usually wounds first, then takes one deep cut later. He does not yet defend.
- **Bones** that stop or turn a blade.
- **Getting up like a person.** Kneeling exists now, so start from there. Roll to the front or side, push up on a hand or elbow, bring a knee under, plant the other foot, then rise and step. Use target poses for the existing muscles, and move on only once the hand, knee or foot carries load. `vigor` and limb strength should decide how hard each stage is. At present a fallen figure rises evenly through its legs at about 0.3 m/s.

Recordings use input format 1, tuning profile 22 and `last-match-v22.misura`. Older versions remain as Git tags.
