extends Control
# What the player is shown while he fights: blood and breath, the side
# chosen, what he has just been refused and why, and what has just happened.
const BLUE=Color("6f97c9")
const RED=Color("c9705f")
const INK=Color("f3ede0")
const DIM=Color(.95,.93,.88,.55)
var sans=preload("res://art/fonts/DMSans_400Regular.ttf")
var bold=preload("res://art/fonts/DMSans_700Bold.ttf")
var mono=preload("res://art/fonts/DMMono_400Regular.ttf")
var state
var side=0               # The side of the guard he points to: main.gd, SIDES.
var cursor=Vector2.ZERO  # Where he points, from the middle of the screen,
var foe=Vector2.ZERO     # The other man's chest on the screen, and how big the ring round him is.
var ring=100.
var over_him=Vector2.ZERO# Over his head.
var tip=Vector2.ZERO     # Where the point of the sword is seen.
var opening=Vector2(-999,-999) # Where he is open, and how near it one has to be, pixels.
var open_ring=12.
var heat=0.              # How hot the exchange is, 0..1.
var pulse=0.             # Blades have just met: stronger the longer it goes on.
var hits=[]              # What his hits have cost: [where, how much, words, aimed, how long it is still shown].
var marked=0.            # The cross that says a hit has told.
var marked_well=false
var hint=-1              # The side a lesson wants him to point to, or -1.
var swing=1              # The side an attack would go in on: main.gd, SIDES.
var coming_near=0.       # How near it is, 0..1.
var coming=-1            # The side his stroke is to be parried on, or -1.
var said=["",Color.WHITE,0.] # What has just come of a stroke.
var raised=false         # He keeps an attack drawn back,
var parried=0             # The side he is really parrying on.
var parrying=false       # or a parry; asked for, not yet done.
var banners=[]
var show_help=true
const GOLD=Color("f2c867")
const GUARD=Color("8fc1f0")
# Of each side: its name, the way to it in degrees, and half its breadth.
const SIDES=[["Middle",0,0],["Above",90,25],["Upper right",38,22],["Right",-10,22],["Below",-90,34],["Left",190,22],["Upper left",142,22]]
const CUTS=["Downward cut","Cut from the right","Cut from the left","Level cut from the right","Level cut from the left","Rising cut","Thrust"]
const HELP=[
	["Move the mouse","aim: your sword's point follows"],
	["Gold diamond","where he is open: a hit there is worth most"],
	["Hold left, let go","draw back, then strike on the side of him you point at"],
	["The same, at his middle","a thrust exactly where you aim; held a little longer, a lunge"],
	["Turn while you hold","show him one side and strike on another"],
	["Red mark round him","his stroke: aim there and hold right, or Shift, to parry"],
	["Blow upon blow","without a pause both of you get quicker, and hits tell more"],
	["Space, with W A S D","skip that way; W, then a thrust at once: a running lunge"],
	["W A S D    Z  X","step, lean"],
	["C   B","crouch, kneel"],
	["Hold G","take up your sword"],
	["Without honour",""],
	["Q, close to him","take hold of him; after a perfect parry, tear the sword from his hand"],
	["Body to body","left: your dagger. Right or Shift: pin his arm. E: throw him. Space: tear loose"],
	["E    F","shove him, or your hilt in his face if you aim there; kick his leg"],
	["R","a handful of dust in his eyes; kneel to take up another"],
	["V   T   H   Esc","view, slow time, this list, pause"],
]

func _ready():
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	mouse_filter=MOUSE_FILTER_IGNORE

func word(text,color):
	said=[text,color,1.1]

func say(text,color,big=false):
	banners.push_front([text,color,3.4 if big else 2.4,big])
	if banners.size()>6:
		banners.pop_back()

func hit(at,cost,words,aimed):
	# (One stroke may go through two parts of him: it is told as one.)
	if hits.size() and hits[0][4]>.98:
		var h=hits[0]
		h[1]+=cost
		if aimed>h[3]:
			h[2]=words
			h[3]=aimed
	else: hits.push_front([at,cost,words,aimed,1.1])
	if hits.size()>4: hits.pop_back()
	marked=.28
	marked_well=aimed>0

func _process(dt):
	said[2]-=dt
	pulse=maxf(pulse-dt*2.6,0.)
	marked-=dt
	for h in hits: h[4]-=dt
	hits=hits.filter(func(h): return h[4]>0.)
	for b in banners:
		b[2]-=dt
	banners=banners.filter(func(b): return b[2]>0)
	queue_redraw()

