extends Control
# The lessons: one thing at a time, against a partner who does what each needs. What the player does is
# judged by the simulation; what went wrong is said in a line, and he tries again at once.
const INK=Color("f3ede0")
const DIM=Color(.95,.93,.88,.72)
const GOOD=Color("9fd08a")
const BAD=Color("d9d2c4")
var sans=preload("res://art/fonts/DMSans_400Regular.ttf")
var bold=preload("res://art/fonts/DMSans_700Bold.ttf")
# Of each: its name; what to do, step by step (the step he is at is lit); how often.
const ALL=[
	{"name":"Distance","steps":["Walk up to him: hold W","Skip away: press Space (alone it goes back; with A or D, aside)"],"why":"Every attack has a reach. Be inside it when you strike, and outside it when he does."},
	{"name":"Swing from anywhere","steps":["Point anywhere round him, hold the left button, let go","Now from quite another side","And from a third"],"why":"There is no fixed set of cuts. The gold dart inside the ring shows where the swing comes from, and points the way it goes through him. When it is full, let go. Keep holding and it goes round with your hand."},
	{"name":"Thrust and lunge","steps":["Point at his chest and press Q: a quick thrust","Now hold E till the first of three arcs is full, and let go: a lunge","Hold E till the second arc is full, or the third, and let go"],"why":"Q is as quick as your finger, but it does not go deep. E draws you back, out of his reach, and gathers: three arcs, each stronger than the last. The third goes through a guard, but he sees it coming for two seconds. Keep it for when he cannot answer."},
	{"name":"Parry","steps":["Aim at the dot in the red mark and hold the right button or Shift","Again","Again","And once more"],"why":"Keep your cursor near the dot until the blades meet. Too far inside or outside the arc, the blow can get through. For a thrust, aim at the centre of his chest.","lax":"On the right side a parry always works. A red ring in the middle is a thrust: point at his chest."},
	{"name":"Answer","steps":["Parry him, then strike at once: the left button, or point at his chest and press Q","Once more"],"why":"After your parry he is thrown back: he cannot strike, but soon he can parry. Answer at once. Aim close to the dot at the last moment for a perfect parry.","lax":"After your parry he is thrown back: he cannot strike, but soon he can parry. Answer at once. Parry at the last moment and he has to guess the side."},
	{"name":"Feint","steps":["Hold left on one side; when his sword goes there, move well round to another; let go","Once more"],"why":"He now parries the first side you show him, so strike on another."},
	{"name":"The exchange","steps":["He strikes: parry it, and strike back at once. He parries that and answers. Keep it going to four blows","Now to six"],"why":"There is nothing to time. You take turns: he strikes, you parry and answer, he parries and answers. When the blue circle round your aim is whole you can parry. Each turn is a little quicker, till one of you is wrong or late."},
	{"name":"Running lunge","steps":["Hold W and press Space; then at once Q, on his chest"],"why":"The longest reach there is. If it misses you are open for most of a second."},
	{"name":"Where you wound him","steps":["Cut his sword arm: strike from his upper left","Now another place: draw back, and read what it goes for","And a third"],"why":"Each attack goes for its own place. A hurt sword arm strikes slowly, a hurt leg cannot lunge far, blood in his eye hides that side, a wound in the chest takes his breath, one in the belly bends him over. The word over his head says how badly. Where it says the next kills, it does; and an open artery kills by itself."},
	{"name":"Shove, kick, hilt","steps":["Close to him, point at his chest: F shoves him","Point below his belt: F kicks him","Point at his face: F puts your hilt in it"],"why":"Each wins you a moment, and leaves you no guard while you do it. After a perfect parry, close to him, F tears the sword from his hand."},
	{"name":"Dust","steps":["Within two metres: R throws dust in his eyes","Kneel with B until you have another handful"],"why":"He sees badly for most of a second. The brown dot by your blood shows whether you have any."},
	{"name":"Your sword on the floor","steps":["Hold G until it is in your hand"],"why":"Get clear of him first. If you have fought fair he waits for you, once."},
]
var game
var on=false
var at=0
var step=0
var said=""
var said_color=BAD
var said_for=0.
var done=0.              # The lesson is learned: so long till the next.
var clock=0.             # Since something last began, s.
var sides=[]             # The sides he has already struck from.
var parried=0.           # Since his last parry, s.
var met=0                # How many he has parried in this exchange.
var last_parry=-1        # What he was parrying a moment ago: a side's cut, or -1.
var met_well=false        # That parry was where the stroke came.
var was=""               # What he was doing a moment ago,
var first_side=-1        # The side he drew back for first, and whether he has gone over to another since.
var first_way=0.
var turned=false
var tried=false          # He has tried the running lunge.
var fouls_seen={}
var next_side=1
var rng=RandomNumberGenerator.new()

