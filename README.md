# Misura

A sword duel for macOS, built anew from the ground up. Two men with sabre, épée or rapier, one
fight: to the death, or to first blood. Their attacks come out of the fencing books of the time. Every movement is animated and takes its set time; what beats what is a matter
of clear rules, and the same action always gives the same result.

This is the first playable version of the rebuild. What works, what does not and what was
measured is in [docs/REBUILD_STATUS.md](docs/REBUILD_STATUS.md). The game before the rebuild lives on the
branch `misura-0.18-mac`.

## Play

New to it? **Learn to fight**, in the start menu, is twelve short lessons against a partner who does what each one needs. They
show where to point, tell you what went wrong, and nobody dies in them.

```bash
tools/app.sh
```

makes `outputs/Misura.app` (`tools/app.sh "Misura Aim"` makes `outputs/Misura Aim.app`, to keep two side by side; it needs Xcode's command line tools and Godot 4.7 or
later, from Steam or in Applications). It is signed for this Mac only.

| | |
| --- | --- |
| Move the mouse | the point of your sword follows the cursor, a little behind it |
| Hold left | draw back for a swing from wherever round him you point: any way, all the way round |
| Move round him while you hold | the swing goes round with your hand. Well over to another side it is a feint |
| Point at his body | the swing comes from where it last did; the gold dart shows where. Only what lies round him, or below his belly, changes it |
| Let go of left | strike |
| Q | a quick thrust, exactly where you point |
| Hold E, let go | a lunge. Three arcs: the longer you hold, the more is in it (below) |
| Hold right, or Shift | parry by aiming at the incoming mark |
| W A S D | step |
| Space, with W A S D | skip that way; back, if none is held |
| W and Space, then Q | a running lunge |
| F | shove him; pointed at his face, your hilt goes in it; below his belt, a kick; at his fallen sword, away with it |
| F, straight after a perfect parry | tear the sword from his hand |
| R | a handful of dust in his eyes. Kneel (B) to take up another |
| Z X | lean |
| C, B | crouch, kneel |
| Hold G | take up your sword, from the floor too, but not while you are on hands and knees |
| V, T, H, Esc | change the view, slow time, the list of keys, pause |

Everything that is shown has one place and one meaning.

| | |
| --- | --- |
| Red, outside the ring round him | his stroke comes from there. It fills as it nears; full is the moment for a perfect parry. A red circle on his chest is a thrust |
| Blue, inside the ring | your parry. When it is on the mark the red turns blue as well |
| The ring itself, blue, then gold | a perfect parry; then your turn to strike, as long as the gold lasts |
| Gold dart, inside the ring | where your swing comes from. Full: let go |
| Gold diamond | where he is open |
| Round your aim | blue: when you can parry again. Gold: your lunge, or how much is in a held swing. A faint aim: you cannot strike now |
| Over his head | his blood and breath; what you have wounded; while you draw back, what you are going for |
| Below, in the middle | your blood and breath, your two worst wounds, a brown dot while you have dust. A frame round the bar and a number: an artery is open, and so many seconds are left |

Hold the right button or Shift and aim at the dot in the red mark. For a thrust,
aim at the centre of his chest. The mark stays still during the final swing. Keep your cursor on it until contact.
The same aiming rules apply with warnings off. You keep your front to him by yourself, and the
view follows him, unless you switch off "Always face him" in the settings: then you turn by hand with the arrow keys, and the view goes with you.

### The thrust and the lunge

**Q is as quick as your finger.** A quarter of a second after the key it is in him. But it goes in only a hand's breadth, and a man who keeps his sword in the way is hardly troubled by it.

**E gathers a lunge.** Your weight goes on the foot behind, your arm comes in, your chest goes out of his reach: a stroke meant for where you stood may miss. Three arcs round your aim fill, one after the other. Let go of E, and he goes:

| Let go after | |
| --- | --- |
| less than 0.40 s | nothing: you think better of it |
| 0.40 s | a lunge, twice as deep as the quick thrust |
| 0.95 s | a strong one, deeper by a third again |
| 1.60 s | all you have. It goes through a guard that only stands in the way. But he has seen it coming for two seconds: keep it for when he cannot answer |

**A thrust goes straight** to where you point, and in him it stays on its line: it runs in, and comes out the way it went. A thrust slides past the outer half of a sword that only lies in its way; a parry, and the strong half near the hilt, stop it. He goes back off the point and his hand goes to the wound. The second arc of a lunge through the body brings him to his knee, the third throws him down.

