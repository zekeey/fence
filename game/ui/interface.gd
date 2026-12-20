extends Control
const serif=preload("res://art/fonts/CormorantGaramond_400Regular.ttf")
const sans=preload("res://art/fonts/DMSans_400Regular.ttf")
const bold=preload("res://art/fonts/DMSans_700Bold.ttf")
const mono=preload("res://art/fonts/DMMono_400Regular.ttf")
const paper=Color("f2ead8")
const amber=Color("e4bd77")
const faded=Color("c4c0b6")
const ink=Color("111b20")
const panels=Color("111b20e9")
const edge=Color("e2d9bf46")
const NAMES=["Luca","Matteo"]
const CAMS=["Shoulder","Side","Elevated","Wide","First person","First person • close"]
const LEVEL=["Still","Apprentice","Rival","Master","Repeat a lunge","Moving contact","Repeat a draw"]
const FINISH=["","","","","Death","Simultaneous death","Blood loss"]
const ATTACK=["Guard","Swipe","Quick thrust","Lunge","Prepared thrust"]
const INJURY=["Cut","Scratch","Pierced","Severed"]
const ORGAN=["Brain","Upper spine","Heart","Neck cord","Aorta","Right carotid","Left carotid","Vena cava","Spinal cord","Windpipe","Right lung","Left lung","Liver","Spleen","Right kidney","Left kidney","Stomach","Lower back nerves","Bowel"]
const coral=Color("f59b7d")
# The scimitar is kept in the simulation but no longer offered.
const WEAPON=["Longsword"]
const SCHEME=["Classic","Deliberate","Point in hand"]
const TRAIL=60        # Ticks of the trail behind the point.
const LIMB=["R arm","L arm","R leg","L leg"]
const PART=["Torso","Head","Right arm","Left arm","Right leg","Left leg"]
var app
var buttons={}
var selected=""
var gradient
var factor=1.
var offset=Vector2.ZERO
var w=1440.
var h=900.
var scrub=Rect2()
var hovered=Vector2.ZERO
var trail=[]          # Where the sword's point has been: [tick, position].

func _ready():
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	mouse_filter=Control.MOUSE_FILTER_IGNORE
	gradient=GradientTexture2D.new()
	gradient.width=512
	gradient.height=2
	gradient.gradient=Gradient.new()
	gradient.gradient.offsets=PackedFloat32Array([0.,.34,.58,1.])
	gradient.gradient.colors=PackedColorArray([Color("0b151af9"),Color("101c22ef"),Color("10191f86"),Color("10191f00")])

func rect(x,y,width,height,c):
	draw_rect(Rect2(x,y,width,height),c)

func txt(x,y,t,sz=20,c=paper,font=sans,align=0,span=-1):
	draw_string(font,Vector2(x,y),str(t),align,span,sz,c)

func mid(x,y,t,sz=20,c=paper,font=sans):
	txt(x-656,y,t,sz,c,font,HORIZONTAL_ALIGNMENT_CENTER,1312)

func right(x,y,t,sz=20,c=paper,font=sans):
	txt(x-420,y,t,sz,c,font,HORIZONTAL_ALIGNMENT_RIGHT,420)

func button(k,x,y,width,height,t,style=0):
	var bounds=Rect2(x,y,width,height)
	buttons[k]=bounds
	var over=bounds.has_point(hovered)
	var c=amber if over else paper
	if style==1:
		rect(x,y,width,height,Color("f2daaa") if over else amber)
		txt(x+21,y+height*.5+8,t,23,ink,bold)
		right(x+width-19,y+height*.5+8,"→",26,ink,sans)
	elif style==2:
		rect(x,y,width,height,Color("f8e1b222") if over else Color("142024ec"))
		draw_rect(bounds,amber if over else edge,false,1.2)
		mid(x+width*.5,y+height*.5+6,t,17,c,bold)
	else:
		if over:
			rect(x,y,width,height,Color("f5dfac13"))
		rect(x,y+height-1,width,1,edge)
		txt(x+4,y+height*.5+8,t,23,c,sans)
		right(x+width-10,y+height*.5+7,"›",26,c,sans)

func option(k,x,y,width,label,value):
	buttons[k]=Rect2(x,y,width,46)
	var over=buttons[k].has_point(hovered)
	txt(x,y+31,label,19,paper if not over else amber)
	right(x+width-28,y+31,value,19,amber,bold)
	right(x+width-5,y+31,"›",24,faded)
	rect(x,y+49,width,1,edge)