func _ready():
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter=MOUSE_FILTER_IGNORE
	visible=false

var helped=true          # Whether the list of keys was shown before.
func begin(which):
	if not on: helped=game.hud.show_help
	on=true
	visible=true
	drawn_as=""
	at=clampi(which,0,ALL.size()-1)
	step=0
	done=0.
	sides=[]
	fouls_seen={}
	said=""
	said_for=0.
	next_side=1
	tried=false
	again()

func leave():
	on=false
	visible=false
	game.hud.hint=-1
	game.hud.show_help=helped
	game.slow=false

# Both back in their places, whole.
func again():
	var slowly=game.slow
	game.begin(false)
	game.slow=slowly
	game.hud.show_help=false
	game.ask("practice")
	clock=0.
	parried=9.
	met=0
	last_parry=-1
	was=""
	set_up()

func set_up():
	var keep=0.
	var ward=0
	match at:
		0: game.ask("place 3.4")
		1: keep=1.65
		2: keep=[1.65,2.15,1.65][mini(step,2)]
		3,4: keep=1.75
		5: keep=1.65; ward=1
		6: keep=1.7; ward=1
		7: game.ask("place 3.4")
		8: keep=1.6
		9: keep=1.35
		10: keep=1.9
		11: game.ask("place 3.0"); game.ask("lose")
	game.ask("keep %.2f" % keep)
	game.ask("ward %d" % ward)
	game.ask("answers %d" % int(at==6))
	game.ask("pace %.2f" % (1.7 if at==3 else 1.5 if at==6 else 1.45))
	game.state=game.ask("state")

func say(text,good=false):
	said=text
	said_color=GOOD if good else BAD
	said_for=4. if not good else 1.6

func well(text="Good"):
	if done>0.: return
	step+=1
	if step>=ALL[at].steps.size():
		say("Learned",true)
		game.sound.tone(6,.6,1.25)
		done=1.5
		game.setup.learned=int(game.setup.learned)|(1<<at)
		game.keep()
	else:
		say(text,true)
		game.sound.tone(6,.35)

func go_to(which):
	if which>=ALL.size():
		leave()
		game.begin(true)
		game.show_menu()
		game.menu.open("learned")
	else: begin(maxi(which,0))

func input(e):
	if not on or not (e is InputEventKey) or not e.pressed or e.echo: return false
	match e.physical_keycode:
		KEY_ENTER,KEY_KP_ENTER: go_to(at+1); return true
		KEY_BACKSPACE: go_to(at-1); return true
	return false

# (Drawn anew only when something on it is another.)
var drawn_as=""
func redrawn():
	var now="%d %d %s %d %d %s %s" % [at,step,said,int(clampf(said_for*2.,0.,1.)*12.),int(done>0.),game.setup.exact,size]
	if now==drawn_as: return
	drawn_as=now
	queue_redraw()

func far():
	return Vector2(game.state.m[0].com[0]-game.state.m[1].com[0],game.state.m[0].com[2]-game.state.m[1].com[2]).length()

