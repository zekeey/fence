# Build Misura from the ground up

You are building **Misura**, a realistic one-on-one sword duel for macOS, from scratch. A previous version exists in this repository; treat it as a source of lessons and reference measurements, not as code to keep. Everything below is what the player has asked for over the life of that version, distilled, plus the design principles that came out of what went wrong.

---

## 1. What the game is

- Two human fighters duel in a stone courtyard. One continuous fight; **it ends only when a fighter dies** (or both, a draw). Wounds, blood loss, fatigue and damaged limbs carry through the whole fight.
- It should look and feel like **real fencing and swordfighting**: real guards, real cuts and thrusts, real measure (distance) and timing, real consequences.
- **Physics decides everything.** No hidden assists of any kind: no aim magnetism, no sticky blades, no automatic blocking, no auto-facing, no auto-spacing, no lock-on, no scripted outcomes. If a parry works, it is because the blades met and one turned the other.
- It is gory on purpose: blood, open wounds, an opened belly with organs, all physically grounded.
- It must stay light: smooth on an Apple-silicon Mac, deterministic, replayable.

## 2. Non-negotiables (the player has asked for each of these explicitly)

1. **No hand-holding.** "Let physics be the judge of everything; remove any handholdy mechanics to help players block."
2. **Blades are not sticky.** Nothing holds a sword to the other blade or body "like a magnet". Steel glances and slides off steel with real friction.
3. **No auto-facing, no auto-spacing.** The player turns his own body. The computer opponent may turn by its own choice, as a player would.
4. **The screen does not move when the player turns around.** It must not swing, slide or zoom out when he looks away, cuts or leans. The opponent must stay findable without the camera locking on.
5. **Q and E lean** left and right.
6. **Controls are intuitive on a 2-D plane** (trackpad and mouse): the "cursor on a 2-D plane" idea made the most sense to the player. But swings must be easy to make; the previous aim-only scheme made cutting "almost impossible", and the later "cursor is the sword's point" scheme was disliked.
7. **The chosen direction for controls: guards and named cuts.** The cursor chooses a guard; short, legible directional motions perform real named techniques (e.g. mandritto, riverso, fendente, montante/sottano, tondo, stramazzone/tip cut, a slicing Schnitt), with a thrust and a lunge. The technique is executed by the physical body and arm, not animated; the outcome is decided by physics.
8. **Cutting the stomach must be a real, common technique when done correctly** — including a quick flick with the tip at the belly (a stramazzone / sabre tip cut), a rising cut under the opponent's hands, and a draw cut at close range. Measured from clean starts, not by luck.
9. **A strong cut** exists: drawn back and delivered harder and faster, at a stamina cost.
10. **Low-poly hands and fingers** that really grip the handle, with grip changes that follow the wrist; **the sword rotates in every way a human swings one**, and **the edge leads the swing** (the wrist rolls the edge into the direction of motion).
11. **Nothing is hard-coded to specific body areas.** Wounds, bleeding, organ exposure, falling, wound-holding all arise from a general model. Hand-tuned special cases are allowed only for the commonest tricky cases, and only on top of the general system.
12. **No sword plate / inset diagram** on screen (it was added and removed).
13. Never remove a working feature to fix another without saying so.

## 3. The human body (the core of the engine)

Build a **genuine articulated-body physics engine for humans**, not a ragdoll with animations.

**Skeleton and joints**
- Human proportions and masses (pelvis, lumbar and thoracic spine, neck, head, clavicles, upper arms, forearms, hands with fingers, thighs, shins, feet with toes), segment inertia from anatomical tables.
- Anatomical joints with realistic ranges and stiffness: ball joints at hip and shoulder, hinges at knee and elbow with limits, wrist with flexion/extension and radial/ulnar deviation plus forearm pronation/supination, spine segments that bend and twist, ankle.
- Solve at a fixed rate (240 Hz worked) with a stable constraint solver; deterministic across runs and machines (fixed step, no fast-math, controlled floating point).