func get_button(pos):
	hovered=pos/factor-offset
	for k in buttons:
		if buttons[k].has_point(hovered):
			return k
	return ""

func panel():
	draw_texture_rect(gradient,Rect2(0,0,w*.86,h),false)
	rect(0,0,w,h,Color(0,0,0,.08))

func title():
	panel()
	var x=114
	var y=h*.5-354
	txt(x+4,y+24,"F I R E N Z E     /     M A T T I N A",16,amber,mono)
	txt(x-4,y+171,"M I S U R A",103,paper,serif)
	rect(x+4,y+195,455,1,edge)
	txt(x+4,y+239,"Duel to the death",34,paper,serif)
	txt(x+4,y+276,"One continuous fight. Every wound carries over.",20,faded)
	button("official",x,y+321,427,65,"Start duel",1)
	button("setup",x,y+401,427,55,"Match setup")
	button("learn",x,y+456,427,55,"Tutorial")
	button("practice",x,y+511,427,55,"Practice")
	var watch="Watch saved replay" if app.has_replay else "Watch example"
	button("watch",x,y+566,427,55,"Opening replay…" if app.replay.worker else watch)
	button("options",x,y+621,427,55,"Controls & settings")
	button("quit",x,y+676,427,55,"Quit")
	if app.replay_error:
		txt(x+4,y+764,app.replay_error,18,amber)
	right(w-56,h-46,"MISURA    /    "+str(ProjectSettings.get_setting("application/config/version")),15,paper,mono)

func setup(practice):
	panel()
	var x=102
	var y=(h-780)*.5
	txt(x,y+53,"P R A C T I C E" if practice else "D U E L",17,amber,mono)
	txt(x,y+137,"Training floor" if practice else "Match setup",64,paper,serif)
	var rows=[]
	if practice:
		rows=[["partner","Partner",LEVEL[app.partner]],["distance","Opening distance","%.2f m" % app.distance],["markers","Contact markers","On" if app.inspect else "Off"]]
	else:
		rows=[["skill","Opponent",LEVEL[app.skill]],["armour","Protection","Reinforced" if app.armour else "Standard"],["style","Handling","Weighted" if app.style else "Light"]]
	if WEAPON.size()>1:
		rows+=[["weapon","Your weapon",WEAPON[app.weapon]],["rival","Partner’s weapon" if practice else "Opponent’s weapon",WEAPON[app.rival]]]
	rows+=[["scheme","Controls",SCHEME[app.adapter.scheme]],["camera","Camera",CAMS[app.cam]],["side","Your side",NAMES[app.slot]]]
	for i in rows.size():
		option(rows[i][0],x,y+164+i*46,514,rows[i][1],rows[i][2])
	var a="Hits can knock you down. Only death ends the duel."
	if practice:
		a="G releases or restores the partner’s muscles. Shift + G controls yours."
	txt(x,y+564,a,18,faded)
	button("train" if practice else "begin",x,y+606,514,63,"Enter practice" if practice else "Begin match",1)
	button("home",x,y+690,514,54,"Main menu")

func options():
	rect(0,0,w,h,Color("101a20f7"))
	var x=w*.5-626
	var y=h*.5-410
	txt(x,y+74,"Controls & settings",58,paper,serif)
	txt(x,y+120,"Select an action, then press a key or mouse button. Assigning a used key swaps the two actions.",19,faded)
	for i in range(1,app.adapter.LABELS.size()):
		var xx=x+(0 if i<=11 else 415)
		var yy=y+158+((i-1)%11)*51
		option("key"+str(i),xx,yy,369,app.adapter.LABELS[i],"Press a key" if app.rebind==i else app.adapter.label(i))
	x+=842
	var a=app.adapter
	var prefs=[["sens","Sensitivity","%.2f" % a.sensitivity],["flip","Wheel","Reversed" if a.flip else "Normal"],["contrast","High contrast",on(app.contrast)],["audio","Audio","%d%%" % roundi(app.sounds.volume*100)],["reduced","Reduced motion",on(app.stage.reduced)],["blood","Hit markers",["Persistent","Brief","Off"][app.stage.blood]],["camera","Camera",CAMS[app.cam]],["scheme","Controls",SCHEME[a.scheme]],["travel","Point travel","%.1f×" % a.travel]]
	for i in prefs.size():
		var row=prefs[i]
		option(row[0],x,y+158+i*46,389,row[1],row[2])
	var about=[["Mouse movement steers; at its edge you turn.","Wheel up / down duplicates %s / %s. Draw, then flick: strong cut." % [a.label(7 if a.flip else 6),a.label(6 if a.flip else 7)],"Use the keys for wheel-free play."],
		["Aim, then press and release %s" % a.strike_label(),"to thrust; with Shift, a strong cut, low across the belly.","The tutorial uses classic controls."],
		["The marker is your point: slowly, it guards;","fast, it cuts. %s thrusts at it. Carry it" % a.strike_label(),"past your reach to turn. Tutorials: classic."]][a.scheme]
	for i in 3:
		txt(x,y+604+i*28,about[i],18,faded)
	button("defaults",x,y+706,170,50,"Restore defaults",2)
	button("back",x+184,y+706,205,50,"Done",1)

