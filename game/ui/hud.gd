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
var side=0               # The side chosen: main.gd, SIDES.
var coming_near=0.       # How near it is, 0..1.
var coming=-1            # The side his stroke is to be parried on, or -1.
var said=["",Color.WHITE,0.] # What has just come of a stroke.
var raised=false         # He keeps a cut raised,
var parrying=false       # or a parry; asked for, not yet done.
var banners=[]
var show_help=true
const GOLD=Color("f2c867")
const GUARD=Color("8fc1f0")
# Of each side: its name, the way to it in degrees, and half its breadth.
const SIDES=[["Middle",0,0],["Above",90,25],["Upper right",38,22],["Right",-10,22],["Below",-90,34],["Left",190,22],["Upper left",142,22]]
const FROM=["thrust","downward cut","slanting cut","level cut","rising cut","level cut","slanting cut"]
const CUTS=["Downward cut","Cut from the right","Cut from the left","Level cut from the right","Level cut from the left","Rising cut","Thrust"]
const HELP=[
	["Move the mouse","choose a side: the gold mark shows it"],
	["Red mark","his stroke is coming there: parry on that side"],
	["Left button","cut from that side; from the middle, thrust"],
	["Hold left","keep the cut raised; let go to strike"],
	["Hold right","parry on that side, then strike back at once"],
	["Stand on a side","stops a plain cut from there, not a strong one"],
	["F, or middle button","thrust, from any side"],
	["Space","lunge"],
	["Shift with left","a strong cut"],
	["W A S D","step"],
	["Z  X, or arrows","turn; left alone, you face him"],
	["Q  E","lean"],
	["C   B","crouch, kneel"],
	["Hold G","take up your sword"],
	["V   T","change the view, slow time"],
	["H   Esc","this list, pause"],
]

func _ready():
	set_anchors_preset(PRESET_FULL_RECT)
	mouse_filter=MOUSE_FILTER_IGNORE

func word(text,color):
	said=[text,color,1.1]

func say(text,color,big=false):
	banners.push_front([text,color,3.4 if big else 2.4,big])
	if banners.size()>6:
		banners.pop_back()

func _process(dt):
	said[2]-=dt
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

func _draw():
	if state==null:
		return
	var W=get_viewport_rect().size.x
	var H=get_viewport_rect().size.y
	var me=state.m[0]
	var him=state.m[1]
	bar(Vector2(34,44),330,me,BLUE,"You",false)
	bar(Vector2(W-364,44),330,him,RED,"Your opponent",true)
	dial(Vector2(W*.5,H-128),me)
	# What he is doing, and what he could not do.
	var doing=me.doing
	if me.lodged>.01:
		doing="your blade is in him, %d cm" % int(me.lodged*100.)
	elif doing in ["raising","raised","striking","lunging"]:
		doing=CUTS[6] if int(me.act)==2 else CUTS[int(me.cut)] if int(me.act)==1 else "Lunge"
	elif doing=="down":
		doing=""
	elif doing=="taking up his sword":
		doing="Taking up your sword"
	elif doing=="unarmed":
		doing="Your sword is on the floor: hold G"
	if doing in ["on guard","recovering","parrying","beaten","hurt"]: doing=""
	if me.open>0. and me.armed: doing="Strike back!"
	text(sans,Vector2(W*.5-300,H-206),doing,18,INK,HORIZONTAL_ALIGNMENT_CENTER,600)
	var since=(state.t-me.refused_at)/240.
	if me.refused!="" and since<1.3:
		text(bold,Vector2(W*.5-300,H-230),"Not now: "+me.refused,16,Color("f0b48a",1.-since/1.3),HORIZONTAL_ALIGNMENT_CENTER,600)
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
		draw_rect(Rect2(x-14,top-26,500,HELP.size()*21+36),Color(0,0,0,.34))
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

func dial(c,me):
	var does=me.doing
	var parry=parrying and does=="parrying"
	var at_work=does in ["raising","raised","striking","lunging"]
	var tint=GUARD if parry else GOLD
	if not me.armed: tint=Color(1,1,1,.4)
	draw_circle(c,66.,Color(0,0,0,.34))
	for k in range(1,SIDES.size()):
		var s=SIDES[k]
		if k==side:
			wedge(c,42.,64. if at_work or parry else 60.,s[1],s[2],tint)
		else:
			wedge(c,46.,56.,s[1],s[2],Color(1,1,1,.24))
	if side==0:
		draw_circle(c,13.,tint)
		draw_arc(c,21.,0,TAU,32,Color(tint,.6),2.,true)
	elif not parry:
		var way=-Vector2.from_angle(deg_to_rad(-SIDES[side][1]))
		var tip=c+way*32.
		draw_line(c-way*32.,tip-way*10.,tint,6.,true)
		draw_colored_polygon(PackedVector2Array([tip,tip-way*17.+way.orthogonal()*11.,tip-way*17.-way.orthogonal()*11.]),tint)
	if coming>0:
		# (Outside the ring, so that it never hides what he has chosen.)
		var s=SIDES[coming]
		# It fills outward as he draws back, and flares as it comes.
		var red=Color("e2503c") if coming_near>=1. else RED
		if parry and coming==side: red=GUARD
		wedge(c,70.,86.,s[1],s[2],Color(red,.28))
		wedge(c,70.,70.+16.*coming_near+.5,s[1],s[2]+(5. if coming_near>=1. else 0.),red)
	elif coming==0:
		draw_arc(c,30.,0,TAU,32,Color(RED,.3),6.,true)
		draw_arc(c,30.,-PI*.5,-PI*.5+TAU*coming_near,32,Color("e2503c") if coming_near>=1. else RED,6.,true)
	if said[2]>0.:
		var col=said[1]
		col.a=clampf(said[2]*2.,0.,1.)
		text(bold,c+Vector2(-300,-118),said[0],24,col,HORIZONTAL_ALIGNMENT_CENTER,600)
	var title=SIDES[side][0]
	var under="Left button: %s      Right button: parry" % FROM[side]
	if parry: under="Parrying: let go when it is over"
	elif raised and does in ["raising","raised"]: under="Let go to strike"
	elif not me.armed or does=="down": under=""
	text(bold,c+Vector2(-200,92),title,18,tint if me.armed else INK,HORIZONTAL_ALIGNMENT_CENTER,400)
	text(sans,c+Vector2(-250,113),under,14,INK,HORIZONTAL_ALIGNMENT_CENTER,500)
