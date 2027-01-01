extends Control
# What the player is shown while he fights. Everything has one meaning and one place: outside the ring round the other man is what
# he does, inside it what I do; round the aim what my own hand is at; below in the middle how I am, over his head how he is.
# Red is his stroke, blue my parry, gold my own strike, and nothing else is.
#
# It is light: a few squares, each recorded once, in which one shader draws every mark (art/marks.gdshader), and words that are
# set only when they change. Nothing here is drawn anew while he fights. main.gd sets what there is to show, then calls tick().
const Style=preload("res://art/style.gd")
const INK=Color("f3ede0")
const RED=Color("ff5a33")
const BLUE=Color("8fc1f0")
const GUARD=BLUE
const GOLD=Color("f2c867")
const GOOD=Color("9fd08a")
# Of each side: its name, the way to it in degrees, and half its breadth.
const SIDES=[["Middle",0,0],["Above",90,25],["Upper right",41,22],["Right",-3,22],["Below",-90,34],["Left",183,22],["Upper left",139,22]]
const CUTS=["Downward cut","Cut from the right","Cut from the left","Level cut from the right","Level cut from the left","Rising cut","Thrust"]
const HELP=[
	["Mouse","aim: your sword's point follows"],
	["Left: hold, let go","a swing, from wherever round him you point"],
	["   turn as you hold","the swing goes round with you: a feint"],
	["Q","a quick thrust where you aim"],
	["E: hold, let go","a lunge: three arcs, each slower and stronger"],
	["Right or Shift","parry: aim at the dot in the red mark"],
	["Space, W A S D","skip, and step"],
	["Z X    C B","lean, crouch, kneel"],
	["G: hold","take up your sword"],
	["F","shove; at his face your hilt, below his belt a kick"],
	["R","dust in his eyes; kneel for another handful"],
	["V   T   H   Esc","view, slow time, this list, pause"],
	["",""],
	["Red, round him","his stroke comes from there. Full: now"],
	["Blue","your parry. Red turns blue too: you have it"],
	["Gold ring, closing","your turn: strike before it is gone"],
	["Gold dart","where your swing comes from. Full: let go"],
	["Gold diamond","where he is open: a hit there is worth most"],
]
# Where a man can be hurt (Core: Where): when it is whole, and hurt, badly, at its worst.
const PLACE=["head","sword arm","left arm","chest","belly","leg"]
const WOUND=[["blood in one eye","head bad","head: next kills"],["sword arm hurt","sword arm bad","sword arm useless"],
	["left arm hurt","left arm bad","left arm useless"],["chest hurt","chest bad","chest: next kills"],
	["belly hurt","belly bad","belly: next kills"],["leg hurt","leg bad","leg useless"]]

# ---- What main.gd tells. ----
var state
var exact=true           # Parries must be exact (the settings).
var marks=[.40,.95,1.60] # The three marks of the lunge: main.gd, MARKS.
var gore=true
var cursor=Vector2.ZERO  # Where he points, from the middle of the screen,
var foe=Vector2.ZERO     # the other man's chest on the screen, and how big the ring round him is.
var ring=100.
var over_him=Vector2.ZERO# Over his head.
var tip=Vector2.ZERO     # Where the point of the sword is seen.
var opening=Vector2(-999,-999) # Where he is open, and how near it one has to be, pixels.
var open_ring=12.
var behind_me=0.         # How far that mark is hidden behind his own body, 0..1.
var coming=-1            # The side his stroke is to be parried on, or -1; how near it is, 0..1; and the way it comes.
var coming_near=0.
var coming_way=0.
var parrying=false       # A parry is asked for; on which side; and the way.
var parried=0
var parried_way=0.
var swing_way=0.         # The way round him that my cut is to come from,
var raised=false         # and that I keep it drawn back.
var goes_for=-1          # The place it is meant for.
var coil=-1.             # How long he has been winding himself back, s, or -1.
var heat=0.              # How hot the exchange is, 0..1.
var hint=-1              # The side a lesson wants him to point to, or -1.
var dawn=9.              # Since the bout began, s.
var show_help=false:
	set(v):
		show_help=v
		if help: help.visible=v