**A thrust in the face throws a man down.** One that does not glance, by either of the two: a second is his death, and the fullest lunge kills at once. Thrown down you get up by yourself, in some two and a half seconds: over on an elbow, on hands and knees, a foot under you, bent, standing. W A S D move you all the while, from hands and knees on. With a knee on the floor you can parry, bent you can strike. Hold C to stay low. To strike a man who is on the floor is a foul act.

What you have gathered goes into other things too. While you hold E:

| | |
| --- | --- |
| left button | a cut with all your strength, without the long raise it otherwise takes |
| parry | it beats his blade away: an eighth of his breath is gone, and it costs you none |
| F | he feels it a quarter more |
| Space | a fifth farther |

It costs breath, and nobody stays wound up longer than 2.8 s.

### A blade that goes in stays in

Nothing passes through a man. The sword stops as deep as the blow carries it, and from then on it is held: by the wound, and by your arm. His head goes round with it, his leg gives under it, you are drawn along with him as he staggers; then your arm has it out again, by itself. Bone holds it longer than flesh. It takes a quarter to half a second, and till it is out you can do nothing else with that sword. In a man who falls it may stay longer.

**Nothing comes for nothing.** A stroke that meets nothing leaves you half as long again in coming back from it. Another on its heels is made in haste: up to three fifths slower, with less in it, and nearly twice as dear; the next one more so. A parry of yours, or a second's rest, ends that. Only by parry and answer do strokes follow each other quickly.

### What beats what

- **Steel is solid.** A sword does not go through the other sword, nor through the other man, nor through you or the floor. Blades that meet slide along each other or push each other aside, and to get to the other side of his you have to go round its point; your arm draws back for that by itself. Only a stroke goes in, and it has the right of way: nothing of his body turns it aside, from when you let it go till it is out of him again. So near him that your point would be in him, you hold your guard back.
- **Steel stops steel, and nothing else does.** A parry counts only if your blade really meets his. Point the right way in time, and your hand takes the sword to where his will be: that takes about a fifth of a second. Press later than that and the blow goes home. A sword that happens to be in the way stops a blow too, but that is no parry and does not give you the turn.
- **Aim your parry.** A cursor too far inside or outside the arc is no parry even on the correct side. It need not be exact: a third of a right angle to either side still stops the stroke. (Switch off "Parries must be exact" in the menu, and the right side is enough.) A successful parry gives you the turn. He can parry your answer, but he cannot strike or skip until he recovers.
- **It gets quicker.** The first answer lands 0.8 s after the parry, each one after it a twenty-fifth sooner, down to just under half a second. You need keep no time: an answer
  told early lands with the beat, one told late lands later, and too late the turn is lost.
- **For a perfect parry**, aim close to the dot and parry just before the stroke lands. Your answer comes in two thirds of the time, and he has to guess the side.
  You can also feint by switching sides as you draw back. This costs an eighth of a second.
  Vary your answers so he cannot anticipate your next move. The computer feints too, but it gives you time: from the moment the mark goes over to the new side, where it lights up, its blow takes two thirds of a second or more to land.
- **To strike the sword out of his hand** everything has to come together:
  1. he has put all he has into it: a strong cut, or a lunge let go at its third mark;
  2. your parry is later still than a perfect one, in the last tenth of a second. So late it may well be too late: about one in three comes after the blow has gone home;
  3. you aim at the very dot;
  4. the strong of your blade, near the hilt, takes the weak of his, near the point: you have that oftener at his full distance than close to him, and never against a cut from below;
  5. his hand does not hold it. A tired one, or a hurt arm, lets go the sooner.

  Then it goes, and only then: about three in five of those that come in time. The computer knows it too. A master tries it now and then, and it costs you the sword in about one of thirteen full strokes that he parries; a fencer one in forty. What is not struck with full strength never costs it. Nor does a strong answer, unless it goes into the sword arm.
- **Or take it with your hand**: F in the half second after a perfect parry, if you are close to him, an arm's length and no more.
- When your own stroke has been parried, a blue circle at your aim closes; when it is whole you can parry.
- **A guard held on the side it comes from stops a plain cut**, but it costs breath. A strong cut, or a lunge
  held to its third mark, breaks through and leaves you open for a second. A parry costs a little breath each time, more against a strong stroke; a perfect one gives some back.