func on(v):
	return "On" if v else "Off"

func curriculum():
	panel()
	var x=98
	var y=h*.5-391
	txt(x,y+35,"T U T O R I A L",16,amber,mono)
	txt(x,y+115,"Learn by playing",64,paper,serif)
	for i in 8:
		var t=app.lesson.TITLES[i]
		button("trial"+str(i),x,y+152+i*66,536,63,"%02d     %s" % [i+1,t])
		if app.progress&(1<<i):
			right(x+490,y+194+i*66,"Done",16,amber,mono)
	button("home",x,y+712,536,50,"Main menu",2)

func impairment(f):
	var lost=[]
	for c in f.cuts:
		if c.part>=2:
			lost.append(LIMB[int(c.part)-2])
	if lost:
		return " + ".join(lost)+" lost" if lost.size()<3 else "%d limbs lost" % lost.size()
	var tags=[]
	var bits=int(f.impaired)
	for k in 4:
		if bits & (1<<(k+2)):
			tags.append(LIMB[k])
	if tags.size()==4:
		return "Arms and legs out"
	if tags.size()==3:
		return "3 limbs out"
	if bits==12:
		return "Both arms out"
	if bits==48:
		return "Both legs out"
	if tags:
		return " + ".join(tags)+" out"
	# Otherwise name the weakest limb and what strength it has left.
	var worst=2
	for k in range(3,6):
		if f["function"][k]<f["function"][worst]:
			worst=k
	return "%s %d%%" % [LIMB[worst-2],roundi(f["function"][worst])] if f["function"][worst]<80. else ""

func status(f):
	if f.hp<=0:
		return "Fallen"
	if f.limp:
		return "Released"
	if (int(f.impaired)&48)==48:
		return "Down"
	if f.kneel>.6:
		return "On his knees"
	if f.down:
		return "Down" if f.control<.25 or f.vel[1]<-.2 else "Rising"
	if f.shaken>.12:
		return "Staggered"
	if not f.attached:
		return "Disarmed"
	if not f.ready_hand:
		return "Switching hands"
	if f.embedded:
		return "Impaled"
	return "Bleeding" if f.bleed else ""

func scoreboard(s):
	var cx=w*.5
	var y=23
	var alpha=1. if app.contrast else .9
	var detail=status(s.p[0])!="" or status(s.p[1])!="" or s.p[0].impaired or s.p[1].impaired
	rect(cx-389,y,778,107 if detail else 84,Color(.048,.084,.098,alpha))
	mid(cx,y+34,"DUEL",15,amber,mono)
	var tick=s.finish if s.finish>=0 else s.t
	mid(cx,y+62,"%02d:%02d" % [int(tick/14400.),int(tick/240.)%60],16,paper,mono)
	for i in 2:
		var slot=app.view_slot() if i==0 else 1-app.view_slot()
		var f=s.p[slot]
		var x=cx-364 if i==0 else cx+72
		var color=Color("a2c7d8") if slot==0 else Color("dabc88")
		var own_side=i==0 and not app.playback.get("example",false)
		txt(x,y+31,NAMES[slot].to_upper()+("   /   YOU" if own_side else ""),17,paper,bold)
		txt(x+144,y+31,"%03d VP" % ceili(f.hp),16,color,mono)
		right(x+287,y+31,"−%.2f/s" % f.bleed if f.bleed and f.hp>0 else "0/s",14,coral if f.bleed else faded,mono)
		var state=status(f)
		if state:
			txt(x,y+91,state,16,coral if f.embedded else amber,bold)
		if f.hp>0:
			right(x+287,y+91,impairment(f),15,coral,bold)
		rect(x,y+47,287,7,Color("4d5352"))
		rect(x,y+47,2.87*f.hp,7,color)
		rect(x,y+61,287,4,Color("4d5352"))
		rect(x,y+61,2.87*(f.st-f.reserve),4,paper)
		if f.reserve:
			rect(x+(f.st-f.reserve)*2.87,y+61,2.87*f.reserve,4,amber)