# ---- And what comes of it, for the lessons and the checks. ----
var hits=[]              # What his hits have cost: [where, how much, words, aimed, for how long still, where from his chest, which label].
var said=["",Color.WHITE,0.] # What has just come of a stroke.
var turned=0.            # He has just gone over to another side: for how long it is still lit up, s.

# One square with marks on it: it is recorded once, and then only moved, made bigger, and told what to show.
class Mark extends Node2D:
	var mat
	var was={}
	func _init(kind):
		mat=Style.made("marks",{"kind":kind,"red":RED,"blue":BLUE,"gold":GOLD,"ink":INK})
		material=mat
	func _draw(): draw_rect(Rect2(-1,-1,2,2),Color.WHITE)
	func put(k,v):
		if was.get(k)==v: return
		was[k]=v
		mat.set_shader_parameter(k,v)
	func reach(h):
		if h.distance_squared_to(was.get(&"half_size",Vector2.ZERO))<.25: return
		scale=h
		put(&"half_size",h)

var u=0.                 # The height of the picture / 800: every size goes by it.
var size_was=Vector2.ZERO
var eye_blood
var dust
var round_him
var open_mark
var his
var his_bar
var his_word
var hit_marks=[]
var aim
var mine
var my_bar
var my_words
var seconds
var line
var line_word
var dark
var title_word
var under_word
var notice_word
var help
var all_marks=[]
var words=[]             # Every label: [it, its size at 800, its width].

func _ready():
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter=MOUSE_FILTER_IGNORE
	dust=mark(4)
	round_him=mark(0)
	open_mark=mark(3)
	his=at_place()
	his_bar=mark(2,his)
	his_word=word_at(his,BOLD,16,360)
	for k in 3:
		var n=at_place()
		hit_marks.append([n,word_at(n,BOLD,20,160)])
	aim=mark(1)
	mine=at_place()
	my_bar=mark(2,mine)
	my_words=word_at(mine,BOLD,16,520,HORIZONTAL_ALIGNMENT_LEFT)
	seconds=word_at(mine,BOLD,22,60,HORIZONTAL_ALIGNMENT_LEFT)
	line=at_place()
	line_word=word_at(line,BOLD,20,400)
	dark=ColorRect.new()
	dark.mouse_filter=MOUSE_FILTER_IGNORE
	dark.visible=false
	add_child(dark)
	title_word=word_at(self,TITLE,46,1000)
	under_word=word_at(self,SANS,20,1000)
	notice_word=word_at(self,SANS,16,900)
	help=ColorRect.new()
	help.color=Color(.05,.045,.04,.72)
	help.mouse_filter=MOUSE_FILTER_IGNORE
	add_child(help)
	var keys=[]
	var says=[]
	for h in HELP:
		keys.append(h[0])
		says.append(h[1])
	help_words=[word_at(help,BOLD,14,170,HORIZONTAL_ALIGNMENT_LEFT),word_at(help,SANS,14,330,HORIZONTAL_ALIGNMENT_LEFT)]
	help_words[0].text="\n".join(keys)
	help_words[1].text="\n".join(says)
	help.visible=show_help
	lay_out()
	warm_up.call_deferred()
var help_words=[]

const SANS=preload("res://art/fonts/DMSans_400Regular.ttf")
const BOLD=preload("res://art/fonts/DMSans_700Bold.ttf")
const TITLE=preload("res://art/fonts/CormorantGaramond_400Regular.ttf")

func mark(kind,where=self):
	var m=Mark.new(kind)
	where.add_child(m)
	all_marks.append(m)
	return m

# (What moves hangs under one of these: a label by itself would go from pixel to pixel.)
func at_place():
	var n=Node2D.new()
	add_child(n)
	return n

func word_at(where,font,big,wide,align=HORIZONTAL_ALIGNMENT_CENTER):
	var l=Label.new()
	l.label_settings=LabelSettings.new()
	l.label_settings.font=font
	l.label_settings.font_color=INK
	l.label_settings.outline_color=Color(.07,.06,.07,.75)
	l.horizontal_alignment=align
	l.mouse_filter=MOUSE_FILTER_IGNORE
	where.add_child(l)
	words.append([l,big,wide])
	return l