- **Being hit** cuts short whatever you were doing.
- **A wound looks like what it has done.** An ordinary blow to the head cuts to the bone. A full-strength cut or an E let go at its third mark can go through the skull, and that kills at once. Strong cuts can lay a chest or a belly open, and then you see what is inside.
- **Where you point is where it goes in**: the heart, the lungs, the belly and the vessels each bleed as they should.

### Three weapons

Each has its own guard, stance, lunge and parries, and its own attacks. Six are drawn from the books, one for each side of him; a swing from anywhere between two of them is made out of both.
The start menu lists them with the book and page each is from. In short:

| Point at | Sabre | Épée (point only) | Rapier |
| --- | --- | --- | --- |
| above | **Molinello di testa**: wheeling cut to the head | **Coupé**: the cut-over | **Fendente**: straight cut down |
| upper right | **Coupé di figura**: slanting hammer cut | **Liement de quarte, au flanc**: bind over his hand to the flank | **Stramazzone**: wheel cut from the wrist |
| right | **Traversone**: level sweep to the belly | **Battement de quarte et coup droit**: beat and straight thrust | **Mandritto tondo**: level cut from the right |
| below | **Montante interno**: rising cut from below | **Dégagement en ligne basse**: under the hand to the thigh | **Ridoppio**: rising cut |
| left | **Molinello di fianco a sinistra**: backhand cut to the flank | **Dégagement dans la ligne du dehors**: disengage to the outside | **Rovescio tondo**: level backhand |
| upper left | **Cut 2**: slanting backhand | **Froissement et coup droit, main en tierce**: grinding glide over the arm | **Riverso**: falling backhand |

The sabre is after Del Frate (1868), Masiello (1887) and Hutton (1889); the rapier after Viggiani (1575), Giganti and Fabris (1606)
and Capo Ferro (1610). For the épée the French books of the time could not be read, so its strokes are from the Brussels
Règlement d'escrime (1895), a book of foil and sabre whose foil thrusts serve the épée too, and its long guard and nearer targets from the Encyclopædia Britannica (1911)
and Breckinridge (1941).

The names, the targets and how the body moves are from the books. Which attack answers to which side, and how long each takes, are the game's.

You can read an attack on the man himself, with "Show where he strikes" switched off: before it is half drawn back his hand, his blade and his shoulders are on the side it comes from. For the one from below he crouches with the point near the ground; for a thrust
he crouches behind his point and holds out his free hand. How far he shows it is the game's too: the books would hide it.

An attack kept drawn back for more than half a second has all your strength in it. It breaks through a sword that only stands in the way, and it costs more breath.

### Wounds

**Each hit brings him lower.** All that is done to a man adds up, and how he stands shows how far he is. His bar over his head, and yours below, is what is left.

| | How he stands | What it does |
| --- | --- | --- |
| Hurt | nearly as before | nothing yet |
| Bent | bent over it, his guard sinking | slower on his feet; pain drives his sword as hard as ever |
| Reeling | nearly doubled up | he staggers, his knee may go, his parries come later |
| Kneeling | his knee goes again and again | there is little left behind a stroke |
| Down | his legs are gone for good | he crawls, struggles up on an elbow, falls back, and in some eight seconds it is over. A hit ends it at once, and is a foul act |

The first hit tells the least, and each after it the more. Three or four good ones decide a duel; lunges held to the third mark and strong cuts count nearly double, hits on an arm or a leg two thirds, a graze less than half, a quick thrust a good half. Lost blood wears a man down in the same way. A kick or the hilt leaves bruises: they add to it, but pass.

**Only an artery bleeds a man to death.** The heart or the great artery takes seconds, the neck a quarter of a minute, the thigh half a minute, the arm more than a minute; a hand on it slows it. The bar then has a frame, and it says how long you have.
Everything else bleeds and stops of itself. Besides that a man dies of a blow with all his enemy has to brain or spine, or of one blow too many in the same vital place. A plain blow to a place still whole does not find the heart or the throat.

Each place has three levels, and words say them: hurt, bad, and useless, or "next kills". A hit makes a place one worse; one with all your strength, or a sabre's edge on a limb, two. **Struck once more in the head, the chest or the belly when it says so, he dies.**