# Every frame, after the simulation has gone on by `dt`; `real` is the time by the clock on the wall.
func think(dt,real):
	if not on: return
	said_for-=real
	if done>0.:
		done-=real
		redrawn()
		if done<=0.: go_to(at+1)
		return
	if dt<=0.: return
	clock+=dt
	parried+=dt
	redrawn()
	var me=game.state.m[0]
	var him=game.state.m[1]
	# (Too near the wall to go on: back to the middle.)
	var out=maxf(maxf(absf(me.com[0]),absf(me.com[2])),maxf(absf(him.com[0]),absf(him.com[2]))-.2)
	if out>4.9 and me.doing in ["on guard","unarmed"] and him.doing in ["on guard","unarmed"]:
		again()
		said="Back to the middle: the wall was behind you"
		said_color=INK
		said_for=2.5
		return
	# (Shown on one side and gone over to another: that is the feint.)
	if game.drawing and me.doing in ["raising","raised"]:
		if first_side<0: first_side=game.drawn_side; first_way=float(me.way)
		elif game.ways_apart(first_way,float(me.way))>.75: turned=true
	elif me.doing=="on guard" and was=="on guard":
		first_side=-1
		turned=false
	var began=me.doing!=was
	match at:
		0:
			if step==0 and far()<1.9: well("Now you are in reach of him")
			elif step==1 and began and me.doing=="skipping":
				if game.skip_way.y>0.: say("That was a skip forward, for W was still down. Let go of it, then press Space")
				else: well()
		1:
			if began and was in ["striking","lunging"] and clock>.5: missed()
		2:
			if began and was in ["striking","lunging"] and clock>.5: missed()
		3,4:
			if clock>(2.4 if at==3 else 2.6) and him.doing=="on guard" and me.doing in ["on guard","parrying","raised"] and parried>1.6: strike()
			if at==3 and me.doing in ["raised"] and clock>1.: say("Let the left button go: this one is the right button, or Shift")
			if at==4 and began and was in ["striking","lunging"] and int(me.act)!=1 and parried<9. and him.doing!="hurt": say("The thrust goes where you point: bring your aim to his chest first")
			if at==4 and parried<9. and parried>1.7 and said_for<=0.:
				say("Quicker: press left as soon as you have parried")
				parried=9.
		5:
			if began and was in ["striking","lunging"] and clock>.5: missed()
		6:
			# (Being struck is a blow too, but no parry of his.)
			var blows=int(game.state.exchange[0])
			if blows==0: met=0
			if blows>=(4 if step==0 else 6):
				if met>=(2 if step==0 else 3): well("%d blows" % blows)
				elif said_for<=0.: say("Parry his answers too: hold the right button or Shift on the red mark")
			elif int(game.state.exchange[3])>1 and said_for<=0.: say("%d blows, and then a pause. Strike back as soon as you have parried" % int(game.state.exchange[3]))
			if clock>2.4 and blows==0 and him.doing=="on guard" and me.doing in ["on guard","parrying","raised"]: strike()
		7:
			if began and me.doing=="striking": say("Too late: press Q while you are still in the air" if int(me.act)==2 else "This one is Q, not the left button")
			elif began and me.doing=="lunging" and int(me.running)==0: say("That was the plain lunge. Skip first, and press Q while you are in the air")
			elif began and was=="lunging" and int(me.running)==1 and said_for<=0.: say("He was out of reach: start a little nearer" if far()>1.5 else "You went past him: keep the cursor on his chest, and start from farther off")
			tried=tried or me.doing in ["striking","lunging"]
			if me.doing=="on guard" and tried:
				tried=false
				var word=[said,said_color,said_for]
				again()
				said=word[0]; said_color=word[1]; said_for=maxf(word[2],1.5)
		8:
			if began and was in ["striking","lunging"] and clock>.5: missed()
		10:
			if step==1 and int(me.dust)>0: well()
		11:
			if me.armed: well()
	# Between whiles they are made whole again.
	if at in [1,2,3,4,5,8,9] and int(me.foul)==0 and clock>(3.5 if at<9 else 1.2) and me.doing=="on guard" and him.doing=="on guard":
		game.ask("mend")
		if not at in [3,4]: clock=0.
	was=me.doing
	if me.doing=="parrying": met_well=game.hud.on_mark()
	last_parry=int(me.cut) if me.doing=="parrying" else last_parry if me.doing=="hurt" else -1
	hint()