# Sizes, for this height of the picture. Once, and when the window changes.
func lay_out():
	size_was=get_viewport_rect().size
	u=size_was.y/800.
	for m in all_marks: m.put(&"u",u)
	for w in words:
		w[0].label_settings.font_size=int(round(w[1]*u))
		w[0].label_settings.outline_size=int(round(5.*u))
		w[0].size=Vector2(w[2]*u,0)
	his_word.position=Vector2(-180.,-34.)*u
	line_word.position=Vector2(-200.,-14.)*u
	for h in hit_marks: h[1].position=Vector2(-80.,-16.)*u
	my_words.position=Vector2(-110.,-37.)*u
	seconds.position=Vector2(122.,-19.)*u
	mine.position=Vector2(size_was.x*.5,size_was.y-34.*u)
	my_bar.reach(Vector2(132.,16.)*u)
	my_bar.put(&"bar_form",Vector4(220.*u,7.*u,3.*u,0.))
	his_bar.reach(Vector2(64.,14.)*u)
	his_bar.put(&"bar_form",Vector4(110.*u,6.*u,2.*u,0.))
	aim.reach(Vector2(40.,40.)*u)
	dust.position=size_was*.5
	dust.reach(size_was*.5)
	dark.size=size_was
	title_word.position=Vector2(size_was.x*.5-500.*u,size_was.y*.065)
	under_word.position=title_word.position+Vector2(0,60.*u)
	notice_word.position=Vector2(size_was.x*.5-450.*u,28.*u)
	var tall=help_words[0].get_minimum_size().y+24.*u
	help.size=Vector2(530.*u,tall)
	help.position=Vector2(20.*u,size_was.y-tall-20.*u)
	help_words[0].position=Vector2(16.,12.)*u
	help_words[1].position=Vector2(188.,12.)*u

# Everything is drawn once as good as unseen before it is wanted: or the first stroke of the first fight would stand still
# while the shader and the letters are made.
func warm_up():
	var n=Node2D.new()
	n.modulate.a=.01
	get_parent().add_child(n)
	var m=Mark.new(0)
	m.scale=Vector2(4,4)
	n.add_child(m)
	for w in words:
		var l=Label.new()
		l.label_settings=w[0].label_settings
		l.position.y=n.get_child_count()*46.
		l.text="0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIKLMNOPRSTWY:.,·'"
		n.add_child(l)
	for k in 3: await get_tree().process_frame
	n.queue_free()

# ---- What is said. ----
# (Kept for the lessons and the checks: what has come of a stroke is seen, and heard, and not read.)
func word(text,color):
	said=[text,color,1.1]

var notice_for=0.
func say(text,_color=INK,big=false):
	if big:
		title(text)
		return
	notice_word.text=text
	notice_for=1.6

var title_for=0.
var title_shown=0.
func title(text,under="",life=2.6):
	title_word.text=text
	if state!=null and int(state.terms)==1 and under!="the best of six": under=("You %d  ·  He %d" % [int(state.won[0]),int(state.won[1])])+("" if under=="" else "\n"+under)
	under_word.text=under
	title_for=life

var note_text=""
var note_for=0.
func note(text,life):
	note_text=text
	note_for=life

var perfect_for=0.
func met(perfect):
	if perfect: perfect_for=.28

var new_wound=-1
var new_wound_for=0.
func wounded(who,place):
	if who==1:
		new_wound=place
		new_wound_for=2.5

func hit(at,cost,praise,aimed):
	# (One stroke may go through two parts of him: it is told as one.)
	if hits.size() and hits[0][4]>.98:
		var h=hits[0]
		h[1]+=cost
		if aimed>h[3]:
			h[2]=praise
			h[3]=aimed
		show_hit(h)
		return
	if hits.size()>2: hits.pop_back()
	var free=0
	while hits.any(func(h): return h[6]==free): free+=1
	hits.push_front([at,cost,praise,aimed,1.1,at-foe if foe.x>-900. else Vector2.ZERO,free])
	show_hit(hits[0])

func show_hit(h):
	var l=hit_marks[h[6]][1]
	l.text=str(int(round(h[1])))
	l.label_settings.font_size=int(round((28. if h[3]>0 else 20.)*u))
	l.self_modulate.a=.6 if str(h[2]).contains("Glancing") else 1.