func text(font,at,s,size,color,align=HORIZONTAL_ALIGNMENT_LEFT,width=-1):
	draw_string_outline(font,at,s,align,width,size,5,Color(0,0,0,.45*color.a))
	draw_string(font,at,s,align,width,size,color)

func bar(at,width,m,color,name,right):
	var fill=clampf((m.blood-.45)/.55,0.,1.)
	draw_rect(Rect2(at,Vector2(width,10)),Color(0,0,0,.38))
	var w=width*fill
	draw_rect(Rect2(at+Vector2(width-w if right else 0.,0),Vector2(w,10)),color)
	draw_rect(Rect2(at+Vector2(0,14),Vector2(width,4)),Color(0,0,0,.30))
	var v=width*clampf(m.wind,0.,1.)
	draw_rect(Rect2(at+Vector2(width-v if right else 0.,14),Vector2(v,4)),Color("e2c77a") if m.wind>.12 else Color("c06a4c"))
	var words="%d%% blood" % int(round(fill*100.))
	if m.loses>.0004:
		words+="   losing %.1f a second" % (m.loses/.55*100.)
	if m.dead: words="dead"
	elif m.out: words="senseless"
	var a=HORIZONTAL_ALIGNMENT_RIGHT if right else HORIZONTAL_ALIGNMENT_LEFT
	text(bold,at+Vector2(0,-8),name,17,INK,a,width)
	text(mono,at+Vector2(0,36),words,13,DIM if m.loses<.004 else Color("f0b7a4"),a,width)
	var hurt=weak(m)
	if hurt!="":
		text(sans,at+Vector2(0,55),hurt,13,Color("f0b7a4"),a,width)

const LIMBS=[["sword arm",[6,7,8]],["left arm",[14,15,16]],["right leg",[21,22]],["left leg",[25,26]]]
func weak(m):
	var s=[]
	for l in LIMBS:
		var least=1.
		for k in l[1]:
			least=minf(least,m.left[k])
		if least<.85:
			s.append(l[0]+(" useless" if least<.25 else " weak" if least<.6 else " hurt"))
	if s.size()==4 and m.left[6]<.25 and m.left[14]<.25 and m.left[21]<.25: s=["he cannot move" if m==state.m[1] else "you cannot move"]
	elif m.left[21]<.25 and m.left[25]<.25:
		s=s.filter(func(x): return not x.contains("leg"))
		s.append("both legs useless")
	if m.breath<.75:
		s.append("short of breath")
	return ", ".join(s)

# Dust in his eyes: brown blots over everything, that clear by and by.
var blots=[]
func dusted(size,left):
	if blots.is_empty():
		var r=RandomNumberGenerator.new()
		r.seed=7
		for i in 34: blots.append([Vector2(r.randf(),r.randf()),r.randf_range(.05,.20),r.randf_range(.35,1.)])
	var much=clampf(left/.9,0.,1.)
	draw_rect(Rect2(Vector2.ZERO,size),Color(.33,.26,.18,.50*much))
	for b in blots:
		for k in 3: draw_circle(b[0]*size,b[1]*size.y*(1.-.24*k),Color(.36,.28,.19,.30*b[2]*much))