# He strikes: a side at a time, and now and then a thrust.
func strike():
	clock=0.
	game.ask("mend")
	var order=[3,4,0,6,1,2,5]
	next_side=(next_side+1)%order.size()
	var c=order[next_side]
	game.state=game.ask("he %d %d 0" % [2 if c==6 else 1,c])

func missed():
	# (Not over what has just been said of the same stroke.)
	if said_for>(0. if said_color==GOOD else 3.4): return
	if at==5: parried_feint()
	elif far()>2.0 and at!=2: say("Too far off: step in with W")
	else: say("That met nothing. Stand still, point, and try again")

func parried_feint():
	if turned: say("Too quick: wait till his sword goes to the first side, then move, and let go")
	else: say("He saw that side and parried it. Show him one side, then move to another before you let go")

# Which side to point to, for the ring round him.
func hint():
	var h=-1
	match at:
		1:
			for k in [3,1,4,2,6,5]:
				var way=fposmod(atan2(game.SIDES[k].way.x,game.SIDES[k].way.y),TAU)
				if sides.all(func(w): return game.ways_apart(w,way)>.9): h=k; break
		2,7: h=0
		8: h=6 if step==0 else -1
		5:
			# (The first side; and once he has gone to parry there, the other, and that it stays.)
			var parries=game.state.m[1].doing=="parrying"
			h=3 if first_side<0 else (5 if first_side!=5 else 3) if turned or parries else first_side
	game.hud.hint=h

# What has happened: the same events the duel is told by.
func saw(e):
	if not on or done>0.: return
	var who=int(e[2])
	var me=game.state.m[0]
	match int(e[0]):
		1:
			if int(e[5])==3: return
			if who==1:
				clock=minf(clock,.4)
				match at:
					1:
						if int(me.act)!=1: say("That was the thrust. Point beside him, and use the left button")
						elif sides.any(func(w): return game.ways_apart(w,float(me.way))<.6):
							if said_for<=0. or said_color!=GOOD: say("From there you have struck already: go farther round him")
						else:
							sides.append(float(me.way))
							well(game.called(0,int(me.cut))[0])
					2:
						if int(me.act)==1: say("That was a swing. Point at his chest, and press %s" % ("Q" if step==0 else "E"))
						elif step==0: well("As quick as that"); set_up()
						elif int(me.act)!=3: say("That was the quick thrust. Hold E, and let go when an arc is full")
						elif step==1: well("That was a lunge"); set_up()
						elif int(me.power)<2: say("That was the first arc: hold on till the second is full")
						else: well("With all you have" if int(me.power)==3 else "That went deep")
					4:
						if parried<1.7:
							parried=9.
							well("That is the answer")
					5:
						if turned: well("He parried the side you showed him")
						else: say("That was quick, but show him one side first, then move to another")
					7:
						if int(me.running)==1: well()
					8:
						var place=PLACE_OF[int(e[4])]
						if step==0 and place!=1: say("That was %s. Point at his upper left" % game.HIS_PLACES[place])
						elif sides.has(place):
							if said_for<=0. or said_color!=GOOD: say("That was %s again: strike from another side" % game.HIS_PLACES[place])
						else:
							sides.append(place)
							well(["Blood in his eye","Now he strikes slower","That arm is weak now","That takes his breath","That bends him over","Now he cannot lunge so far"][place])
			elif at in [3,4,6]:
				met=0
				var need=int(game.state.m[1].cut) if int(game.state.m[1].act)==1 else 6
				if last_parry<0: say("Too late, or not at all: hold the right button or Shift before it lands")
				elif (last_parry==6)!=(need==6) or not met_well: say("Not there: the red mark was %s" % side_name(need))
				else: say("Keep facing him and stay on the dot until the blades meet")
		7,8:
			if who==0:
				parried=0.
				met+=1
				if at==3: well("Perfect: at the last moment" if int(e[0])==8 else "Parried")
			elif at==5: parried_feint()
		9:
			if who==1 and at in [1,8]: say("His sword was there: strike from another side, or draw back longer and strike through it")
			if who==0 and at in [3,4,6]: say("Your sword stood in the way: that costs breath, and a strong blow breaks it. Hold the right button or Shift")
		12:
			if who!=0: return
			var which=int(e[3])
			var met=int(e[12])==1
			if at in [9,10] and not met:
				say("Too far off: come closer")
				return
			match at:
				9:
					if which==[1,2,4][mini(step,2)]: well(["He is thrown back","That took his breath","That stopped him"][mini(step,2)])
					elif step==2 and which==1: say("Point at his face first, then F")
					elif step==0 and which==4: say("That was your hilt, for you pointed at his face. Point at his chest for the shove")
					elif step==1: say("That was the shove: point lower, below his belt")
					elif which==2: say("That was the kick: point higher")
				10:
					if step==0 and which==3: well("He is blinded. Now kneel")