# A new bout, or no more of this one.
func clear():
	hits=[]
	for h in hit_marks: h[0].visible=false
	said=["",Color.WHITE,0.]
	note_for=0.
	note_text=""
	line_word.text=""
	title_for=0.
	title_shown=0.
	title_word.self_modulate.a=0.
	under_word.self_modulate.a=0.
	notice_for=0.
	perfect_for=0.
	new_wound_for=0.
	turned=0.
	blood_was=[-1.,-1.]
	blood_since=[9.,9.]
	slides={}

# ---- Every frame. ----
# `dt` goes as the duel goes (slowly in slow time, not at all while a blow holds it), `real` by the clock on the wall.
var shown={}             # How far each thing is faded in, 0..1.
func fades(k,on,dt,up,down):
	var a=shown.get(k,0.)
	a=minf(a+dt/up,1.) if on else maxf(a-dt/down,0.)
	shown[k]=a
	return a

# A mark that is seen and goes over to another side slides there, and does not hop.
var slides={}
func slid(k,way,seen,dt):
	var s=slides.get(k)
	if s==null or not seen:
		s=[way,0.]
		slides[k]=s
	var by=wrapf(way-s[0],-PI,PI)
	if absf(by)>.2: s[1]=wrapf(s[1]-by,-PI,PI)
	s[0]=way
	s[1]*=exp(-dt*30.)
	return way+s[1]

# The way to something round him, on the screen: mine as I see it, his the other way about.
func dir(way,of_his): return Vector2(-sin(way) if of_his else sin(way),-cos(way))

# The parry he holds is where the stroke comes: as the duel itself will judge it (Combatant::covers; main.gd, covered).
func on_mark():
	var me=state.m[0]
	var him=state.m[1]
	if coming<0 or me.doing!="parrying" or (coming==0)!=(int(me.cut)==6): return false
	if coming>0 and absf(wrapf(float(me.way)-float(him.way),-PI,PI))>.60: return false
	if not exact: return true
	var goal=foe+(dir(coming_way,true)*1.05*ring if coming>0 else Vector2.ZERO)
	return (size_was*.5+cursor).distance_to(goal)<=ring*(.30 if coming==0 else .40)

var coming_was=-1
var mine_is_his=false    # The parry was on the mark when it was last seen.
var thrust_was=false
func tick(dt,real):
	if state==null: return
	if get_viewport_rect().size!=size_was: lay_out()
	said[2]-=dt
	turned-=dt
	dawn+=real
	if coming>=0 and coming_was>=0 and coming!=coming_was: turned=.35
	coming_was=coming
	age_hits(dt)
	note_for-=dt
	perfect_for-=dt
	new_wound_for-=dt
	notice_for-=real
	title_for-=real
	if not visible: return
	var me=state.m[0]
	var him=state.m[1]
	var fighting=int(state.halted)<0 and int(state.over)<0
	var blinded=float(me.blind)>.35
	if int(me.hurt[0])>0 or eye_blood!=null: bloodied(size_was,int(me.eye),int(me.hurt[0]))
	dust.visible=float(me.blind)>0.
	if dust.visible: dust.put(&"dust",clampf(float(me.blind)/.9,0.,1.))
	var seen=fades("all",fighting and not blinded,dt if fighting else real,.10,.15)
	var there=foe.x>-900.
	marks_round_him(me,dt,seen,there and me.armed)
	where_open(me,dt,seen)
	at_the_aim(me,dt,fades("aim",fighting,real,.10,.15))
	bar_of(0,mine,my_bar,me,dt)
	my_state(me)
	if over_him.x>-900. and not him.dead:
		his.visible=true
		his.position=Vector2(clampf(over_him.x,130.,size_was.x-130.),maxf(over_him.y-14.*u,44.*u))
		bar_of(1,his,his_bar,him,dt)
		his_state(him,fighting)
	else: his.visible=false
	the_line(me,him,dt,fighting)
	var night=darkness()
	dark.visible=night>0.
	if dark.visible: dark.color=Color(.02,.015,.012,night)
	title_shown=minf(title_shown+real/.2,1.) if title_for>0. else maxf(title_shown-real/.4,0.)
	faded(title_word,title_shown)
	faded(under_word,title_shown)
	faded(notice_word,clampf(notice_for/.3,0.,1.))

func faded(l,a):
	l.visible=a>.004 and l.text!=""
	if l.visible and l.self_modulate.a!=a: l.self_modulate.a=a