**Muscles and control**
- Joints are driven by muscle-like actuators with force limits, speed limits and fatigue. Strength falls with wounds, blood loss and exhaustion.
- A balance controller (centre of mass over support, ankle/hip strategies, stepping strategy) so fighters stand, shift weight and recover — and fail to recover when pushed hard enough.
- **Gait** emerges from the controller: walking, stepping in measure, passing steps, lunges with a real planted front foot, retreats, circling. Movement takes time to start, stop and reverse; a planted foot pushes on the floor, a free foot swings, and contact can interrupt either.
- **Falling, tripping, kneeling**: a foot caught on the other's foot or a lost balance trips him; a cut leg or blood loss buckles a knee; fighters go down to one or both knees, fall, try to get up, crawl, can still aim and thrust from the ground.
- **Disarming**: grip strength is a physical force in the fingers. A hard beat, a twist in the bind, a cut hand or a failing arm can tear the sword out of the hand. A dropped sword is a physical object that can be picked up (kneel, reach with a hand that still works, rise — 2-3 s, vulnerable).
- **Holding wounds**: the free hand reaches to press a bleeding wound when the body can spare it (it slows bleeding a little, costs the use of that hand). Fighters curl around belly wounds, guard a wounded side, limp on a damaged leg, labour for breath with a punctured lung, cough. All of this from the injury state, not from per-wound animations.
- Both hands can take the sword (two-handed grip, a two-handed drive into a downed man), and a hand can seize the opponent's blade, at a cost to the hand.
- Leaning (Q/E) moves the torso, shoulders, arms and sword together, within balance.

**Anatomy for damage** — layered and volumetric, so wounds are procedural:
- Each segment has tissue layers: skin, fat, muscle, bone, and within the trunk, the organs (heart, lungs, liver, stomach, intestines, kidneys, spleen, major vessels; brain and upper spine in the head and neck).
- Represent layers and organs as volumes in segment space (signed-distance shapes or simple meshes), so any blade path can be tested against them anywhere.
- A vascular map: major arteries and veins (carotid, subclavian, brachial, radial, femoral, aorta, vena cava…) as curves through the volumes, so bleeding rate comes from what a wound actually crossed.
- Organ function feeds the body: lungs → breath/stamina, heart and vessels → blood pressure and loss, brain/upper spine → instant loss of control, limbs → strength per limb. Strength drains toward what the wounds allow over seconds, never all at once.

## 4. Weapons and contact

- Swords are rigid bodies with real geometry: blade profile, edge(s), point, flat, fuller, guard, grip, pommel, mass and balance point. Offer at least a longsword, a rapier (thrusting; it must **not spin** when lodged), a scimitar/sabre (curved, keen, cuts cleanly) and a greatsword (heavy, two-handed; it was badly bugged before — test it as well as the others).
- **Cut vs. scratch vs. pierce is decided physically**: the edge must lead (edge alignment), relative speed and pressure along the edge, the blade's sharpness, draw (slicing motion along the edge), and what tissue lies under the contact. The tip can cut when it moves fast with the edge leading. A flat contact never cuts. A slow or still blade does not wound by being walked into.
- A fast stroke keeps cutting while the blade is still moving, even after the hand has stopped (the previous version ignored fast strokes — "the faster you cut, the less you cut" — a bug to avoid).
- Steel on steel: contact with realistic friction, glancing, binding and sliding; parries happen by blades meeting and deflecting. No leash, no hold.
- **Penetration**: a point enters if force and angle allow; it then runs along a **wound channel**. A lodged blade is held by the tissue along its own line: it cannot swivel, pivot or translate in ways inconsistent with the puncture; levered hard it **tears the channel wider** (and the wound shows it); it cannot cut new wounds from the inside out on the outer surface; pulled, it comes out along the channel (faster while being worked). A blade can pass right through (an arm and the body behind it). A blade cannot lift or hang a body.
- Severing: a hard, clean cut can take part or all of a limb or the head, with a stump, a separate physical piece and a cut face.