func damage_label(s,reviewing):
	if s.reason==6 and s.finish>=0:
		return NAMES[1-int(s.winner)]+"   ·   Blood loss   ·   Fatal"
	if s.reason==5 and s.finish>=0:
		return "Draw   ·   Simultaneous death"
	if not s.marks:
		return ""
	# A withdrawal can belong to an earlier mark than the latest strike.
	var m=s.marks[-1]
	var newest=maxf(m.t,m.opened)
	for event in s.marks:
		if event.opened>newest:
			m=event
			newest=event.opened
	var slot=1-int(m.who)
	var target=s.p[slot]
	var location=NAMES[slot]+"   ·   "+PART[int(m.part)]
	if m.organ>=0:
		location=NAMES[slot]+"   ·   "+ORGAN[int(m.organ)]
	var held=target.wounds.has(float(m.id))
	if not reviewing and not held and s.t-newest>288 and s.finish<0:
		return ""
	if m.opened>=0:
		return location+"   ·   Withdrawn   ·   %s   ·   Bleed +%.2f/s" % ["Hole right through" if m.through else "%d cm deep" % roundi(m.deep*100.),m.increase]
	var label=("Run through" if m.through else "Lodged") if held else INJURY[int(m.injury)]
	var change="−%d VP" % ceili(m.amount) if m.amount>0 else "No loss"
	if m.injury==1:
		change+="   ·   No new bleed"
	elif m.injury==3:
		change+="   ·   Bleed +%.2f/s" % m.bleed if m.part>=2 else "   ·   Fatal"
	elif m.disabled:
		change+="   ·   Limb failing"
	elif m.bleed>0:
		change+="   ·   Bleed +%.2f/s" % m.bleed
	return location+"   ·   "+label+"   ·   "+change

func contact_line(label,color=paper):
	var span=maxf(320.,bold.get_string_size(label,HORIZONTAL_ALIGNMENT_LEFT,-1,17).x+46.)
	rect((w-span)*.5,138,span,40,panels)
	mid(w*.5,164,label,17,color,bold)

func soft_touch(s):
	return s.touch>=0 and (not s.marks or s.touch>s.marks[-1].t)

func touch_cue(s,reviewing=false):
	if not soft_touch(s) or s.t-s.touch>=92:
		return
	var camera=app.stage.camera
	var point=app.stage.geom.vec(s.touch_point)
	var age=s.t-s.touch
	if age<48 and not camera.is_position_behind(point):
		var center=camera.unproject_position(point)/factor
		var radius=13. if app.stage.reduced else 8.+age*.33
		draw_arc(center,radius,0.,TAU,32,Color(amber,1.-age/48.),2.3,true)

func pull_hint(s):
	var f=s.p[app.slot]
	if s.finish<0 and f.can_fetch:
		return "Step up to your sword to pick it up"
	if s.finish>=0 or not s.p[1-app.slot].embedded or not f.ready_hand or f.limp:
		return ""
	if f.pulling:
		return "Pulling free…"
	return "%s   Pull free" % app.adapter.label(7)

func outlined(a,b,c,width):
	draw_line(a,b,Color(.03,.06,.08,.75*c.a),width+4.,true)
	draw_line(a,b,c,width,true)

func ring_at(at,size_,from,to,c,width):
	draw_arc(at,size_,from,to,32,Color(.03,.06,.08,.75*c.a),width+4.,true)
	draw_arc(at,size_,from,to,32,c,width,true)