func marks_round_him(me,dt,seen,can):
	# His stroke: a crescent outside the ring, a circle in the middle for a thrust.
	var cut=fades("cut",coming>0 and can,dt,.05,.15 if coming<0 else .07)
	var thrust=fades("thrust",coming==0 and can,dt,.05,.15 if coming<0 else .07)
	if coming>=0: mine_is_his=on_mark()
	var blue=fades("met",mine_is_his,dt,.04,.04)
	var way=dir(slid("his",coming_way,cut>0.,dt),true) if coming>0 or not slides.has("his") else dir(slides["his"][0]+slides["his"][1],true)
	var near=clampf(coming_near,0.,1.) if coming>=0 else shown.get("near",0.)
	shown["near"]=near
	# (What comes from the side of the eye with blood in it is seen the worse.)
	var dim=1.
	if coming in [2,3,5,6] and int(me.hurt[0])>0 and not mine_is_his:
		if signf(cos(deg_to_rad(SIDES[coming][1])))==(-1. if int(me.eye)==1 else 1.): dim=[1.,.60,.42,.30][int(me.hurt[0])]
	# My parry: a blue band inside it.
	var parries=parrying and me.doing=="parrying" and can
	if parries: thrust_was=int(me.cut)==6
	var ward=fades("ward",parries and not thrust_was,dt,.04,.12)
	var ward_mid=fades("ward_mid",parries and thrust_was,dt,.04,.12)
	var ward_to=dir(slid("mine",parried_way,ward>0.,dt),true) if parries else dir(slides["mine"][0]+slides["mine"][1],true) if slides.has("mine") else Vector2.UP
	# My cut: a dart inside it, small while he only points.
	var does=str(me.doing)
	var back=raised and does in ["raising","raised"]
	var drawn=fades("drawn",back,dt,.08,.12)
	var swing=fades("swing",can and not parrying,dt,.08,.10)
	var full=1. if does=="raised" else clampf(float(me.through),0.,1.) if does=="raising" else 0.
	# My turn.
	var turn=fades("turn",float(me.open)>0. and can and perfect_for<=0.,dt,.06,.12)
	if float(me.open)>0.: shown["left"]=clampf(float(me.open)/RIPOSTE,0.,1.)
	var perfect=fades("perfect",perfect_for>0. and can,dt,.03,.12)
	var hinted=hint>=0
	var thin=fades("thin",can and (coming>=0 or parries or back or float(me.open)>0.),dt,.06,.15)
	round_him.visible=foe.x>-900. and seen>0. and maxf(maxf(maxf(cut,thrust),maxf(ward,ward_mid)),maxf(maxf(swing,turn),maxf(perfect,thin)))+float(hinted)>.004
	if not round_him.visible: return
	var w=clampf(.17*ring,11.*u,20.*u)
	var m=round_him
	m.position=foe
	m.reach(Vector2.ONE*(ring*1.34+2.*w+8.*u))
	m.put(&"show",seen)
	m.put(&"R",ring)
	m.put(&"w",w)
	m.put(&"his",Vector4(way.x,way.y,near,cut*dim))
	m.put(&"his_thrust",Vector4(near,thrust,0,0))
	m.put(&"his_look",Vector4(blue,clampf(turned/.30,0.,1.),1. if near>=1. else 0.,0))
	m.put(&"ward",Vector4(ward_to.x,ward_to.y,ward,ward_mid))
	var s=dir(slid("swing",swing_way,swing>0. and back,dt),false)
	m.put(&"swing",Vector4(s.x,s.y,full,swing))
	m.put(&"drawn",drawn)
	m.put(&"turn",Vector4(shown.get("left",0.),turn,perfect,thin))
	var h=Vector4.ZERO
	if hint==0: h.w=1.
	elif hint>0:
		var a=deg_to_rad(SIDES[hint][1])
		h=Vector4(cos(a),-sin(a),1.,0.)
	m.put(&"hint",h)
const RIPOSTE=.80        # (Core: timing::riposte.)

func where_open(me,dt,seen):
	var does=str(me.doing)
	var wanted=opening.x>-900. and me.armed and (coming<0 or float(me.open)>0. or raised)
	var a=fades("open",wanted,dt,.12,.12)*seen*(1.-.85*behind_me)
	open_mark.visible=a>.004 and opening.x>-900.
	if not open_mark.visible: return
	var big=clampf(.8*open_ring,6.*u,14.*u)
	open_mark.position=opening
	open_mark.reach(Vector2.ONE*(big+4.*u))
	open_mark.put(&"diamond",Vector2(big,1. if on_opening() else 0.))
	open_mark.put(&"show",a)