## 5. Wounds, blood, organs — one framework

These must be one consistent system driven by the damage model, not separate effects.

**Wounds**
- A wound is an **actual change to the body's geometry**, not a decal floating over it: a hole or slit cut into the skin and into the layers below, with raw edges, the inside visible through it.
- It is attached to the tissue it is in and moves with it exactly — no sliding over joints, no drifting relative to the body, no glitches at shoulders, armpits, groin or where limbs meet the trunk (all were bugs before).
- While a blade is in, the opening is where the blade actually crosses the skin; if the blade has worked sideways, the tear between stays.
- Cuts open along the cut line and gape with tissue tension; punctures close somewhat once the blade is out.

**Blood**
- Bleeding rate from what was cut (vessels, organs, muscle), with arterial wounds spurting in time with the pulse and weakening as pressure drops; venous wounds pouring; small cuts oozing. Particularly bloody places pour.
- Blood runs down the skin from the wound, following gravity in the body's current pose, staying on the parts that move with the wound; it dries and darkens over time.
- Blades get coated and drip; the coat follows how deep and how recently the blade went in.
- Drops are physical (ballistic, splash into smaller drops, splat on contact) and rendered **smoothly at display rate**, not choppy.
- **The floor is a cheap, honest liquid simulation** (a height-field shallow-water model is enough): the courtyard is paved with **engraved channels and joints** (a carved rose pattern worked well). Blood lands as a **thick, bright red layer** — even when it lands right on a channel, it first splatters **on top of** it — then, like water, finds the lowest point, flows into the engravings and runs along them like a river, spreading in a complex pattern, leaving only small puddles and a thin film. Not too fast. Colour by thickness: thick is red, thin is darker and more transparent.

**Opened trunk and organs**
- A large, forceful cut across the belly, flank or chest with a big enough blade **opens the trunk** — decided by the damage model (depth through the abdominal wall, length of the cut, which layers were cut), anywhere along the trunk, not at fixed spots.
- What is exposed depends on where: intestines that spill out and hang under their own weight (a physical chain of links anchored inside, colliding with the body and the floor), a liver or stomach, ribs and **lungs that expand and contract with breathing**, a **heart that beats**.
- The organs are physical objects in the duel state so that later **players can pick them up and even hold a player by his intestines**. Design the grab/hold interface now (a hand can attach to an organ link; forces flow both ways).
- All of it lightweight: a few dozen links, simple meshes, no per-vertex soft bodies unless cheap.

## 6. Controls

- **Scheme (to build): guards and named cuts on a 2-D plane.**
  - The cursor's resting position selects a guard (high, middle, low; inside, outside; hanging guards). The guard is a real arm and sword posture the body moves into physically.
  - Short directional motions perform named techniques from that guard: descending, rising, horizontal and diagonal cuts from either side (mandritto, riverso, fendente, sottano/montante, tondo, sgualembrato), the tip cut to the belly (stramazzone), a slicing draw cut close in, thrusts from each guard. The technique sets the intended path of the hands and point; the body executes it with real muscles; the result is decided by physics (it can be parried, it can miss, it can catch).
  - A strong cut (drawn back, harder, dearer), a thrust key, a lunge, a draw-back / pull-free key, WASD in the fighter's own frame, Q/E lean, fine steering for small adjustments, the two-handed drive and the blade seizure in a clinch, picking up a sword.
  - Turning the body is the player's own choice (a key or the cursor carried to the edge) and never moves the camera.
  - Show what the player is about to do and why an action was refused (never drop an input silently).
- Keep a **classic** fallback (mouse steers; a flick cuts; keys thrust and draw), rebindable keys, a wheel option, a sensitivity and a trackpad "travel" setting, and migrate old saved settings.
- The tutorial teaches the scheme step by step, including measure, the belly cut and the tip cut.