# The planned stroke, drawn over the scene. A cut shows the path of the point
# and of the blade behind it, and where it would first meet the opponent.
func plan(s):
	var f=app.forecast
	if f==null:
		return
	var a=app.adapter.strike
	var camera=app.stage.camera
	var tip=PackedVector2Array()
	var root=PackedVector2Array()
	for k in f.tip.size():
		var p=app.stage.geom.vec(f.tip[k])
		var q=p.lerp(app.stage.geom.vec(f.root[k]),.42)
		if camera.is_position_behind(p) or camera.is_position_behind(q):
			return
		tip.append(camera.unproject_position(p)/factor)
		root.append(camera.unproject_position(q)/factor)
	var planning=a.holding or a.waiting>=0
	var wait=a.remaining()
	var usable=wait<=a.EARLY and not a.tired() and a.able
	var color=(Color("9fd8ff") if f.blocked else Color("ff8a66") if f.hit>=0 else paper) if usable else faded
	var last=int(f.hit) if f.hit>=0 else tip.size()-1
	var note=""
	if f.blocked:
		note="Blade in the way"
	elif f.hit>=0:
		note=PART[int(f.part)]
	if a.stroke()!=Vector2.ZERO:
		for k in tip.size()-1:
			var seen=k<last
			draw_colored_polygon(PackedVector2Array([tip[k],tip[k+1],root[k+1],root[k]]),Color(color,.20 if seen else .06))
			if seen:
				outlined(tip[k],tip[k+1],color,3.6)
			else:
				draw_line(tip[k],tip[k+1],Color(color,.4),1.8,true)
		var along=(tip[-1]-tip[-3]).normalized()
		if along!=Vector2.ZERO:
			for side in [-1.,1.]:
				outlined(tip[-1],tip[-1]-along.rotated(side*.55)*17.,color,3.)
		# The wind-up fills while the sword draws back. A full one hits hardest.
		var full=a.wound()
		ring_at(tip[0],13.,0.,TAU,Color(color,.35),4.)
		draw_arc(tip[0],13.,-PI*.5,-PI*.5+TAU*full,32,Color("ffd36e") if full>.93 else color,4.,true)
	else:
		# The point of a thrust, or where one would land.
		var ring=Color(color,.95 if planning else .6)
		if planning:
			outlined(tip[0],tip[last],ring,2.8)
		ring_at(tip[last],11. if planning else 7.,0.,TAU,ring,2.6)
		draw_circle(tip[last],2.2,ring)
	if f.hit>=0 and a.stroke()!=Vector2.ZERO:
		draw_circle(tip[last].lerp(root[last],.12),8.,Color(.03,.06,.08,.8))
		draw_circle(tip[last].lerp(root[last],.12),5.,color)
	if planning:
		if not a.able:
			note="No hand free"
		elif a.tired():
			note="Short of stamina"
		elif wait>a.EARLY:
			note="Recovering   %.1f s" % (wait/240.)
		if note:
			var at=tip[last]+Vector2(26,-30)
			var span=bold.get_string_size(note,HORIZONTAL_ALIGNMENT_LEFT,-1,18).x
			rect(at.x-11,at.y-22,span+22,32,panels)
			txt(at.x,at.y,note,18,color,bold)

