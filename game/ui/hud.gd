extends Control
# What the player is shown while he fights: blood and breath, the guard under
# his hand, what he has just been refused and why, and what has just happened.
const BLUE=Color("6f97c9")
const RED=Color("c9705f")
const INK=Color("f3ede0")
const DIM=Color(.95,.93,.88,.55)
var sans=preload("res://art/fonts/DMSans_400Regular.ttf")
var bold=preload("res://art/fonts/DMSans_700Bold.ttf")
var mono=preload("res://art/fonts/DMMono_400Regular.ttf")
var state
var aim=Vector2.ZERO
var gesture=[]
var guard=0
var held=""
var banners=[]
var show_help=true
var turning=0.
const GUARDS=["Middle","High","Low","Right","Left"]
const CUTS=["Downward cut","Cut from the right","Cut from the left","Level cut from the right","Level cut from the left","Rising cut","Thrust"]
const HELP=[
	["Move the mouse","choose a guard: up, down, left, right, middle"],
	["Flick the mouse","cut that way"],
	["Hold left, draw, let go","raise the cut, and make it when you let go"],
	["Click left, or F","thrust"],
	["Space","lunge"],
	["Hold right","parry on the side the mouse is"],
	["Shift","with a cut: a strong one"],
	["W A S D","step"],
	["Z  X, or mouse at the edge","turn left, right"],
	["Q  E","lean"],
	["C   B","crouch, kneel"],
	["Hold G","take up your sword"],
	["V","change the view"],
	["T","slow time"],
	["H   Esc","this list, pause"],
]

func _ready():
	set_anchors_preset(PRESET_FULL_RECT)
	mouse_filter=MOUSE_FILTER_IGNORE

func say(text,color,big=false):
	banners.push_front([text,color,3.4 if big else 2.4,big])
	if banners.size()>6:
		banners.pop_back()

func _process(dt):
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
	# The guard under his hand.
	var c=Vector2(W*.5,H-92)
	var R=62.
	draw_circle(c,R+5,Color(0,0,0,.30))
	for k in 4:
		var a=PI*.25+k*PI*.5
		draw_line(c+Vector2.from_angle(a)*R*.38,c+Vector2.from_angle(a)*R,Color(1,1,1,.16),1.,true)
	draw_arc(c,R*.38,0,TAU,40,Color(1,1,1,.22),1.,true)
	draw_arc(c,R,0,TAU,64,Color(1,1,1,.26),1.,true)
	if guard==0:
		draw_circle(c,R*.38,Color(1,1,1,.13))
	else:
		var mid=[0.,-PI*.5,PI*.5,0.,PI][guard]
		var pts=PackedVector2Array()
		for i in 13:
			pts.append(c+Vector2.from_angle(mid-PI*.25+PI*.5*i/12.)*R)
		for i in 13:
			pts.append(c+Vector2.from_angle(mid+PI*.25-PI*.5*i/12.)*R*.38)
		draw_colored_polygon(pts,Color(1,1,1,.13))
	var p=c+Vector2(aim.x,-aim.y)*R*.94
	if gesture.size()>1:
		for i in gesture.size()-1:
			draw_line(c+gesture[i],c+gesture[i+1],Color("f0d79a"),3.,true)
	draw_circle(p,6.,INK if me.armed else Color(1,1,1,.35))
	draw_arc(p,9.,0,TAU,24,Color(0,0,0,.5),1.5,true)
	if absf(turning)>.05:
		text(bold,c+Vector2(-R-46 if turning>0 else R+30,8),"<" if turning>0 else ">",26,INK)
	text(sans,c+Vector2(-150,R+24),held if held!="" else GUARDS[guard]+" guard",14,INK,HORIZONTAL_ALIGNMENT_CENTER,300)
	# What he is doing, and what he could not do.
	var doing=me.doing
	if me.lodged>.01:
		doing="your blade is in him, %d cm" % int(me.lodged*100.)
	elif doing in ["raising","raised","striking"]:
		doing=CUTS[6] if int(me.act)==2 else CUTS[int(me.cut)] if int(me.act)==1 else "Lunge"
	elif doing=="unarmed":
		doing="Your sword is on the floor: hold G"
	text(sans,Vector2(W*.5-300,H-176),doing if doing!="on guard" else "",18,INK,HORIZONTAL_ALIGNMENT_CENTER,600)
	var since=(state.t-me.refused_at)/240.
	if me.refused!="" and since<1.3:
		text(bold,Vector2(W*.5-300,H-200),"Not now: "+me.refused,16,Color("f0b48a",1.-since/1.3),HORIZONTAL_ALIGNMENT_CENTER,600)
	var y=112.
	for b in banners:
		var a=clampf(b[2],0.,1.)
		var col=b[1]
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