## 7. Camera and presentation

- Cameras: first person (the player's usual choice), over the shoulder, side, elevated, wide, and a free orbit in review.
- First person and over-the-shoulder: the view holds still when the player turns, cuts or leans; when the opponent drifts out of a central zone it eases toward him slowly (≤ 1 rad/s), with no zoom. The eye is smoothed so stumbles do not shake it. The hands stay in frame by framing, not by pulling back.
- Plain, readable figures (the two fighters in distinct colours), a courtyard with paving, plants, columns; a HUD with vitality (VP) and loss per second, stamina with reserve, event banners (Scratch, Cut, Pierced, Lodged, Run through, Withdrawn, organ names, failing limbs), hit markers that can be persistent, brief or off.

## 8. Game structure

- Start duel, match setup (difficulty, protection/armour, handling, camera, side, weapons for each fighter), a tutorial of interactive lessons, practice (stationary partner, drills, moving contact, three AI levels, muscle-release toggles for self and partner), a recorded example duel that shows off every system, and review: pause, scrub, seek backwards and forwards, orbit camera, timeline, saved last match.
- Computer opponents at several levels use the same body and the same controls as the player (no cheats); they choose to face, to attack, to defend, to pick up a sword.
- Deterministic replays: record inputs, not results; checkpoints for seeking; a version number that refuses recordings from other physics versions.

## 9. Engineering principles (learned the hard way)

1. **Layers with clean seams**: anatomy data → physics (bodies, joints, contacts) → muscles and balance → techniques and AI → damage model (tissue, vessels, organs) → fluids (blood on skin, drops, floor) → rendering. The view never changes the simulation. Each layer has its own tests.
2. **General first, special cases last.** Wounds, bleeding, organ exposure, falls and wound-holding work everywhere from the model; special-case only the commonest tricky spots, documented as such.
3. **Measure from clean starts.** Every claim ("the belly cut opens 30% of the time") comes from a scripted harness that starts the technique cleanly, against a still opponent and against each AI level, with many seeds. A previous figure turned out to come from the wind-up cutting the arm first.
4. **Every reported bug becomes a test** (visual or numeric): a sword spinning when impaled, wound marks on the head when the trunk is hit, blood runs sliding over shoulders in a fall, wounds floating over the body, the blade drifting from its puncture, blood avoiding channels, choppy blood, the screen swinging when turning, sticky blades, a lodged blade lifting a body.
5. **Never ship or merge half-built work.** Finish a feature, run the whole suite, review it adversarially, then commit. Do not let a second agent finish the first one's work without the full context and the bug list.
6. **Test on the target machine** (macOS, Apple silicon) — recordings and checks made elsewhere must be remade on the Mac.
7. **Performance budget**: the whole simulation and the effects together must hold the display frame rate; blood and organs must be cheap (fixed-size pools, height fields, link chains).
8. **Tell the truth in docs and messages**: what works, what was measured, what is not done.

## 10. Order of work (suggested)

1. Anatomy data and the articulated body with joints, muscles and a balance controller; standing, stepping, walking, falling, kneeling, getting up. Tests for each.
2. Swords as rigid bodies in the hands, grip forces, hands and fingers; contacts steel–steel and steel–body with friction; disarms.
3. The damage model: tissue layers, vessels, organs; cut/scratch/pierce from physics; wound channels and lodged blades; severing.
4. Wound geometry on the drawn body; bleeding, runs on skin, drops, blade coating; the floor liquid with engravings.
5. Opened trunks and physical organs (with the grab/hold hook).
6. Injury behaviour: holding wounds, guarding, limping, breath, collapse.
7. Controls: guards and named cuts, strong cut, thrust, lunge, lean, turning; the camera that holds still.
8. AI levels on the same controls; tutorial, practice, example duel, review and replays.
9. A harness and a visual check for every item above, and a technique table (belly opened per technique, per opponent).