| Hurt in | How he stands: hurt, badly, at its worst | What it takes |
| --- | --- | --- |
| Head | blood in one eye; he sways; dizzy, his point wanders | he sees that side badly. It dries, a level in a quarter of a minute |
| Sword arm | his guard sinks, and sinks lower; his other hand holds the wrist | strokes are slower to raise; at its worst no strength in them |
| Left arm | held close; it hangs; useless | shoves and dust are weaker; at its worst none, and it holds no wound |
| Chest | a shoulder drops; bent over it; he heaves for breath | breath comes back slowly |
| Belly | a little bent; bent over; nearly doubled up | he is slower in all he does |
| Legs | he limps; he keeps his weight off it; he goes down on a knee wherever he stops | slower steps, shorter skips and lunges, and his footing (below) |

Several wounds show together, the worst the most. All of them make a parry come a little later, but never more than 0.12 s; and a stroke slower to raise, but never by more than 35 in 100. A right parry in time nearly always works, a little less surely the nearer he is, for he is in the way of your sword himself; and a hit does its full harm however hurt he is who made it. The computer suffers the same.

**His limbs bear him.** Each arm and leg counts by itself, and so does a cut tendon: over or behind the knee, above the heel, on the foot, at the elbow or the wrist. It costs that limb more than a third of what is left in it, and does not mend between bouts.

- *On hands and knees* it is they that turn him. Each hand and knee stays where it is on the floor till it is lifted and set down anew. With one hurt he goes round slower, slowest to the side away from a hurt arm, for that is the one which pushes him there; he sags over it. One that is of no use is not put down at all: the arm is held to his chest, the leg drags behind.
- *Getting up* goes as his arms push him off the floor and his legs lift him: two and a half seconds whole, up to three and a half with a leg of no use.
- *On his feet* his weight stands over them like a pole on its end. Sound legs always hold it. A hurt one does not hold it as far: change your way quickly, land from a skip or take a blow, and it carries you a step or two to that side, your aim is off, and you turn slower. Now and then the leg gives under you, and your knee is on the floor.

Each attack goes for a place of its own, whose name lights up as you draw back:

| Point at | Sabre | Épée | Rapier |
| --- | --- | --- | --- |
| above | brow | brow | chest |
| upper right | left arm | chest | left arm |
| upper left | sword arm | sword arm | sword arm |
| right | belly | belly | belly |
| left | belly | belly | sword arm |
| below | legs | legs | belly |

A thrust goes where you point it. What is in the way is hit first: a cut to the belly may find an arm held low.

**The free hand.** Of itself his left hand goes to the worst wound it can reach, an artery before all else, and stays there while he wards and strikes; it comes away for a lunge, a skip, a shove or dust, and goes
back. With the hand on it a wound loses a little more than half of what it would. It wells out between the fingers then, where an open artery spurts with the heart. It costs him nothing, and there is no key for it. A useless
left arm holds nothing; neither can he get at a shin, his back, or that arm itself. In a duel to the death nothing is bound. Only blood in the eye dries, in a quarter of a minute.

A wound is a real opening: cloth, skin, fat, muscle and bone show in it. A cut that hurts belly or chest badly lays it open, and one sees the organs; bowel slips out of an open belly, and goes back
when a hand is held to it. The blood bursts from a blow the way the blade went, an open artery throws it in jets with the beat of the heart, through the fingers too if a hand is on it, and a dead man's worst wound
goes on for a few heartbeats, weaker each time. It spatters both of you, flies off a wet blade that is swung, marks the stone, and where there is enough of it stands in pools and runs along the joints and the carving. None of it changes the fight, and "Blood" in the menu turns all of it off.

### To the death, or to first blood

"The duel" in the start menu. **To the death** is one fight, till one of you is dead. **First blood, best of six**: whoever is hit first loses the bout, and one drawn by both at once is fought again. Then your wounds are
bound with linen, you both go back to your places with your swords in your hands, rested, and the next begins. You keep your wounds, a little the better for it: each is one level better, but none is gone, and they
hardly bleed. Four bouts won, and it is yours; three each after six is even. A mortal wound cannot be bound: he who has one dies of it, and the other has won, whatever the score.

At the halt the fighters step apart and lower their points. Clicks, skips and fouls during the break are discarded. Keep Shift or the right button held to start the next bout with a parry.

### Without honour

The masters teach these things and the duelling codes forbid them. Each wins you a moment and no more: whatever you strike on the
heels of one can still be parried, and each tells less the oftener it is done to the same man.