func _draw():
	if state==null:
		return
	var W=get_viewport_rect().size.x
	var H=get_viewport_rect().size.y
	var me=state.m[0]
	if me.blind>0.: dusted(Vector2(W,H),me.blind)
	var him=state.m[1]
	bar(Vector2(34,44),330,me,BLUE,"You",false)
	draw_circle(Vector2(372,53),6.,Color(.62,.50,.34,.95) if int(me.dust)>0 else Color(1,1,1,.12))
	if me.doing!="clinched": his_bar(him)
	field(Vector2(W,H),me)
	# What he is doing, and what he could not do.
	var doing=me.doing
	if me.lodged>.01:
		doing="your blade is in him, %d cm" % int(me.lodged*100.)
	elif doing in ["raising","raised","striking","lunging"]:
		var c=get_parent().get_parent().called(0,int(me.cut) if int(me.act)==1 else 6 if int(me.act)==2 else 7)
		doing=c[0]+("  ·  "+c[1] if c[1]!=c[0] else "")
	elif doing=="down":
		doing=""
	elif doing=="taking up his sword":
		doing="Taking up your sword"
	elif doing=="unarmed":
		doing="Your sword is on the floor: hold G"
	if doing in ["on guard","recovering","parrying","beaten","hurt"]: doing=""
	if me.open>0. and me.armed: doing="Strike back!  (Q: tear his sword from his hand)" if int(me.wrests)==1 and him.armed else "Strike back!"
	if me.doing=="clinched": doing=""
	text(sans,Vector2(W*.5-300,H-62),doing,18,INK,HORIZONTAL_ALIGNMENT_CENTER,600)
	var since=(state.t-me.refused_at)/240.
	if me.refused!="" and since<1.3:
		text(bold,Vector2(W*.5-300,H-90),"Not now: "+me.refused,16,Color("f0b48a",1.-since/1.3),HORIZONTAL_ALIGNMENT_CENTER,600)
	var y=112.
	for b in banners:
		var a=clampf(b[2],0.,1.)
		var col=b[1]
		if b[3]: y+=7
		col.a=a
		text(bold,Vector2(W*.5-400,y),b[0],26 if b[3] else 19,col,HORIZONTAL_ALIGNMENT_CENTER,800)
		y+=34 if b[3] else 25
	if show_help:
		var x=34.
		var top=H-30.-HELP.size()*21.
		draw_rect(Rect2(x-14,top-26,664,HELP.size()*21+36),Color(0,0,0,.50))
		for i in HELP.size():
			text(bold,Vector2(x,top+i*21),HELP[i][0],13,INK)
			text(sans,Vector2(x+190,top+i*21),HELP[i][1],13,DIM)
	else:
		text(sans,Vector2(34,H-26),"H: how to play",13,DIM)


# The mark in the middle below: six sides and the middle. The chosen one is
# gold, and an arrow shows the way the blade will go from there. In a parry
# that side turns blue. Under it, what the two buttons would do now.
func wedge(c,from_r,to_r,mid,half,color):
	var pts=PackedVector2Array()
	for i in 13:
		var a=deg_to_rad(-(mid-half+2.*half*i/12.))
		pts.append(c+Vector2.from_angle(a)*to_r)
	for i in 13:
		var a=deg_to_rad(-(mid+half-2.*half*i/12.))
		pts.append(c+Vector2.from_angle(a)*from_r)
	draw_colored_polygon(pts,color)

# Over the other man's head, wherever he goes: his blood and his breath.
func his_bar(m):
	if over_him.x<-900.: return
	var w=132.
	var at=over_him-Vector2(w*.5,0)
	var fill=clampf((m.blood-.45)/.55,0.,1.)
	draw_rect(Rect2(at-Vector2(1,1),Vector2(w+2,15)),Color(0,0,0,.45))
	draw_rect(Rect2(at,Vector2(w*fill,8)),RED)
	draw_rect(Rect2(at+Vector2(0,10),Vector2(w*clampf(m.wind,0.,1.),3)),Color("e2c77a") if m.wind>.12 else Color("c06a4c"))
	var words="dead" if m.dead else weak(m)
	if words!="": text(sans,at+Vector2(-60,-7),words,12,Color("f0b7a4"),HORIZONTAL_ALIGNMENT_CENTER,w+120)