# The point in your hand. The marker is where the point is held, and a thin
# line runs on to where a thrust would reach, coloured by what it would meet.
# A short trail shows the line the point has just cut, and a faint arc at its
# height how far it can go before the feet turn to follow it.
func point_plan(s):
	var a=app.adapter.strike
	var camera=app.stage.camera
	var geom=app.stage.geom
	var p=s.p[app.slot]
	if trail and trail[-1][0]>int(s.t):
		trail.clear()
	if not trail or trail[-1][0]<int(s.t):
		trail.append([int(s.t),geom.vec(p.tip)])
	while trail and int(s.t)-trail[0][0]>TRAIL:
		trail.pop_front()
	for k in range(1,trail.size()):
		var from=trail[k-1][1]
		var to=trail[k][1]
		if camera.is_position_behind(from) or camera.is_position_behind(to):
			continue
		var fade=1.-float(int(s.t)-trail[k][0])/TRAIL
		draw_line(camera.unproject_position(from)/factor,camera.unproject_position(to)/factor,Color(amber,.7*fade),1.+2.6*fade,true)
	var f=app.forecast
	if f==null or (p.brace>0. or p.driven):
		return
	var r=app.reach
	if r!=null:
		var arc=PackedVector2Array()
		for q in r.tip:
			var v=geom.vec(q)
			if camera.is_position_behind(v):
				arc.clear()
				break
			arc.append(camera.unproject_position(v)/factor)
		if arc.size()>1:
			draw_polyline(arc,Color(paper,.14),1.4,true)
			# Past either end the feet come round. Lit while they do.
			var out=a.marker().x/a.TURN_FROM
			for end in [[arc[0],out<=-1.],[arc[-1],out>=1.]]:
				outlined(end[0]+Vector2(0,-10),end[0]+Vector2(0,10),Color(amber,.95) if end[1] else Color(paper,.4),2.)
	var grey=a.refusal()
	var color=faded if grey else Color("9fd8ff") if f.blocked else Color("ff8a66") if f.hit>=0 else paper
	var at=geom.vec(f.tip[0])
	var end=geom.vec(f.tip[int(f.hit) if f.hit>=0 else f.tip.size()-1])
	var spot=camera.unproject_position(at)/factor
	if camera.is_position_behind(at) or not Rect2(0,0,w,h).grow(-8).has_point(spot):
		# Out of sight: an arrow at the edge of the screen points to it.
		var local=camera.global_transform.affine_inverse()*at
		var toward=Vector2(local.x,-local.y).normalized()
		if toward==Vector2.ZERO:
			toward=Vector2.DOWN
		var half=Vector2(w,h)*.5-Vector2(46,46)
		var tip=Vector2(w,h)*.5+toward*minf(half.x/maxf(absf(toward.x),.001),half.y/maxf(absf(toward.y),.001))
		draw_colored_polygon(PackedVector2Array([tip+toward*14.,tip+toward.rotated(2.5)*11.,tip+toward.rotated(-2.5)*11.]),Color(color,.9))
		return
	# Where a thrust would reach, while one could start now.
	if not grey and a.remaining()<=0 and not a.tired() and a.able and not camera.is_position_behind(end):
		var reach_=camera.unproject_position(end)/factor
		draw_line(spot,reach_,Color(color,.4),1.5,true)
		draw_circle(reach_,2.6,Color(color,.75))
	ring_at(spot,9.,0.,TAU,Color(color,.95),2.4)
	draw_circle(spot,2.3,Color(color,.95))
	if grey:
		var note=a.why
		if note=="Recovering" and a.remaining()>0:
			note="Recovering   %.1f s" % (a.remaining()/240.)
		var place=spot+Vector2(24,-26)
		var span=bold.get_string_size(note,HORIZONTAL_ALIGNMENT_LEFT,-1,18).x
		rect(place.x-11,place.y-22,span+22,32,panels)
		txt(place.x,place.y,note,18,faded,bold)

func strike_help():
	var a=app.adapter
	if a.strike.point:
		return "Move   The point: slowly to guard, fast to cut      %s   Thrust      %s   Draw back      %s   Lunge      %s %s   Lean" % [a.strike_label(),a.label(7),a.label(8),a.label(21),a.label(22)]
	return "Move   Aim      Hold %s   Release to thrust   With Shift: strong cut, aimed low: across the belly      %s   Cancel      %s   Lunge      %s %s   Lean" % [a.strike_label(),a.label(7),a.label(8),a.label(21),a.label(22)]

# What the moment allows, for the one standing and the one below.
func clinch_hint(s):
	var p=s.p[app.slot]
	var a=app.adapter
	if s.finish>=0 or p.out or p.limp:
		return ""
	var hold="Space" if a.planning else a.label(6)
	if p.attached and not p.down and (p.brace>0. or p.offer):
		if not p.paired:
			return "Hold %s   Both hands on the sword" % hold
		return "%s   Drive it in      Let go of %s   Set your feet      %s   Pull free" % [a.label(1),a.label(1),a.label(7)]
	if p.near_sword:
		return "Hold %s   Pick up your sword" % hold
	if p.driven:
		var rest=1.-clampf((s.t-p.countered)/260.,0.,1.)
		var answer="%s   Shove when he sets his feet      %s / %s   Twist when he pushes" % [a.label(2),a.label(3),a.label(4)]
		return answer if rest<=0. else "Hold %s   Grip the blade" % hold
	if s.t-p.freed<200:
		return "You broke free"
	return ""