func on_opening(): return opening.x>-900. and (size_was*.5+cursor).distance_to(opening)<open_ring

func at_the_aim(me,dt,seen):
	aim.visible=seen>.004
	if not aim.visible: return
	var does=str(me.doing)
	var cannot=does in ["recovering","beaten","hurt","down","on the floor"] or float(me.lodged)>.01 or float(me.wind)<.10 and float(me.open)<=0.
	var dim=1.-.6*fades("cannot",cannot,dt,.06,.06)
	aim.position=size_was*.5+cursor
	aim.put(&"show",seen)
	aim.put(&"aim",Vector4((4.+17.*(1.-float(me.steady)))*u,dim,1. if on_opening() else 0.,1. if me.armed else 0.))
	# One ring round it, for the one thing he waits for: to parry again, his lunge, his swing with all he has.
	var what=0.
	var much=0.
	var a=1.
	if me.armed:
		if float(me.wards)>=0.:
			what=1.
			much=clampf(float(me.wards),0.,1.)
		elif coil>=0.:
			what=3.
			var from=0.
			for k in 3:
				much+=clampf((coil-from)/(marks[k]-from),0.,1.)
				from=marks[k]
			# (Held too long it is lost: it grows faint before.)
			a=1.-.65*clampf((coil-2.)/.6,0.,1.)
		elif raised and float(me.charge)>.02 and does in ["raising","raised"]:
			what=2.
			much=clampf(float(me.charge),0.,1.)
	var on=fades("meter",what>0.,dt,.05,.12)
	if what>0.: meter_was=Vector4(what,much,a,0.)
	aim.put(&"meter",Vector4(meter_was.x,meter_was.y,meter_was.z*on,0.))
var meter_was=Vector4.ZERO

# ---- How they are. ----
# (Of the whole of him, whatever has done it: see core/trauma.hpp.)
func left_of(m): return 0. if m.dead else clampf(1.-float(m.harm),0.,1.)
var blood_was=[-1.,-1.]  # What the bar still shows of what has just been lost,
var blood_since=[9.,9.]  # and since when.
var blood_now=[-1.,-1.]
func bar_of(k,_where,b,m,dt):
	var now=left_of(m)
	if blood_was[k]<now or blood_was[k]<0.: blood_was[k]=now
	# (A blow starts the time anew; what only runs out of him does not.)
	if blood_now[k]-now>.004: blood_since[k]=0.
	blood_now[k]=now
	blood_since[k]+=dt
	if blood_since[k]>.3: blood_was[k]=maxf(now,blood_was[k]-maxf(blood_was[k]-now,.02)*dt/.10)
	b.put(&"bar",Vector4(snappedf(now,.002),snappedf(blood_was[k],.002),snappedf(clampf(float(m.wind),0.,1.),.002),1. if spurts(m) else 0.))

func spurts(m): return float(m.spurts)>.0004 and not m.dead

# What is the matter with one place on him. A cut tendon is named: that limb will not bear him as the others do.
const CORD=["knee tendon cut","hamstring cut","heel tendon cut","foot tendon cut","elbow tendon cut","wrist tendon cut"]
func cord_of(m,k):
	var c=int(m.cords[0]) if k==1 else int(m.cords[1]) if k==2 else int(m.cords[2])|int(m.cords[3]) if k==5 else 0
	for i in 6: if c>>i&1: return i
	return -1
func wound_of(m,k,worse):
	var c=cord_of(m,k)
	if c>=0: return CORD[c]
	return ("left " if int(m.lame)==1 else "right ")+WOUND[k][worse-1] if k==5 else WOUND[k][worse-1]