# Round the other man: red where his stroke is coming from, blue where it is
# being parried. He carries it with him; aim there to parry. On him, where he
# is open. And the player's own aim.
func field(screen,me):
	var does=me.doing
	var parry=parrying and does=="parrying"
	var c=foe
	var R=ring
	var wide=clampf(R*.15,9.,20.)
	# (He sees no marks through the dust.)
	if me.blind>.35:
		aim_mark(screen*.5+cursor,me,false)
		return
	if me.doing=="clinched":
		body_to_body(screen,me)
		tell_hits(screen)
		return
	if me.armed and (coming>=0 or parrying):
		for k in range(1,SIDES.size()):
			var s=SIDES[k]
			wedge(c,R,R+wide*.45,s[1],s[2],Color(1,1,1,.18))
		if parry and parried>0:
			wedge(c,R-2.,R+wide,SIDES[parried][1],SIDES[parried][2],GUARD)
		elif parry:
			draw_arc(c,R*.45,0,TAU,40,GUARD,5.,true)
	if coming>=0:
		# It fills as he draws back, and flares as it comes.
		var now=coming_near>=1.
		var red=Color("ff4f35") if now else Color("e2604c")
		if parry and coming==parried: red=GUARD
		if coming>0:
			var s=SIDES[coming]
			wedge(c,R,R+wide*1.5,s[1],s[2],Color(red,.28))
			wedge(c,R,R+wide*1.5*coming_near+1.,s[1],s[2]+(5. if now else 0.),Color(red,.95))
		else:
			draw_arc(c,R*.45,0,TAU,40,Color(red,.28),8.,true)
			draw_arc(c,R*.45,-PI*.5,-PI*.5+TAU*coming_near,40,Color(red,.95),8.,true)
	var at=screen*.5+cursor
	# Where he is open.
	var on_it=false
	if opening.x>-900. and me.armed:
		on_it=at.distance_to(opening)<open_ring
		var big=clampf(open_ring*.8,6.,16.)
		var pts=PackedVector2Array([opening+Vector2(0,-big),opening+Vector2(big,0),opening+Vector2(0,big),opening+Vector2(-big,0)])
		draw_colored_polygon(pts,Color(GOLD,.55 if on_it else .22))
		pts.append(pts[0])
		draw_polyline(pts,Color(0,0,0,.5),4.,true)
		draw_polyline(pts,GOLD,2.,true)
	if hint>=0 and foe.x>-900.:
		var beats=.55+.35*sin(Time.get_ticks_msec()*.006)
		if hint==0: draw_arc(c,R*.36,0,TAU,40,Color(1,1,1,beats),3.,true)
		else: wedge(c,R*1.62,R*1.62+wide*.8,SIDES[hint][1],SIDES[hint][2],Color(1,1,1,beats))
	# The side his attack goes in on: faint while he only points, plain when he is drawn back for it.
	if me.armed and foe.x>-900. and not parrying:
		var s=SIDES[swing]
		if swing==0: draw_arc(c,R*.36,0,TAU,40,Color(GOLD,.95 if raised else .30),4. if raised else 1.6,true)
		else: wedge(c,R*1.30,R*1.30+(wide*.9 if raised else wide*.35),s[1],s[2],Color(GOLD,.95 if raised else .40))
	# The point of the sword, if it has not come up with his aim yet.
	if me.armed and tip.distance_to(at)>14. and does=="on guard":
		draw_circle(tip,3.,Color(1,1,1,.55))
	aim_mark(at,me,on_it)
	# What he has gathered, by waiting.
	if raised and does in ["raising","raised"]:
		var full=me.charge>.9
		draw_arc(at,34.,0,TAU,40,Color(0,0,0,.4),6.,true)
		draw_arc(at,34.,-PI*.5,-PI*.5+TAU*maxf(me.charge,.02),40,Color("ff9a3c") if full else GOLD,4.,true)
		var words="With all you have" if full else "Lunge" if int(me.act)==3 else ""
		text(sans,at+Vector2(-150,62),words if does=="raised" else "",14,INK,HORIZONTAL_ALIGNMENT_CENTER,300)
	tell_hits(screen)

func tell_hits(screen):
	for h in hits:
		var a=clampf(h[4]*1.6,0.,1.)
		var p=h[0]+Vector2(34,-10-46.*(1.1-h[4]))
		var gold=h[3]>0
		text(bold,p,"%d" % int(round(h[1])),30 if gold else 21,Color(GOLD if gold else INK,a))
		if h[2]!="": text(bold,p+Vector2(0,17),h[2],14,Color(GOLD if gold else INK,a*.9))
	if said[2]>0.:
		var col=said[1]
		col.a=clampf(said[2]*2.,0.,1.)
		text(bold,Vector2(screen.x*.5-300,screen.y-118),said[0],24,col,HORIZONTAL_ALIGNMENT_CENTER,600)

