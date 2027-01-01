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
var behind_me=0.        # How far that mark is hidden behind his own body, 0..1.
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
var turned=0.            # He has just gone over to another side: for how long it is still lit up, s.
var coming_was=-1
var coming=-1            # The side his stroke is to be parried on, or -1.
var said=["",Color.WHITE,0.] # What has just come of a stroke.
var coil=-1.             # How long he has been winding himself back, s, or -1;
var moment=["",0.,0.]    # and how well his last thrust was timed: the word, 0..1, for how long still.
var swing_way=0.         # The way round him that my cut is to come from, that his comes from, and that I parry: main.gd, swing_way.
var coming_way=0.
var parried_way=0.
var raised=false         # He keeps an attack drawn back,
var parried=0             # The side he is really parrying on.
var parrying=false       # or a parry; asked for, not yet done.
var banners=[]
var show_help=true
const GOLD=Color("f2c867")
const GUARD=Color("8fc1f0")
const GOOD=Color("9fd08a")
# Of each side: its name, the way to it in degrees, and half its breadth.
const SIDES=[["Middle",0,0],["Above",90,25],["Upper right",41,22],["Right",-3,22],["Below",-90,34],["Left",183,22],["Upper left",139,22]]
const CUTS=["Downward cut","Cut from the right","Cut from the left","Level cut from the right","Level cut from the left","Rising cut","Thrust"]
const HELP=[
	["Move the mouse","aim: your sword's point follows"],
	["Gold diamond","where he is open: a hit there is worth most"],
	["Hold left, let go","swing from wherever round him you point: any direction"],
	["Turn while you hold","your arm goes round with you; far round, it is a feint"],
	["Q","a quick thrust where you aim"],
	["Hold E, let go","a lunge: three marks, each slower and stronger than the last"],
	["Red mark round him","aim at its centre and hold right or Shift to parry"],
	["Blow upon blow","without a pause both of you get quicker, and hits tell more"],
	["Space, with W A S D","skip that way; W, then Q at once: a running lunge"],
	["W A S D    Z  X","step, lean"],
	["C   B","crouch, kneel"],
	["Hold G","take up your sword"],
	["Without honour",""],
	["F","shove him; aimed at his face your hilt, below his belt a kick"],
	["F, after a perfect parry","tear the sword from his hand"],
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
	dawn+=dt
	turned-=dt
	if coming>=0 and coming_was>=0 and coming!=coming_was: turned=.35
	coming_was=coming
	moment[2]-=dt*1.1
	me_told[2]-=dt
	him_told[2]-=dt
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
	# (Only an artery bleeds a man to death. The rest stops by itself, and the line marks where.)
	draw_rect(Rect2(at+Vector2(width*(.74-.45)/.55,0),Vector2(1.5,10)),Color(1,1,1,.45))
	var spurts=float(m.spurts)>.0004 and not m.dead
	if spurts:
		words="An artery is open: %d s" % int(ceil((m.blood-.45)/m.spurts))
		draw_rect(Rect2(at-Vector2(2,2),Vector2(width+4,14)),Color(1.,.25,.16,.55+.45*sin(Time.get_ticks_msec()*.012)),false,2.)
	if m.dead: words="dead"
	elif m.out: words="senseless"
	var a=HORIZONTAL_ALIGNMENT_RIGHT if right else HORIZONTAL_ALIGNMENT_LEFT
	text(bold,at+Vector2(0,-8),name,17,INK,a,width)
	text(bold if spurts else mono,at+Vector2(0,36),words,15 if spurts else 13,Color("ff7a5c") if spurts else DIM,a,width)
	doll(at+Vector2(30,62),1.,1.,m,me_told,-1)

# Where he can be hurt (Core: Where).
const PLACE=["brow","sword arm","left arm","chest","belly","legs"]
var goes_for=-1          # The place his own stroke is meant for.
var me_told=[-1,"",0.]   # What was last said of a wound of his, and of the other man's: the place, the words, for how long still.
var him_told=[-1,"",0.]
func told_hurt(who,place,words):
	if who==0: me_told=[place,words,3.6]
	else: him_told=[place,words,3.6]

# The bouts: three marks and three, and more if it needs them, his own from the middle to the left.
func score(W):
	var mid=Vector2(W*.5,40)
	text(sans,mid+Vector2(-60,5),"Bout %d of 6" % mini(int(state.bout),6),15,INK,HORIZONTAL_ALIGNMENT_CENTER,120)
	for side_ in 2:
		var way=-1. if side_==0 else 1.
		for k in 4:
			var at=mid+Vector2(way*(78.+k*24.),0)
			draw_circle(at,8.,Color(0,0,0,.45))
			draw_arc(at,8.,0,TAU,24,Color(INK,.45),1.5,true)
			if int(state.won[side_])>k: draw_circle(at,6.5,BLUE if side_==0 else RED)

# Between two bouts it goes dark for a moment.
func darkness():
	if state==null or int(state.terms)!=1: return 0.
	if int(state.halted)>=0:
		if state.over>=0: return clampf(1.-dawn/.45,0.,1.)
		return 0. if int(state.mortal)==1 or state.m[0].out or state.m[1].out else clampf(((state.t-state.halted)/240.-2.15)/.42,0.,1.)
	return clampf(1.-dawn/.45,0.,1.)
var dawn=9.              # Since the bout began, s.

# A little figure of a man, as he is seen: from behind (`right` 1) or facing (-1). Whole he is pale, a place
# that is hurt is amber, one badly hurt is red, one at its worst dark red and ringed in white, and a bound one has a white band. `at` is where his neck is.
const WHOLE=Color("98928a")
const HURT=Color("efa63c")
const BADLY=Color("f04a33")
const WORST=Color("a3122b")
func doll(at,size,right,m,told,aimed):
	var parts=[
		[[Vector2(0,-9),Vector2(0,-9)],11.],
		[[Vector2(10*right,3),Vector2(16*right,14),Vector2(18*right,26)],6.],
		[[Vector2(-10*right,3),Vector2(-16*right,14),Vector2(-18*right,26)],6.],
		[[Vector2(-3.5,5),Vector2(3.5,5),Vector2(3.5,11),Vector2(-3.5,11),Vector2(-3.5,5)],9.],
		[[Vector2(-3,21),Vector2(3,21),Vector2(3,25),Vector2(-3,25),Vector2(-3,21)],8.],
		[[Vector2(-5,33),Vector2(-7,46),Vector2(-7,58)],7.]]
	draw_circle(at+Vector2(0,24)*size,42.*size,Color(0,0,0,.30))
	for k in 6:
		var worse=int(m.hurt[k])
		var col=[WHOLE,HURT,BADLY,WORST][worse]
		if told[2]>0. and told[0]==k: col=col.lerp(Color.WHITE,.5+.5*sin(Time.get_ticks_msec()*.016)*minf(told[2],1.))
		var lines=[parts[k][0]]
		if k==5: lines.append([Vector2(5,33),Vector2(7,46),Vector2(7,58)])
		for i in lines.size():
			# (Of the legs only the one that is hurt.)
			var tint=col if k!=5 or worse==0 or (i==1)==((int(m.lame)==0)==(right>0.)) else WHOLE
			var pts=PackedVector2Array()
			for p in lines[i]: pts.append(at+p*size)
			if aimed==k: stroke(pts,(parts[k][1]+4.)*size,GOLD)
			elif worse==3 and tint!=WHOLE: stroke(pts,(parts[k][1]+3.)*size,Color(1,1,1,.85))
			stroke(pts,parts[k][1]*size,tint)
		if int(m.bound[k])==1:
			var mid=at+([Vector2(0,-11),Vector2(15*right,13),Vector2(-15*right,13),Vector2(0,8),Vector2(0,23),Vector2((7. if int(m.lame)==0 else -7.)*right,45)][k])*size
			draw_line(mid+Vector2(-5.5,1.5)*size,mid+Vector2(5.5,-1.5)*size,Color(1,1,1,.95),2.6*size)
	if told[2]>0. and told[1]!="":
		# (Of the other man it is said with the hit.)
		if size>=1.: text(bold,at+Vector2(52,20),told[1],15,Color("f0b7a4",minf(told[2]*2.,1.)))

func stroke(pts,wide,color):
	if pts.size()==2 and pts[0]==pts[1]:
		draw_circle(pts[0],wide*.5,color)
		return
	for i in pts.size()-1:
		draw_line(pts[i],pts[i+1],color,wide)
	for p in pts: draw_circle(p,wide*.5,color)

# Blood in one eye: it runs down over that side of what he sees (art/eye.gdshader). It lies under all that is told here.
var eye_blood
var gore=true            # (Without blood that side is only dim.)
func bloodied(size,left,much):
	if eye_blood==null:
		eye_blood=ColorRect.new()
		eye_blood.material=preload("res://art/style.gd").made("eye")
		eye_blood.mouse_filter=Control.MOUSE_FILTER_IGNORE
		eye_blood.show_behind_parent=true
		add_child(eye_blood)
	eye_blood.visible=much>0
	if much<1: return
	# (No wider than it can reach.)
	var wide=minf(size.y*(.060+.038*much)*3.9,size.x)
	eye_blood.size=Vector2(wide,size.y)
	eye_blood.position=Vector2(0. if left==1 else size.x-wide,0)
	for v in [["gore",1. if gore else 0.],["much",float(much)],["left",float(left)],["size",Vector2(wide,size.y)],["t",state.t/240.]]: eye_blood.material.set_shader_parameter(v[0],v[1])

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
	if int(me.hurt[0])>0 or eye_blood!=null: bloodied(Vector2(W,H),int(me.eye),int(me.hurt[0]))
	if me.blind>0.: dusted(Vector2(W,H),me.blind)
	var him=state.m[1]
	bar(Vector2(34,44),330,me,BLUE,"You",false)
	draw_circle(Vector2(372,53),6.,Color(.62,.50,.34,.95) if int(me.dust)>0 else Color(1,1,1,.12))
	his_bar(him)
	var fighting=state.halted<0 and state.over<0
	if fighting: field(Vector2(W,H),me)
	else: tell_hits(Vector2(W,H))
	if int(state.terms)==1: score(W)
	# What he is doing, and what he could not do.
	var doing=me.doing if fighting else ""
	if fighting and me.lodged>.01:
		doing="your blade is in him, %d cm" % int(me.lodged*100.)
	elif doing in ["raising","raised","striking","lunging"]:
		var c=get_parent().get_parent().called(0,int(me.cut) if int(me.act)==1 else 6 if int(me.act)==2 else 7)
		doing=c[0]+("  ·  "+c[1] if c[1]!=c[0] else "")
		# (Or he would not know why it takes longer.)
		if me.doing=="raising" and float(me.hasty)>.25: doing+="  ·  slower: too soon after the last"
		elif me.doing=="raising" and float(me.wind)<.25: doing+="  ·  slower: out of breath"
	elif doing=="down":
		doing=""
	elif doing=="taking up his sword":
		doing="Taking up your sword"
	elif doing=="unarmed":
		doing="Your sword is on the floor: hold G"
	if doing in ["on guard","recovering","parrying","beaten","hurt"]: doing=""
	if fighting and me.open>0. and me.armed: doing="Strike back!  (F: tear his sword from his hand)" if int(me.wrests)==1 and him.armed else "Strike back!"
	text(sans,Vector2(W*.5-300,H-62),doing,18,INK,HORIZONTAL_ALIGNMENT_CENTER,600)
	var since=(state.t-me.refused_at)/240.
	if fighting and me.refused!="" and since<1.3:
		text(bold,Vector2(W*.5-300,H-90),"Not now: "+me.refused,16,Color("f0b48a",1.-since/1.3),HORIZONTAL_ALIGNMENT_CENTER,600)
	var dark=darkness()
	if dark>0.: draw_rect(Rect2(0,0,W,H),Color(.02,.015,.012,dark))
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
		draw_rect(Rect2(x-14,top-26,600,HELP.size()*21+36),Color(0,0,0,.50))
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
	# (Close to him his head may be above the edge: these stay on the screen.)
	var at=Vector2(clampf(over_him.x,130.,get_viewport_rect().size.x-130.),maxf(over_him.y,70.))-Vector2(w*.5,0)
	var fill=clampf((m.blood-.45)/.55,0.,1.)
	draw_rect(Rect2(at-Vector2(1,1),Vector2(w+2,15)),Color(0,0,0,.45))
	draw_rect(Rect2(at,Vector2(w*fill,8)),RED)
	draw_rect(Rect2(at+Vector2(0,10),Vector2(w*clampf(m.wind,0.,1.),3)),Color("e2c77a") if m.wind>.12 else Color("c06a4c"))
	doll(at+Vector2(-22,-26),.62,-1.,m,him_told,goes_for if raised else -1)
	if m.dead: text(sans,at+Vector2(-60,-7),"dead",12,Color("f0b7a4"),HORIZONTAL_ALIGNMENT_CENTER,w+120)

# A way round him on the screen, in degrees: mine as I see it, his the other way about.
func seen(way,his=false): return rad_to_deg(atan2(cos(way),-sin(way) if his else sin(way)))
const BROAD=15.

# Round the other man: red where his stroke is coming from, blue where it is
# being parried. He carries it with him; aim there to parry. On him, where he
# is open. And the player's own aim.
func arc_target(c,R,at,color):
	var target=c if at==null else c+Vector2.from_angle(deg_to_rad(-at))*R*1.05
	draw_circle(target,5.,Color(0,0,0,.65*color.a))
	draw_circle(target,3.,color)

func field(screen,me):
	var does=me.doing
	var parry=parrying and does=="parrying" and me.covered
	var c=foe
	var R=ring
	var wide=clampf(R*.15,9.,20.)
	# (He sees no marks through the dust.)
	if me.blind>.35:
		aim_mark(screen*.5+cursor,me,false)
		return
	if me.armed and (coming>=0 or parrying):
		draw_arc(c,R+wide*.22,0,TAU,64,Color(1,1,1,.18),wide*.45,true)
		if parry and parried>0:
			wedge(c,R-2.,R+wide,seen(parried_way,true),22.,GUARD)
		elif parry:
			draw_arc(c,R*.30,0,TAU,40,GUARD,5.,true)
	if coming>=0:
		# It fills as he draws back, and flares as it comes.
		var now=coming_near>=1.
		var red=Color("ff4f35") if now else Color("e2604c")
		if parry and (coming==0)==(parried==0): red=GUARD
		# (What comes from the side of the eye with blood in it is seen the worse.)
		var way=signf(cos(deg_to_rad(SIDES[coming][1]))) if coming in [2,3,5,6] else 0.
		if red!=GUARD and way==(-1. if int(me.eye)==1 else 1.): red.a=[1.,.60,.42,.30][int(me.hurt[0])]
		if coming>0:
			var s=seen(coming_way,true)
			wedge(c,R,R+wide*1.5,s,20.,Color(red,.28*red.a))
			wedge(c,R,R+wide*1.5*coming_near+1.,s,20.+(5. if now else 0.),Color(red,.95*red.a))
		else:
			draw_arc(c,R*.30,0,TAU,40,Color(red,.28),8.,true)
			draw_arc(c,R*.30,-PI*.5,-PI*.5+TAU*coming_near,40,Color(red,.95),8.,true)
		# Gone over from another side, the new mark lights up, so that a feint is seen for what it is.
		if turned>0.:
			var lit=Color(1,1,1,clampf(turned/.30,0.,1.)*red.a)
			var out=R*(1.+.30*(1.-turned/.35))
			if coming>0: wedge(c,out,out+wide*.8,seen(coming_way,true),24.,lit)
			else: draw_arc(c,out*.42,0,TAU,40,lit,5.,true)
		# The centre of the mark is the most accurate place to meet the blade.
		arc_target(c,R,seen(coming_way,true) if coming>0 else null,red)
	var at=screen*.5+cursor
	# Where he is open.
	var on_it=false
	if opening.x>-900. and me.armed:
		on_it=at.distance_to(opening)<open_ring
		var big=clampf(open_ring*.8,6.,16.)
		var pts=PackedVector2Array([opening+Vector2(0,-big),opening+Vector2(big,0),opening+Vector2(0,big),opening+Vector2(-big,0)])
		var plain=1.-.85*behind_me
		draw_colored_polygon(pts,Color(GOLD,(.55 if on_it else .22)*plain))
		pts.append(pts[0])
		draw_polyline(pts,Color(0,0,0,.5*plain),4.,true)
		draw_polyline(pts,Color(GOLD,plain),2.,true)
	if hint>=0 and foe.x>-900.:
		var beats=.55+.35*sin(Time.get_ticks_msec()*.006)
		if hint==0: draw_arc(c,R*.36,0,TAU,40,Color(1,1,1,beats),3.,true)
		else: wedge(c,R*1.62,R*1.62+wide*.8,SIDES[hint][1],SIDES[hint][2],Color(1,1,1,beats))
	# The side his attack goes in on: faint while he only points, plain when he is drawn back for it.
	if me.armed and foe.x>-900. and not parrying:
		var s=seen(swing_way)
		var gold=Color(GOLD,.95 if raised else .40)
		# (It fills as he draws back: full, he is ready, and let go he strikes at once.)
		var far=1. if does=="raised" else clampf(me.through,0.,1.) if does=="raising" else 0.
		if raised and far<1.: wedge(c,R,R+wide*.9,s,BROAD,Color(GOLD,.28))
		wedge(c,R,R+(wide*.9*maxf(far,.15) if raised else wide*.35),s,BROAD,gold)
		arc_target(c,R,s,gold)
		var way=Vector2.from_angle(deg_to_rad(-s))
		if raised:
			# And the way it goes through him.
			draw_line(c+way*R*.86,c-way*R*.55,Color(GOLD,.30),3.,true)
			draw_line(c-way*R*.55,c-way.rotated(.55)*R*.38,Color(GOLD,.30),3.,true)
			draw_line(c-way*R*.55,c-way.rotated(-.55)*R*.38,Color(GOLD,.30),3.,true)
		if raised and goes_for>=0:
			text(bold,c+way*(R*1.30+wide+26.)+Vector2(-80,5),PLACE[goes_for],15,GOLD,HORIZONTAL_ALIGNMENT_CENTER,160)
	# The point of the sword, if it has not come up with his aim yet.
	if me.armed and tip.distance_to(at)>14. and does=="on guard":
		draw_circle(tip,3.,Color(1,1,1,.55))
	aim_mark(at,me,on_it)
	# Thrown back from his stroke: when he can parry again.
	if me.armed and float(me.wards)>=0. and int(state.halted)<0:
		var again=me.wards>=1.
		draw_arc(at,26.,0,TAU,36,Color(0,0,0,.4),6.,true)
		draw_arc(at,26.,-PI*.5,-PI*.5+TAU*maxf(me.wards,.02),36,GUARD if again else Color(1,1,1,.55),4.,true)
		if again: text(bold,at+Vector2(-60,50),"Parry!",15,GUARD,HORIZONTAL_ALIGNMENT_CENTER,120)
	# Gathering himself for a lunge: it fills round the aim, past three marks. Let go past one of them it has that much in it.
	if coil>=0. and me.armed:
		var marks=[.40,.95,1.60]
		var has=0
		for k in marks: if coil>=k: has+=1
		var tint=[Color(INK,.65),GOOD,GOLD,Color("ff7a3c")][has]
		draw_arc(at,24.,0,TAU,48,Color(0,0,0,.45),8.,true)
		draw_arc(at,24.,-PI*.5,-PI*.5+TAU*minf(coil/1.60,1.),48,tint,5.+1.5*has,true)
		for k in 3:
			var d=Vector2.from_angle(-PI*.5+TAU*marks[k]/1.60)
			draw_line(at+d*17.,at+d*33.,Color(0,0,0,.6),5.)
			draw_line(at+d*18.,at+d*32.,tint if coil>=marks[k] else INK,2.5)
	if moment[2]>0. and moment[0]!="":
		var hue=GOLD if moment[1]>=1. else GOOD if moment[1]>.55 else Color("f0b48a")
		text(bold,at+Vector2(-100,-44),moment[0],22 if moment[1]>=1. else 16,Color(hue,clampf(moment[2]*2.,0.,1.)),HORIZONTAL_ALIGNMENT_CENTER,200)
	# What he has gathered, by waiting.
	if raised and does in ["raising","raised"]:
		var full=me.charge>.9
		draw_arc(at,34.,0,TAU,40,Color(0,0,0,.4),6.,true)
		draw_arc(at,34.,-PI*.5,-PI*.5+TAU*maxf(me.charge,.02),40,Color("ff9a3c") if full else GOLD,4.,true)
		var words="With all you have" if full else ""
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