| | What it does | What it costs |
| --- | --- | --- |
| F straight after a perfect parry | the sword comes away from him | you have to have parried perfectly |
| Shove (F at his chest) | he staggers back a good stride, his arms flung wide, and out of whatever he was at: a parry he held or a stroke he was drawn back for is gone | the shoulder goes back first, and he can see it |
| Hilt in the face (F at his face) | stops what he is about | the shortest reach of them all, and his parry stops it |
| Kick (F below his belt) | bent double: a quarter of his breath is gone and none comes back for a second; whatever he was at is gone too, and he can hardly step, nor lunge far, for most of a second | the slowest of them: the knee comes up first |
| Dust (R) | he sees badly for more than a second, his hand before his eyes. Thrown at you, the marks are gone | one handful |

All of them want him near (dust: within 2.3 m) and cost breath, twice as much for two within three seconds. You cannot parry while you are at it, a stroke you were drawn back for is put
down, and if it misses you are off your balance, and can neither strike nor parry for most of a second.

The computer fights fair until you do not: struck out of your hand, your sword is yours to take up in peace, once, if you get clear of the blow that follows. After your first foul the Rival and the Master answer in kind. How each of you fought is told at the end.

### Blow upon blow

There is nothing to keep time with. The rhythm is what the two of you make of it: parry, answer, he parries that and answers, and an **exchange**
has begun. Click left (or press Q for a thrust) while you parry, before or after the blades meet, and your answer goes off as they do, in one swing with the parry; keep the button down and it waits till you let go. Your feet go with it: the one who answers comes in, the other gives way. An answer costs a third of the breath of another stroke,
and the parries in between nothing, so that it ends with a mistake and not with an empty chest. The longer it goes on the more a hit
tells (up to a third more). A drum sounds with each blow, fuller as it goes on; it follows you and never the other way about. When nothing has met for 1.7 s it is over.

### Aim

The gold dart points the way a swing goes from there, and over his head stands what it goes for. Move the cursor a little
to steer the blade higher, lower or across. A wide swing that still catches him can be a glancing hit.
The thrust and lunge go directly where you point.

The gold diamond on him is where he is open just now: the place farthest from his sword. A hit there is
worth about half as much again, and gives you a little breath back. A thrust within 5 cm of the middle of the head,
the throat, the heart, a shoulder or the belly is clean, and worth more too; one that only grazes him is worth
little. It is judged by where you point. Your aim opens while you run or skip and closes again in a third of a second when you stand: stop, then thrust.

### The skip

About a metre in a little over a quarter of a second.

| | It gives | It costs |
| --- | --- | --- |
| Any skip | out of the way at once | a sixth of your breath, and no breath back for 0.7 s; a second within 1.2 s costs twice that and goes less far. In the air you can neither strike nor parry, a hit then is worth 1.4 times as much, and you land with your aim wide open |
| Back | any stroke falls short | you are out of your own reach too |
| Aside | downward and slanting cuts miss; a thrust or lunge does too, unless his aim keeps up with you | a level cut often still finds you |
| Forward, then Q | a lunge that reaches about a metre farther, and quicker | if it is parried you are open for a third longer; if it meets nothing you can neither parry nor skip for most of a second |

A stroke at nothing takes half as long again to come back from as one that lands.

## What they wear

"Costume" in the start menu. **Cape** is the caped duellist ([how it is made, and what it may cost](docs/ART_STYLE.md)). **Uniform** is a [sculpted model with a face, a braided doublet, gloves and boots](docs/visual/duelists.png); it has five times
the triangles. Both move with the same 29 parts, and neither changes the fight. [The Blender guide](docs/FIGHTER.md) explains how to edit a part of the uniformed one, or to replace all of it with `Models/player.glb` and `Models/opponent.glb`.

## Build and check

| | |
| --- | --- |
| `tools/build.sh` | the simulation as a library |
| `tools/test.sh` | every test, results in `docs/checks/` |
| `tools/test.sh round_end` | checks blade clearance, grip and controls between bouts |
| `tools/bridge.sh` | the simulation for the game window |
| `tools/reach.sh` | from how far each attack lands, and when; `tools/reach.sh meets` measures it anew after an attack has been redrawn |
| `tools/art.sh` | whether everything drawn keeps to its triangle budget and the style, see [docs/ART_STYLE.md](docs/ART_STYLE.md) |
| `tools/app.sh` | the Mac app |
| `tools/fighter.sh` | the dressed duelist, Blender templates and model tests |

`core/` is the simulation, `bridge/` hands it to the window, `game/` is the window (Godot).