func live(s):
	if not app.hud:
		return
	scoreboard(s)
	var p=s.p[app.slot]
	var a=app.adapter
	var report=damage_label(s,false)
	var moment=clinch_hint(s) if app.playback.is_empty() else ""
	if moment:
		contact_line(moment,amber)
		report=""
	if app.playback.is_empty() and not moment:
		var hint=pull_hint(s)
		if hint:
			report=(report+"   ·   " if report else "")+hint
	touch_cue(s)
	if a.planning and a.strike.point:
		point_plan(s)
	elif not (s.p[app.slot].brace>0. or s.p[app.slot].driven):
		plan(s)
	if moment:
		pass
	elif report:
		contact_line(report)
	elif soft_touch(s) and s.t-s.touch<92 and app.kind!="official":
		contact_line("Light contact   ·   %s   ·   No damage" % PART[int(s.touch_region)],amber)
	elif s.t-p.deny<54 and app.kind!="tutorial":
		contact_line("Recover before trying again")
	if app.kind=="tutorial":
		var l=app.lesson
		var x=w*.5-541
		rect(x,h-188,1082,162,panels)
		txt(x+24,h-154,"%02d    /    %s     ·     %d of %d" % [l.lesson+1,l.TITLES[l.lesson],mini(l.phase+1,l.COUNTS[l.lesson]),l.COUNTS[l.lesson]],18,amber,bold)
		var action=l.hint(a)
		if l.demo:
			action="Watch   /   "+action
		if l.done:
			action="Lesson complete.   Enter or %s   %s" % [a.label(19),"Lessons" if l.lesson==7 else "Continue"]
		elif s.finish>=0 and not l.demo:
			action="Press %s to try this step again." % a.label(10)
		txt(x+24,h-117,action,23,paper,bold)
		txt(x+24,h-84,l.status(s,p,a),17,amber if l.failure else faded,sans)
		var fraction=clampf(float(s.t)/l.DEMO_TICKS,0.,1.) if l.demo else (1. if l.done else l.amount)
		if l.demo or l.done or l.lesson in [1,2] or (l.lesson==0 and l.phase==0) or (l.lesson==4 and l.phase<2):
			rect(x+24,h-74,880,3,edge)
			rect(x+24,h-74,880*fraction,3,amber)
		txt(x+24,h-48,"%s  Reset step      %s  Rewind      %s  %s      %s  Swap      %s / %s  Lesson      %s  Pause" % [a.label(10),a.label(18),a.label(11),"Resume" if app.frozen else ("25% speed" if app.slow else "Slow"),a.label(17),a.label(20),a.label(19),a.label(15)],16,faded)
		if l.lesson==0 and l.history.size()>2:
			var pts=PackedVector2Array()
			for v in l.history:
				pts.append(Vector2(x+1001,h-111)+Vector2(v.x,-v.y)*54.)
			draw_polyline(pts,amber,2.)
	elif app.kind=="practice":
		rect(w*.5-595,h-119,1190,93,panels)
		var o=s.p[1-app.slot]
		if app.adapter.planning:
			rect(w*.5-595,h-166,1190,40,panels)
			mid(w*.5,h-139,strike_help(),17,paper)
		mid(w*.5,h-85,"%s   /   Contact %.2f s   /   Your feet %d N   /   Partner feet %d N   /   Floor %d N   /   Balance %d%%" % [LEVEL[app.partner],s.bind/240.,roundi(p.sole_load),roundi(o.sole_load),roundi(o.load),roundi(100*o.balance)],16,paper,mono)
		mid(w*.5,h-51,"G   %s partner     Shift + G   Self     %s   Reset     %s   %s     %s   Tick     %s   Markers     %s   Review     %s   Camera" % ["Restore" if o.limp else "Drop",a.label(10),a.label(11),app.rate_label(),a.label(12),a.label(16),a.label(13),a.label(9)],17,amber)
	elif s.age<780 and s.finish<0:
		rect(w*.5-502,h-80,1004,51,panels)
		mid(w*.5,h-47,strike_help() if a.planning else "Mouse   Steer / flick      %s   Fine      %s   Thrust      %s   Draw      %s   Lunge      %s %s   Lean      %s   Camera      %s   Pause" % [a.label(5),a.label(6),a.label(7),a.label(8),a.label(21),a.label(22),a.label(9),a.label(15)],18,paper)
	if app.frozen and app.kind!="official":
		mid(w*.5,205,"Single tick     /     %s to resume" % a.label(11),19,amber,bold)