# The place each part of him belongs to (Core: Where, where_of).
const PLACE_OF=[4,4,3,3,0,1,1,1,1,1,1,1,1,2,2,2,2,2,2,2,2,5,5,5,5,5,5,5,5]

func side_name(c):
	for k in game.SIDES.size():
		if int(game.SIDES[k].parry)==c: return ["in the middle","above him","at his upper right","at his right","below","at his left","at his upper left"][k]
	return ""

func _draw():
	if not on: return
	var W=get_viewport_rect().size.x
	var l=ALL[at]
	var wide=430.
	var x=W-wide-26.
	var lines=[]
	# (The one he is at is bold, and may take a line more.)
	for i in l.steps.size(): lines.append((bold if i==step and done<=0. else sans).get_multiline_string_size(l.steps[i],HORIZONTAL_ALIGNMENT_LEFT,wide-62.,17).y+7.)
	# (With "Parries must be exact" switched off another thing is true.)
	var says=l.why if game.setup.exact or not l.has("lax") else l.lax
	var why=sans.get_multiline_string_size(says,HORIZONTAL_ALIGNMENT_LEFT,wide-32.,14).y
	var tall=66.+why+38.
	for h in lines: tall+=h
	var y=30.
	draw_rect(Rect2(x,y,wide,tall),Color(.05,.045,.04,.78))
	draw_rect(Rect2(x,y,3,tall),INK)
	draw_string(bold,Vector2(x+18,y+30),l.name,HORIZONTAL_ALIGNMENT_LEFT,-1,23,INK)
	draw_string(sans,Vector2(x+18,y+30),"%d of %d" % [at+1,ALL.size()],HORIZONTAL_ALIGNMENT_RIGHT,wide-36,14,DIM)
	y+=54.
	for i in l.steps.size():
		var now=i==step and done<=0.
		var past=i<step
		if past: draw_polyline(PackedVector2Array([Vector2(x+19,y+4),Vector2(x+24,y+10),Vector2(x+33,y-3)]),GOOD,2.5,true)
		else: draw_arc(Vector2(x+26,y+4),6.,0,TAU,24,INK if now else Color(1,1,1,.35),2.,true)
		draw_multiline_string(bold if now else sans,Vector2(x+46,y+10),l.steps[i],HORIZONTAL_ALIGNMENT_LEFT,wide-62.,17,-1,INK if now else GOOD if past else DIM)
		y+=lines[i]
	draw_multiline_string(sans,Vector2(x+18,y+18),says,HORIZONTAL_ALIGNMENT_LEFT,wide-32.,14,-1,DIM)
	y+=why+14.
	draw_string(sans,Vector2(x+18,y+16),"Enter: next    Backspace: back    T: slow    Esc: menu",HORIZONTAL_ALIGNMENT_LEFT,-1,13,Color(DIM,.55))
	if said_for>0. and said!="":
		var c=Color(said_color,clampf(said_for*2.,0.,1.))
		var h=get_viewport_rect().size.y
		var s=bold.get_multiline_string_size(said,HORIZONTAL_ALIGNMENT_CENTER,720.,24)
		draw_rect(Rect2(W*.5-s.x*.5-20.,h-208.,s.x+40.,s.y+18.),Color(.05,.045,.04,.62*c.a))
		draw_multiline_string(bold,Vector2(W*.5-360.,h-178.),said,HORIZONTAL_ALIGNMENT_CENTER,720.,24,-1,c)