var my_hurt=-1
var my_seconds=-1
func my_state(me):
	# (The two worst, and only when they change.)
	var key_=0
	for k in 6: key_=key_*4+int(me.hurt[k])
	for c in me.cords: key_=key_*64+int(c)
	key_=key_*2+int(me.lame)
	if key_!=my_hurt:
		my_hurt=key_
		var all=[]
		for worse in [3,2,1]:
			for k in 6: if int(me.hurt[k])==worse and all.size()<2: all.append(wound_of(me,k,worse))
		my_words.text="  ·  ".join(all)
	var s=int(ceil((float(me.blood)-.45)/float(me.spurts))) if spurts(me) else -1
	if s!=my_seconds:
		my_seconds=s
		seconds.text=str(s) if s>=0 else ""
	my_bar.put(&"bar_form",Vector4(220.*u,7.*u,3.*u,1. if int(me.dust)>0 else 0.))

var his_key=""
func his_state(him,fighting):
	# (Of a dead man there is nothing more to say: the title says it.)
	var k=-1 if him.dead else goes_for if raised and fighting else new_wound if new_wound_for>0. else -1
	var worse=int(him.hurt[k]) if k>=0 else 0
	var key_=str([k,worse,cord_of(him,k) if k>=0 else -1,int(him.lame)])
	if key_!=his_key:
		his_key=key_
		his_word.text="" if k<0 else PLACE[k] if worse==0 else wound_of(him,k,worse)

func age_hits(dt):
	for h in hits: h[4]-=dt
	while hits.size() and hits[-1][4]<=0.: hits.pop_back()
	for k in 3: hit_marks[k][0].visible=false
	for h in hits:
		var n=hit_marks[h[6]][0]
		n.visible=true
		n.position=(foe+h[5] if foe.x>-900. else h[0])+Vector2(26.,-14.)*u
		n.modulate.a=clampf(h[4]/.4,0.,1.)

# One line, under the ring, for what cannot be seen. What matters most is said.
func the_line(me,him,dt,fighting):
	var s=""
	if fighting:
		if not me.armed and int(me.stage)<5: s="Taking it up" if str(me.doing)=="taking up his sword" else "" if str(me.doing)=="down" else "Hold G: take up your sword"
		elif int(me.stage)==5: s="Move to crawl: you will not get up again"
		elif float(me.rise)>0. and float(me.rise)<4.: s="Down: move to crawl, hold C to stay low"
		elif float(me.open)>0. and int(me.wrests)==1 and him.armed: s="F: take his sword"
		elif note_for>0.: s=note_text
		elif str(me.refused) in REFUSED and (float(state.t)-float(me.refused_at))/240.<.8: s=REFUSED[str(me.refused)]
	if s!="" and s!=line_word.text: line_word.text=s
	var a=fades("line",s!="",dt,.06,.20)
	line.visible=a>.004 and fighting
	if not line.visible: return
	line_word.self_modulate.a=a
	if foe.x>-900.: line.position=Vector2(clampf(foe.x,200.*u,size_was.x-200.*u),minf(foe.y+ring+45.*u,size_was.y-110.*u))
const REFUSED={"out of breath":"Out of breath","no dust in your hand (kneel to take some up)":"No dust: kneel","your left arm is no use":"Left arm useless"}

# Between two bouts it goes dark for a moment.
func darkness():
	if state==null or int(state.terms)!=1: return 0.
	if int(state.halted)>=0:
		if state.over>=0: return clampf(1.-dawn/.45,0.,1.)
		return 0. if int(state.mortal)==1 or state.m[0].out or state.m[1].out else clampf(((state.t-state.halted)/240.-2.15)/.42,0.,1.)
	return clampf(1.-dawn/.45,0.,1.)

# Blood in one eye: it runs down over that side of what he sees (art/eye.gdshader). It lies under all that is told here.
func bloodied(screen,left,much):
	if eye_blood==null:
		eye_blood=ColorRect.new()
		eye_blood.material=Style.made("eye")
		eye_blood.mouse_filter=MOUSE_FILTER_IGNORE
		add_child(eye_blood)
		move_child(eye_blood,0)
	eye_blood.visible=much>0
	if much<1: return
	# (No wider than it can reach.)
	var wide=minf(screen.y*(.060+.038*much)*3.9,screen.x)
	eye_blood.size=Vector2(wide,screen.y)
	eye_blood.position=Vector2(0. if left==1 else screen.x-wide,0)
	for v in [["gore",1. if gore else 0.],["much",float(much)],["left",float(left)],["size",Vector2(wide,screen.y)],["t",state.t/240.]]: eye_blood.material.set_shader_parameter(v[0],v[1])