func pause_screen(result):
	panel()
	var s=app.state
	var x=99
	var y=h*.5-356
	if result:
		var label="Match drawn" if s.winner<0 else "Match won"
		txt(x,y+42,label.to_upper(),20,amber,mono)
		txt(x,y+147,NAMES[int(s.winner)] if s.winner>=0 else "Draw",87,paper,serif)
		var reason=FINISH[int(s.reason)]
		txt(x,y+206,"%s    /    %.1f s    /    %d hits" % [reason,s.finish/240.,s.marks.size()],24,paper)
		txt(x,y+254,"Vitality     %d   /   %d" % [ceili(s.p[0].hp),ceili(s.p[1].hp)],18,faded,mono)
	else:
		txt(x,y+140,"Paused",76,paper,serif)
		txt(x,y+194,"Duel     ·     %.1f s     ·     %s" % [s.t/240.,CAMS[app.cam]],21,faded)
	button("again" if result else "resume",x,y+306,465,63,"Rematch" if result else "Resume",1)
	button("review",x,y+395,465,59,"Review exchange")
	button("options",x,y+458,465,59,"Controls & settings")
	if not result:
		button("again",x,y+521,465,59,"Restart match" if app.kind=="official" else "Restart trial")
	button("home",x,y+584,465,59,"Main menu")
	button("quit",x,y+647,465,59,"Quit")

func review(s):
	scoreboard(s)
	var x=w*.5-636
	var y=h-181
	rect(x,y,1272,163,panels)
	scrub=Rect2(x+24,y+49,1224,30)
	var f=s.t/maxf(1.,s.end)
	rect(x+24,y+61,1224,5,Color("596265"))
	rect(x+24,y+61,1224*f,5,amber)
	for e in s.events:
		rect(x+24+1224*e/maxf(1.,s.end),y+56,2,15,paper)
	for m in s.marks:
		rect(x+24+1224*m.t/maxf(1.,s.end),y+53,3,20,coral if m.injury!=1 else faded)
		if m.opened>=0:
			draw_circle(Vector2(x+24+1224*m.opened/maxf(1.,s.end),y+63),4,amber)
	draw_circle(Vector2(x+24+1224*f,y+63),8,amber)
	var mode="REVIEW"
	if not app.playback.is_empty():
		mode="EXAMPLE" if app.playback.example else "SAVED REPLAY"
	var info="%s   %06d / %06d   ·   %.3f s   ·   Drag to orbit   ·   Wheel to zoom" % [mode,s.t,s.end,s.t/240.]
	txt(x+24,y+33,app.replay_error if app.replay_error else info,16,amber if app.replay_error else paper,mono)
	right(x+1245,y+33,"Bind  %.3f s  ·  Gap  %.2f mm" % [s.bind/240.,s.gap*1000.],16,amber,mono)
	var entries=[["prev","‹ Contact",121],["minus","−1",58],["play","Pause" if app.playing else "Play",84],["plus","+1",58],["next","Contact ›",121],["speed",str(app.replay_rate)+" ×",91],["focus",["Centre","Hand","Impact"][app.stage.focus],99]]
	if app.playback.is_empty():
		entries.append(["save","Saved" if app.saved else "Save replay",132])
		if app.kind!="official":
			entries.append(["take","Take over",117])
	entries.append(["back","Return" if app.playback.is_empty() else "Main menu",127])
	var dx=x+24
	for e in entries:
		button(e[0],dx,y+92,e[2],46,e[1],2)
		dx+=e[2]+12
	touch_cue(s,true)
	var detail=damage_label(s,true)
	if s.finish<0 and soft_touch(s) and s.touch>maxf(s.p[0].opened,s.p[1].opened) and not (s.p[0].embedded or s.p[1].embedded):
		detail="%s   ·   Light contact   ·   %s   ·   No damage" % [NAMES[1-int(s.touch_slot)],PART[int(s.touch_region)]]
	contact_line(detail if detail else "No damaging contact yet")

func _draw():
	if not app or not app.state:
		return
	buttons.clear()
	factor=minf(size.x/1440.,size.y/900.)
	w=size.x/factor
	h=size.y/factor
	draw_set_transform(Vector2.ZERO,0.,Vector2.ONE*factor)
	match app.page:
		"home": title()
		"setup": setup(false)
		"practice": setup(true)
		"options": options()
		"lessons": curriculum()
		"live": live(app.state)
		"pause": pause_screen(false)
		"result": pause_screen(true)
		"review": review(app.state)