# Body to body: the four things he can do, round the two of them, each where its key lies; what the other
# man is at, and which of the four answers it. The ring is the time that is left.
const LOCKS=[["stab","Left button","Dagger",Vector2(-1,0)],["pin","Hold right / Shift","Pin his arm",Vector2(1,0)],["throw","E","Throw him",Vector2(0,-1)],["loose","Space","Tear loose",Vector2(0,1)]]
const ANSWERS={"stab":["pin","He goes for his dagger",.70],"pin":["throw","He pins your arm",.10],"throw":["loose","He heaves at you",.50],"loose":["","He tears loose",.34]}
var both=Vector2.ZERO    # Where the middle of the two of them is seen.
var warned=true          # The marks that warn are wanted.
func body_to_body(screen,me):
	var him=state.m[1]
	var c=both.clamp(Vector2(330,280),Vector2(screen.x-330,maxf(screen.y*.5,281)))
	var his=str(him.lock)
	var answer=""
	var near=0.
	if his!="" and warned:
		answer=ANSWERS[his][0]
		# (Only while it can still be done.)
		for i in 4: if LOCKS[i][0]==answer and int(me.can)>>i&1==0: answer=""
		near=clampf(float(him.lock_t)/(float(him.heaves) if his=="throw" else ANSWERS[his][2]),0.,1.) if his!="pin" else 0.
	# (What is left of the time, over the four.)
	var left=clampf(1.-float(me.locked)/2.3,0.,1.)
	draw_rect(Rect2(c+Vector2(-75,-213),Vector2(150,4)),Color(0,0,0,.4))
	draw_rect(Rect2(c+Vector2(-75,-213),Vector2(150.*left,4)),Color(INK,.7))
	for i in 4:
		var l=LOCKS[i]
		var at=c+Vector2(l[3].x*225.,l[3].y*(178. if l[3].y<0. else 150.))
		var ready=int(me.can)>>i&1==1
		var mine=str(me.lock)==l[0]
		var gone=l[0]=="stab" and int(me.dagger[0])==2
		var asked=l[0]==answer and not mine
		var size=Vector2(150,46)
		var box=Rect2(at-size*.5,size)
		draw_rect(box,Color(0,0,0,.62 if asked or mine else .42))
		var tint=Color("ff4f35") if asked else GOLD if mine else INK
		if asked:
			# It fills as his act comes on: before it is full, this answers it.
			draw_rect(Rect2(box.position,Vector2(size.x*near,size.y)),Color(tint,.30))
			draw_rect(box,Color(tint,.75+.25*sin(Time.get_ticks_msec()*.02)),false,3.)
		elif mine: draw_rect(box,Color(GOLD,.9),false,2.5)
		var a=.35 if gone or not ready and not asked else 1.
		text(bold,at+Vector2(-75,-3),l[1],16,Color(tint,a),HORIZONTAL_ALIGNMENT_CENTER,150)
		text(sans,at+Vector2(-75,15),"No dagger" if gone else l[2],14,Color(INK if not asked else tint,a*.92),HORIZONTAL_ALIGNMENT_CENTER,150)
	if his!="" and warned: text(bold,c+Vector2(-250,-226),ANSWERS[his][1],20,Color("ff8a70"),HORIZONTAL_ALIGNMENT_CENTER,500)

# The aim: four strokes round a point. They stand apart while he is unsteady
# (running, skipping, struck), and close as he stands: then his thrust tells most.
# Each meeting of blades sends a ring out from it, stronger the longer the exchange goes on.
func aim_mark(at,me,on_it):
	var tint=GOLD if on_it or raised else INK
	if not me.armed: tint=Color(1,1,1,.4)
	var gap=4.+17.*(1.-me.steady)
	for way in [Vector2.RIGHT,Vector2.LEFT,Vector2.UP,Vector2.DOWN]:
		draw_line(at+way*(gap-1.),at+way*(gap+9.),Color(0,0,0,.6),4.5)
	for way in [Vector2.RIGHT,Vector2.LEFT,Vector2.UP,Vector2.DOWN]:
		draw_line(at+way*gap,at+way*(gap+8.),tint,2.5)
	draw_circle(at,2.4,Color(0,0,0,.6))
	draw_circle(at,1.5,tint)
	if pulse>0.:
		draw_arc(at,24.+30.*(1.-pulse),0,TAU,48,Color(INK.lerp(GOLD,heat),pulse*.6),3.*pulse+1.,true)
	# A hit that has told.
	if marked>0.:
		var far=11.+12.*(.28-marked)
		var col=Color(GOLD if marked_well else INK,clampf(marked*6.,0.,1.))
		for way in [Vector2(1,1),Vector2(-1,1),Vector2(1,-1),Vector2(-1,-1)]:
			var d=way.normalized()
			draw_line(at+d*far,at+d*(far+(12. if marked_well else 9.)),Color(0,0,0,col.a*.5),5.)
			draw_line(at+d*far,at+d*(far+(12. if marked_well else 9.)),col,3.)
