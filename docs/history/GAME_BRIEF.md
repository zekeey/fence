# Misura: brief for a design document

> **Out of date in part.** This describes commit `049891f`. Since then the left button swings from any way round him, Q is a quick thrust, E held is a lunge with three
> marks, a blade that goes in is held there till it is pulled out, and the foul acts are on F (shove, hilt or kick by where you aim; the sword torn away after a perfect parry) and R (dust). Wounds now take something from a man by where they are (see the README). The beat of section 5 is gone too:
> nobody keeps time, and blow upon blow makes an exchange that quickens both. The [README](../../README.md) has the current rules.

This is for an agent who has not seen the project. It describes the game as it is built today, what the player has asked for, and what is still open. Your job is to turn it into a design document that a programming agent can build from. [Section 9](#9-what-to-hand-back) says what that document should contain.

All numbers come from the code on branch `misura-three-weapons` (commit `049891f`). "The player" is the owner of the project, who play-tests it. "You" in sections 2 to 6 is whoever holds the mouse.

## 1. The game in short

Misura is a one-on-one sword duel for macOS, fought to the death against the computer in a stone courtyard, 11.6 m square.

- **Weapons:** sabre, épée and rapier. Each has its own stance, guard, parries and attacks, taken from period fencing books.
- **Skill:** aim, timing, distance, and reading the opponent.
- **Outcomes:** fixed rules decide them. There are no dice, and the same action gives the same result.
- **Movement:** hand-authored animation. The blade really has to reach the body for a blow to land.
- **Length:** a duel between two equal computer fighters lasts about 20 to 35 seconds.

The core loop: keep your distance, draw an attack or a mistake out of the opponent, parry on the correct side, and answer before they recover.

## 2. Controls

| Input | What it does |
| --- | --- |
| Move the mouse | Aim. The sword's point follows the cursor, slightly behind it |
| Press left | Draw back for an attack on the side of the opponent you point at |
| Move to another side while holding left | Feint: the attack changes to that side |
| Release left | Strike |
| R | Quick thrust to the exact spot you point at |
| Q, then R | Draw back for a lunge, then release it. Q again cancels |
| Hold right | Parry on the side of the opponent you point at; pointing at their middle parries thrusts and lunges |
| W A S D | Step |
| Space + W A S D | Skip about 1 m that way; backward if no direction is held |
| W + Space, then R | Running lunge |
| Z, X | Lean left, right |
| C, B | Crouch, kneel |
| Hold G | Pick up your sword |
| V, T, H, Esc | Change view, slow motion, show help, pause |

- **Sides:** attacks have six: above, upper left, upper right, left, right, below. Parries have the same six plus the middle.
- **Side selection:** the side is the direction from the opponent's chest to the cursor. While left is held, only the player's own mouse movement changes it.
- **Facing:** you turn toward the opponent automatically. Switching off "Always face him" in the menu leaves the turning to the arrow keys.
- **Buffering:** an input pressed too early is remembered for 0.44 s.
- **Views:** over the shoulder (default), first person, side, and from above.

## 3. What the screen shows

Most combat information sits on the opponent and moves with them.

- **Red mark** on a ring around them: the side their attack is coming from. It fills as the blow gets nearer. Point there and hold right to parry.
- **Gold arc:** the side your attack would use.
- **Gold diamond:** where they are most open right now, which is the spot farthest from their sword.
- **Crosshair:** spreads while you move or skip, and closes about a third of a second after you stop.
- **Ring closing on the crosshair:** the beat. Release as it closes.
- **Dots under the crosshair:** how many well-timed attacks you have in a row, up to four.
- **Bars:** blood and breath, over the opponent's head and at the top left for you.
- **Text:** the attack's name, the damage of each hit, and why an input was refused.

The start menu has a page listing every attack with its book and page. The opponent's attack mark, the diamond and the beat can each be turned off.

## 4. Combat rules

### Attacks

| | Time from input to hit | Greatest reach, centre to centre | Notes |
| --- | --- | --- | --- |
| Six directional attacks | 0.59 to 0.78 s | 1.9 to 2.6 m | The game helps the aim: pointing past the opponent still goes for them |
| Thrust (R) | about 0.57 s | about 2.1 m | Goes exactly where you point |
| Lunge (Q, R) | about 0.64 s | about 2.6 m | Carries you forward |
| Running lunge | quicker to raise | about 3.5 m | If it misses, you can't parry or skip for most of a second |

- **Holding:** staying drawn back for 0.6 s gives a full-strength attack. It breaks a passive guard and costs more breath.
- **Feint:** changing sides takes 0.29 s and 7% of your breath. Cancelling costs the same breath.
- **Missing:** recovery takes 1.5 times as long, and for the first half of it you can't parry or skip.

### Defence

- **Parry:** on the correct side it always stops the attack. The attacker can parry again after 0.30 s but can do nothing else for 0.80 s. Your next attack is raised in 60% of the time.
- **Perfect parry:** pressed within the last 0.13 s. The attacker is helpless for 1.05 s and you gain breath. If the attack was a lunge or full strength, it also knocks the sword from their hand.
- **Passive guard:** holding the sword on the right side stops a normal attack, but costs about 20% of your breath. A full-strength attack breaks it and leaves you open for 0.95 s.
- **Skip:** 0.24 s in the air and 0.16 s to land, for 17% of your breath (less if you skip on the beat), and no breath returns for 0.7 s. A second skip within 1.2 s costs double and goes less far. You can't attack or parry in the air, and hits on you then count 1.4 times.

### Aim

| Hit | Damage multiplier |
| --- | --- |
| On the gold diamond | 1.55 with the point, 1.30 with the edge; also returns 8% breath |
| Clean: point within 5 cm of a vital spot | 1.45 (stacks with the diamond) |
| Point, neither of these | 0.80 |
| Grazing (thrust or lunge) | a further 0.65 |
| Attacker unsteady | down to 0.75 |

### Breath

Breath is the stamina bar. Attacks cost roughly 9 to 22%, and it returns fastest when you do nothing. Repeating the same attack costs 40% more each time (up to four times), earns no timing bonus, and is easier to parry perfectly.

### Wounds

- Every hit is a real wound at a place on the body, and may reach organs or vessels.
- Hits cost blood at once and then bleed. Below 45% blood a fighter dies. A full-strength blow can also kill outright through the brain or spine.
- Hurt limbs get weaker, a punctured lung lowers breath, and blood loss slows everything.
- A dropped sword can be picked up in under 2 s or so. Swords are only ever knocked away by a perfect parry, by a strong blow on an exhausted guard, or by a strong answer to a parried attack.

## 5. The beat

A drum always runs. It takes 0.62 s per beat when things are calm and speeds up to 0.42 s in a hot exchange. Blows make it faster and louder, and the time between them pulls the tempo. It cools when both fighters rest.

- **In time:** if a released attack would land up to 0.09 s before the beat or 0.05 s after it, the game shifts it to land exactly on the drum.
- **Reward:** 1.4 times the damage or more, and 40% less breath. Each attack in the streak also makes the next one quicker. After four in a row, none repeating the one before it, the next one in time is full strength without the wait.
- **Losing it:** an attack out of time drops one step. Being hit or parried drops the whole streak.
- **Shared:** the opponent uses the same beat, so it also signals when to parry.

## 6. The three weapons

Times are drawing back plus the swing. Distance is centre to centre, where the attack is meant to be used.

### Sabre: big circular cuts, the most forceful look

| Point at | Attack | Time | Distance |
| --- | --- | --- | --- |
| Above | *Molinello di testa*, wheeling cut to the head | 0.52 + 0.20 s | 1.75 m |
| Upper right | *Coupé di figura*, slanting hammer cut | 0.45 + 0.16 s | 1.65 m |
| Right | *Traversone*, level sweep to the belly; the hardest sabre cut | 0.56 + 0.21 s | 1.65 m |
| Below | *Montante interno*, rising cut | 0.55 + 0.20 s | 1.85 m |
| Left | *Molinello di fianco*, backhand to the flank | 0.45 + 0.16 s | 1.70 m |
| Upper left | *Cut 2*, slanting backhand | 0.48 + 0.18 s | 1.70 m |

### Épée: point only, long arm, attacks go around the opponent's hand

| Point at | Attack | Time | Distance |
| --- | --- | --- | --- |
| Above | *Coupé*, over the blade | 0.50 + 0.17 s | 1.85 m |
| Upper right | *Liement*, bind to the flank | 0.58 + 0.21 s | 2.00 m |
| Right | *Battement*, beat, then thrust | 0.52 + 0.19 s | 1.95 m |
| Below | *Dégagement en ligne basse*, under the hand to the thigh | 0.56 + 0.21 s | 2.00 m |
| Left | *Dégagement*, disengage to the outside; the lightest | 0.55 + 0.16 s | 1.82 m |
| Upper left | *Froissement*, glide over the arm | 0.54 + 0.20 s | 1.98 m |

### Rapier: longest blade, mixes edge and point, moves the body out of line

| Point at | Attack | Time | Distance |
| --- | --- | --- | --- |
| Above | *Imbroccata*, overhand thrust | 0.52 + 0.20 s | 1.85 m |
| Upper right | *Stramazzone*, wrist wheel cut | 0.47 + 0.17 s | 1.65 m |
| Right | *Inquartata*, thrust while slipping aside | 0.47 + 0.19 s | 1.65 m |
| Below | *Ferire sotto la spada*, ducking thrust | 0.54 + 0.20 s | 1.90 m |
| Left | *Rovescio tondo*, level backhand; the hardest cut in the game | 0.58 + 0.21 s | 1.50 m |
| Upper left | *Riverso*, falling backhand | 0.56 + 0.19 s | 1.70 m |

The books give the names, targets and body mechanics. Which side triggers which attack, and all timings, are game decisions and can change.

## 7. What the player has asked for

Treat these as decided. Where an older document disagrees, this list wins; `docs/REBUILD_PROMPT.md` still says physics should decide everything, which is no longer true for how fighters move.

**Feel**
- "It's a competitive fencing game." Polished and responsive, never "fighting your characters", without "a lot of randomness".
- Animation over pure physics.
- Attacks must be telegraphed enough to react to.
- Swings should feel forceful and natural, not "like drawing".

**Combat**
- Only sabre, épée and rapier. Attacks relatively realistic and "directly sourced from fencing books", completely different for each weapon.
- Left click is always a swing: press readies, release strikes, changing direction while held is a feint.
- As much of an aim game as Valorant.
- Rhythm that arises "dynamically and from natural players fighting". After the first version of the beat, the player wanted more rhythm than it gave.
- A quick skip in any direction, with clear advantages and disadvantages. "Nothing should be simply spammable."
- Parrying is liked: "really nice". Don't redesign it.
- Swords should only leave the hand through a hard blow or a good parry.
- Combat information shown on the opponent is liked.

**Rejected**
- Drawing the cut with the mouse.
- A direction dial at the bottom of the screen; it was confusing.
- Longsword, greatsword and scimitar.
- Slow, physically simulated getting up.

**Wanted later:** much richer wounds, with opened bodies and visible organs.

## 8. What is open

**Nothing is known yet about how this version feels.** The player had just started playing it when this was written. Everything below comes from automated tests and scripted players.

1. **Is the beat worth following?** A scripted player won no more duels against the hardest opponent by striking in time than by ignoring the beat. The damage bonus and the cost of waiting roughly cancel out.
2. **One cursor, two jobs.** For the six attacks it picks both the side and the target, so the side you want and the spot you want can conflict. The game corrects for this quietly. Is there a cleaner answer?
3. **Two families of attack.** R and Q sit beside the six directional attacks. For the épée, where everything is a thrust, do they still earn their place?
4. **Weapon identity.** The animations and ranges differ, but all three share the same rules. Should each have a rule of its own?
5. **Balance.** Against the middle opponent the épée wins about 59% of its duels, the rapier 46% and the sabre 44%. The order changes at the hardest level.
6. **Information load.** Red mark, gold arc, diamond, closing ring, streak dots and damage numbers can all be on screen together.
7. **Learning.** There is a help panel and the page of attacks, but no tutorial or practice mode.
8. **Structure.** There are single duels against three opponent levels. There is no progression, no other mode and no multiplayer.
9. **Minor controls.** Lean, crouch and kneel exist but have no clear purpose.

**How the opponent works:** it uses the same orders and rules as the player. Its levels (Apprentice, Rival, Master) differ in how late it sees you (0.33, 0.26 or 0.21 s), how well it reads attacks, how near the beat it strikes, and how plainly it shows its own attacks.

**What constrains a design**
- The simulation is C++ at 240 steps a second and must stay deterministic. The window and interface are Godot. It must run smoothly on an Apple-silicon Mac.
- A new attack is a few hand-placed poses plus timings, so adding one is cheap. New footwork costs more: feet can only step straight today, not cross.
- Many rules are held by automated tests: a correct parry always works, an attack answered within 0.45 s can be parried, and no single repeated trick beats the hardest opponent. A design may change a rule, but should say so.

## 9. What to hand back

Write one markdown design document that decides things; don't list options without picking one. Include:

1. **Pillars:** three to five sentences that settle later arguments.
2. **The moment-to-moment loop:** what the player is thinking and deciding each second.
3. **Controls:** a final table, with the reason for every change from section 2.
4. **Combat rules:** changes only, with starting numbers.
5. **Rhythm:** what the beat is for and why a good player would follow it.
6. **Weapon identities:** what each is best at, worst at, and how it beats the other two.
7. **Screen and sound:** what stays, what goes, and what each cue tells the player.
8. **Learning and structure:** how a new player is taught, and what there is to do beyond one duel.
9. **Order of work:** small steps that can each be played and judged on their own.
10. **Questions for the player:** only those that need a person to decide.

For each change, say what problem it solves and how to tell in play whether it worked. Mark anything that overrides section 7, and keep parrying as it is.
