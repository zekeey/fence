extends Node3D
# The game: a menu, a duel, and the player's hands. The simulation runs 240
# times a second in the native library; this gives it the player's orders and
# draws what it says.
const TICKS=240.
var core
var shapes
var state
var court
var blood
var sound
var men=[]
var swords=[]
var trails=[]
var was_doing=["",""]
var camera
var hud
var layer
var menu
var mode="menu"          # menu, duel, paused, over
var demo=false
var ended=0.
var debt=0.
var slow=false
var setup={"mine":0,"his":0,"level":1,"gore":true,"sensitivity":1.,"volume":.6,"view":0,"faces":true,"warns":true}
# The player's hand.
var cursor=Vector2.ZERO  # Where he points, on the screen, from its middle; the sword's point goes there.
var point=Vector2.ZERO   # The same place on a plane before him: to his right, and above his chest, m.
var mark=Vector3.ZERO    # And on the other man: where a thrust sent now would go.
var deep=1.25            # How far before him his point is just now, m.
var middle=Vector2.ZERO  # Where the middle of that plane lies on the screen,
var span=200.            # and how many pixels a metre of it is.
var side=0               # The side of his guard the cursor is on: see SIDES.
var press=0
var act=0
var cut=0
var hold=false
var strong=false
var dip=0.               # A cut drawn high (+) or low (-).
var gave=0               # The tick he last told him something.
var drawing=false        # The left button is down: he is drawing a cut,
var path=Vector2.ZERO    # so far;
var drawn_from=0.        # and this high he began it.
var drew=false           # It has been told, and is kept drawn back till he lets go.
var charging=false       # Q: he gathers himself for a lunge,
var began=false          # and has really begun to.
var his_was=Vector3.ZERO # Where the other man was, and how fast he goes.
var his_pace=Vector3.ZERO
var clock=0.
var stopped=0.          # A blow that tells holds everything still for a moment.
var drawn_out=0.        # And the last one is seen slowly.
# The camera's own heading: it does not turn when he does.
var view_yaw=0.
var eye=Vector3.ZERO
var look=Vector3.ZERO
var orbit=0.
var qa=null
# The seven sides: the way to it, the cut from there, his cut that a parry there
# meets, and the guard he stands in. (His right is on my left.)
const SIDES=[
	{"way":Vector2.ZERO,"cut":6,"parry":6,"guard":0},
	{"way":Vector2(0,1),"cut":0,"parry":0,"guard":1},
	{"way":Vector2(.76,.65),"cut":1,"parry":2,"guard":3},
	{"way":Vector2(1,-.05),"cut":3,"parry":4,"guard":3},
	{"way":Vector2(0,-1),"cut":5,"parry":5,"guard":2},
	{"way":Vector2(-1,-.05),"cut":4,"parry":3,"guard":4},
	{"way":Vector2(-.76,.65),"cut":2,"parry":1,"guard":4},
]
const VIEWS=["Over the shoulder","Through his eyes","From the side","From above"]
const SWORDS=["Longsword","Rapier","Scimitar","Greatsword"]
const LEVELS=["Apprentice","Rival","Master"]
const SEG=["pelvis","belly","chest","neck","head","shoulder","upper arm","forearm","hand","fingers","fingers","thumb","thumb","shoulder","upper arm","forearm","hand","fingers","fingers","thumb","thumb","thigh","shin","foot","foot","thigh","shin","foot","foot"]
const ORGANS=["brain","spine","heart","great artery","throat artery","collar artery","arm artery","wrist artery","thigh artery","shin artery","windpipe","lung","liver","stomach","bowel"]
const DRESS=[
	{"jacket":Color("243c5e"),"hose":Color("3a3c42"),"boot":Color("2b2320"),"skin":Color("a87a5c"),"hair":Color("3a2a1e")},
	{"jacket":Color("5e211c"),"hose":Color("38322b"),"boot":Color("241e1c"),"skin":Color("9c6d50"),"hair":Color("1f1a18")},
]

func _ready():
	core=ClassDB.instantiate("MisuraCore") if ClassDB.class_exists("MisuraCore") else null
	if core==null:
		var l=Label.new()
		l.text="The simulation library could not be loaded.\nBuild it with tools/bridge.sh."
		add_child(l)
		push_error("MisuraCore is missing")
		return
	court=preload("res://view/court.gd").new()
	add_child(court)
	blood=preload("res://view/blood.gd").new()
	add_child(blood)
	blood.setup(court.floor_mesh.material_override)
	sound=preload("res://view/sound.gd").new()
	add_child(sound)
	for i in 2:
		var f=preload("res://view/figure.gd").new()
		add_child(f)
		men.append(f)
		var s=preload("res://view/sword.gd").new()
		add_child(s)
		swords.append(s)
		var t=preload("res://view/trail.gd").new()
		add_child(t)
		trails.append(t)
	camera=Camera3D.new()
	camera.near=.03
	camera.far=60.
	camera.fov=58.
	add_child(camera)
	layer=CanvasLayer.new()
	add_child(layer)
	hud=preload("res://ui/hud.gd").new()
	layer.add_child(hud)
	recall()
	menu=preload("res://ui/menu.gd").new()
	menu.game=self
	layer.add_child(menu)
	var args=OS.get_cmdline_user_args()
	if args.size() and args[0]=="--qa":
		qa=load("res://qa.gd").new()
		qa.game=self
		add_child(qa)
		return
	begin(true)
	show_menu()

# ---- Settings are kept between games. ----
func recall():
	var c=ConfigFile.new()
	if c.load("user://misura1.cfg")==OK:
		for k in setup:
			setup[k]=c.get_value("setup",k,setup[k])
	sound.volume=setup.volume

func keep():
	if qa!=null:
		return
	var c=ConfigFile.new()
	for k in setup:
		c.set_value("setup",k,setup[k])
	c.save("user://misura1.cfg")

# ---- A duel. ----
func ask(line):
	return JSON.parse_string(core.run(line))

func begin(watch,seed_value=-1):
	demo=watch
	var seed_now=seed_value if seed_value>=0 else randi()%1000000
	var his=setup.his
	var mine=setup.mine
	state=ask("start %d %d %d %d %d" % [mine,his,setup.level,seed_now,1 if watch else 2 if qa!=null and qa.alone else 0])
	shapes=ask("shapes")
	for i in 2:
		men[i].build(shapes,i,DRESS[i])
		swords[i].build(shapes,i)
		trails[i].clear()
		was_doing[i]=""
	blood.clear()
	cursor=Vector2.ZERO
	press=0
	let_go()
	last_word={}
	his_was=Vector3.ZERO
	his_pace=Vector3.ZERO
	stopped=0.
	drawn_out=0.
	ended=0.
	debt=0.
	slow=false
	view_yaw=0.
	hud.banners=[]
	eye=Vector3(0,1.7,4.)
	look=Vector3(0,1.2,0)
	mode="duel"
	hud.visible=not watch
	frame_state(0.)
	follow(1.)
	if not watch:
		Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

# Nothing is held any more: no parry, no cut kept raised.
func let_go():
	act=0
	hold=false
	drawing=false
	drew=false
	charging=false
	path=Vector2.ZERO
	hud.stroke=[]

func show_menu():
	mode="menu"
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	hud.visible=false
	menu.open("start")

func pause():
	if mode!="duel" or demo and qa==null:
		return
	mode="paused"
	let_go()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	menu.open("pause")

func resume():
	mode="duel"
	menu.close()
	let_go()
	Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

func _notification(what):
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT and mode=="duel" and not demo and qa==null:
		pause()

# ---- His hand on the mouse. ----
func give(what,which=0,keep_up=false,hard=false):
	if taking_up():
		hud.say("Not now: let go of G first",Color("f0b48a"))
		return
	press+=1
	gave=state.t
	charging=what==3 and keep_up
	began=false
	dip=0.
	act=what
	cut=which
	hold=keep_up
	strong=hard

# He holds G, and has no sword in hand yet or is still getting hold of it.
func taking_up():
	var m=state.m[0]
	return Input.is_physical_key_pressed(KEY_G) and (not m.armed or m.doing=="taking up his sword")

# ---- Where he points. ----
# The cursor lies on the screen; the sword's point is sent to the place on a
# plane before him that is seen there, and a thrust to the place on the other man.
func aim():
	var m=state.m[0]
	var root=men[0].bone(0).origin
	root.y=0.
	var f=float(m.faces)
	var ahead=Vector3(-sin(f),0,-cos(f))
	var right=Vector3(cos(f),0,-sin(f))
	var chest=Vector3(m.com[0],1.36,m.com[2])
	# (Only while he is on guard: in a parry or a stroke the plane stays where it was.)
	if m.armed and m.doing=="on guard":
		deep=lerpf(deep,clampf((vec(m.tip)-chest).dot(ahead),.45,1.5),.25)
	var screen=get_viewport().get_visible_rect().size
	var at=screen*.5+cursor
	var from=camera.project_ray_origin(at)
	var way=camera.project_ray_normal(at)
	var hit=meets(from,way,chest+ahead*deep,ahead)
	point=Vector2((hit-chest).dot(right),hit.y-1.36)
	point=Vector2(clampf(point.x,-.9,.9),clampf(point.y,-1.,.85))
	# On the other man: the plane through him that faces the eye.
	var him=men[1].bone(2).origin
	var facing=Vector3(way.x,0,way.z).normalized()
	mark=meets(from,way,him-facing*.10,facing)
	# Pointing at him he means him, and he is moving: a little of the way he goes is added.
	if Vector2(mark.x-him.x,mark.z-him.z).length()<.45:
		mark+=his_pace*.10
	var centre=chest+ahead*deep+Vector3.UP*-.05
	middle=camera.unproject_position(centre)
	span=maxf(camera.unproject_position(centre+right*.5).distance_to(middle)*2.,60.)
	if (int(setup.view) if qa==null or qa.view<0 else qa.view)==2:
		# From the side that plane is seen on edge: there the screen itself is the plane.
		span=maxf(camera.unproject_position(centre+Vector3.UP*.5).distance_to(middle)*2.,60.)
		point=Vector2(clampf((at.x-middle.x)/span,-.9,.9),clampf((middle.y-at.y)/span-.05,-1.,.85))
	elif not drawing:
		# The cursor goes no farther than the sword can, or it would have to come all the way back.
		var seen=camera.unproject_position(chest+ahead*deep+right*point.x+Vector3.UP*point.y)-screen*.5
		var over=cursor-seen
		if over.length()>26. and not camera.is_position_behind(chest+ahead*deep):
			cursor=seen+over.limit_length(26.)
	side=side_at(point)

func meets(from,way,on,normal):
	var towards=way.dot(normal)
	if absf(towards)<.05:
		return on
	var far=(on-from).dot(normal)/towards
	return from+way*clampf(far,.3,12.)

# The side of his guard a place on that plane is on.
func side_at(p):
	var d=p+Vector2(0,.05)
	if d.length()<.27:
		return 0
	var best=-9.
	var next=0
	for k in range(1,SIDES.size()):
		var near=d.normalized().dot(SIDES[k].way.normalized())+(.05 if k==side else 0.)
		if near>best:
			best=near
			next=k
	return next

# Which cut a line drawn that way is (x to the right, y up): it begins where he begins it.
func cut_of(d):
	var a=rad_to_deg(atan2(d.y,d.x))
	if a>157. or a<-157.: return 3              # To the left: a level cut from the right.
	if a<-112.: return 1                        # Down and to the left.
	if a<-68.: return 0                         # Down.
	if a<-23.: return 2                         # Down and to the right.
	if a<23.: return 4                          # To the right.
	return 5                                    # Upward.

func _input(e):
	if mode=="menu" or mode=="paused" or mode=="over" and ended>1.2:
		return
	if e is InputEventKey and e.pressed and not e.echo:
		match e.physical_keycode:
			KEY_ESCAPE:
				if demo:
					show_menu()
				else:
					pause()
			KEY_H: hud.show_help=not hud.show_help
			KEY_V: setup.view=(int(setup.view)+1)%VIEWS.size(); keep(); hud.say(VIEWS[setup.view],Color(1,1,1,.8))
			KEY_T: slow=not slow; hud.say("Slow" if slow else "Full speed",Color(1,1,1,.8))
			KEY_R: if not demo: thrust()
			KEY_Q: if not demo: gather()
			KEY_G: if not demo and state.m[0].armed: hud.say("Your sword is in your hand",Color(1,1,1,.8))
	if demo:
		return
	if e is InputEventMouseMotion:
		var d=e.relative*float(setup.sensitivity)
		var half=get_viewport().get_visible_rect().size*.5-Vector2(12,12)
		cursor=(cursor+d).clamp(-half,half)
		if drawing:
			path+=Vector2(d.x,-d.y)
			hud.stroke.append(cursor)
			if hud.stroke.size()>60: hud.stroke.pop_front()
			if path.length()>70. and not drew:
				drew=true
				aim()
				give(1,cut_of(path),true)
				dip=clampf(((drawn_from+point.y)*.5+.05)/.55,-1.,1.)
		elif act==4 and hold:
			# A parry goes along to the side he points to.
			var was=side
			aim()
			if side!=was: give(4,SIDES[side].parry,true)
	elif e is InputEventMouseButton:
		if e.button_index==MOUSE_BUTTON_LEFT:
			if e.pressed:
				aim()
				if charging:
					act=0
					hold=false
				charging=false
				drawing=true
				drew=false
				path=Vector2.ZERO
				drawn_from=point.y
				hud.stroke=[cursor]
			elif drawing:
				drawing=false
				if drew:
					if act==1: hold=false
				else: hud.word("Hold and swipe to cut",hud.INK)
				drew=false
				hud.stroke=[]
		elif e.button_index==MOUSE_BUTTON_RIGHT:
			if e.pressed:
				# (What he was about is given up for it.)
				drawing=false
				drew=false
				charging=false
				hud.stroke=[]
				aim()
				give(4,SIDES[side].parry,true)
			elif act==4:
				# (Tapped, it is still made: the parry lasts its shortest time.)
				hold=false

# Q: he draws back for a lunge, and gathers himself as long as he waits. Again, and he leaves it.
func gather():
	if charging:
		charging=false
		act=0
		hold=false
		return
	give(3,0,true)

# R: a thrust to where he points; or, drawn back for it, the lunge.
func thrust():
	if charging and act==3:
		hold=false
		charging=false
		return
	give(2)

func key(a):
	return 1. if Input.is_physical_key_pressed(a) else 0.

func order():
	var fwd=key(KEY_W)-key(KEY_S)
	var across=key(KEY_D)-key(KEY_A)
	var turn=key(KEY_LEFT)-key(KEY_RIGHT)
	if turn==0. and setup.faces and state.m[0].doing!="taking up his sword":
		# He keeps his front to the other man, as quickly as he can turn.
		var to=men[1].bone(0).origin-men[0].bone(0).origin
		turn=clampf(wrapf(atan2(-to.x,-to.z)-state.m[0].faces,-PI,PI)*6.,-1.,1.)
	var lean=key(KEY_X)-key(KEY_Z)
	aim()
	# (Put down for want of breath, or knocked out of it, he is not charging any more.)
	var ready=state.m[0].doing in ["raising","raised"] and int(state.m[0].act)==3
	began=began or charging and ready
	if charging and (began and not ready or state.m[0].doing in ["hurt","beaten","unarmed","taking up his sword","down"] or state.m[0].refused!="" and state.m[0].refused_at>=gave):
		charging=false
		act=0
		hold=false
	if taking_up():
		if act!=5:
			press+=1
			act=5
		hold=true
	elif act==5:
		act=0
		hold=false
		press+=1
	return "%.2f %.2f %.3f %.2f %d %d 0 %d %d %d %d %d %.3f %.3f 1 %.3f %.3f %.3f %.2f" % [fwd,across,clampf(turn,-1.,1.),lean,int(key(KEY_C)),int(key(KEY_B)),act,cut,int(hold),press,int(strong),point.x,point.y,mark.x,mark.y,mark.z,dip]

# ---- Every frame. ----
func _process(dt):
	if core==null or qa!=null:
		return
	advance(dt)

func advance(dt):
	dt=minf(dt,.05)
	clock+=dt
	if mode=="paused":
		return
	var pace=.25 if slow else 1.
	if stopped>0.:
		stopped-=dt
		pace=0.
	elif drawn_out>0.:
		drawn_out-=dt
		pace*=.3
	debt+=dt*TICKS*pace
	var n=int(debt)
	debt-=n
	if n>0:
		var words=qa.order() if qa!=null and qa.plays else ("0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0" if demo else order())
		state=ask("step %d %s" % [n,words])
	frame_state(dt*pace)
	follow(dt)
	if mode=="duel" and state.over>=0:
		ended+=dt
		if ended>3.:
			if demo:
				begin(true)
				if menu.visible: mode="menu"
			else:
				mode="over"
				Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				menu.open("over")
	elif mode=="menu" and state.over>=0:
		ended+=dt
		if ended>5.:
			begin(true)
			mode="menu"
			hud.visible=false

# How near his stroke is to landing, 0 as he begins to raise it .. 1 as it comes.
func his_near():
	var his=state.m[1]
	match his.doing:
		"raising": return .75*his.through
		"raised": return .75
		"striking","lunging": return 1.
	return 0.

func vec(a,k=0):
	return Vector3(a[k],a[k+1],a[k+2])

func frame_state(dt):
	if dt>0.:
		var here=vec(state.m[1].com)
		if his_was!=Vector3.ZERO: his_pace=his_pace.lerp(((here-his_was)/dt).limit_length(3.),1.-exp(-dt*12.))
		his_was=here
	var gore=1. if setup.gore else 0.
	var contacts=PackedVector4Array()
	for i in 2:
		var m=state.m[i]
		men[i].place(state.b)
		swords[i].place(state.b)
		swords[i].update(state.t,gore)
		var strikes=m.doing in ["striking","lunging"]
		var tip=vec(m.tip)
		trails[i].follow(tip.lerp(swords[i].global_position,.55),tip,strikes and m.through>.12,dt)
		if strikes and not was_doing[i] in ["striking","lunging"]: sound.tone(1,.75 if m.strong else .45)
		if m.doing=="raising" and was_doing[i]!="raising": sound.tone(1,.30 if m.strong else .20,.55)
		was_doing[i]=m.doing
		men[i].wound(m.wounds,state.t,gore)
		men[i].pale(m.blood)
		for seg in [23,24,27,28,0,2]:
			var k=(men[i].first+seg)*7
			contacts.append(Vector4(state.b[k],state.b[k+1],state.b[k+2],.06 if seg>20 else .14))
		if m.lodged>.02:
			swords[i].stain(m.lodged+.02,state.t)
		if gore>0. and dt>0. and not m.dead:
			for w in m.wounds:
				if w[4]>.00012:
					blood.bleed(vec(w,7),-vec(w,10),w[4],dt)
	court.update_contacts(contacts)
	var paving=court.floor_mesh.material_override
	paving.set_shader_parameter("gore",gore)
	paving.set_shader_parameter("now",state.t/TICKS)
	if dt>0.:
		blood.advance(dt)
	hud.state=state
	hud.cursor=cursor
	hud.middle=middle
	hud.span=span
	hud.side=side
	hud.parried=0
	for k in SIDES.size():
		if SIDES[k].parry==int(state.m[0].cut): hud.parried=k
	hud.raised=drew and act==1
	hud.charging=charging
	hud.parrying=act==4
	# Where his stroke is coming from: the side to parry on.
	hud.coming=-1
	hud.coming_near=his_near()
	var his=state.m[1]
	if setup.warns and not demo and his.doing in ["raising","raised","striking","lunging"] and men[1].bone(0).origin.distance_to(men[0].bone(0).origin)<3.2:
		for k in SIDES.size():
			if SIDES[k].parry==(int(his.cut) if int(his.act)==1 else 6): hud.coming=k
	for e in state.e:
		happen(e)
	state.e=[]

var last_word={}
func happen(e):
	var who=int(e[2])
	var at=vec(e,9)
	match int(e[0]):
		0:
			sound.tone(0,clampf(.18+e[3]*.14,.1,.9))
		1:
			var kind=int(e[5])
			var seg=int(e[4])
			var mine=who==1
			if kind==3:
				sound.tone(3,.35)
				return
			if e[6]<.002:
				return
			var key_now="%d_%d_%d" % [who,seg,kind]
			var fresh=state.t-last_word.get(key_now,-999)>60
			last_word[key_now]=state.t
			if fresh:
				sound.tone(2,clampf(.3+e[6]*8.,.3,.95))
				stopped=.075 if e[6]>.03 else .05
				if setup.gore and e[6]>.005:
					blood.splash(at,(at-men[who].bone(2).origin).normalized(),clampf(e[6]*12.,.2,1.4))
				swords[1-who].stain(clampf(.12+e[6]*2.,.1,.5),state.t)
			# Said once it is as deep as it goes: the last word on it stands.
			var organs=[]
			for k in ORGANS.size():
				if int(e[7])>>k&1: organs.append(ORGANS[k])
			var word=("Scratch" if kind==0 else "Cut" if kind==1 else "Pierced")
			if kind==1 and e[6]>.03: word="Deep cut"
			if kind==2 and e[6]>.18: word="Run through"
			var line="%s: %s%s" % [word,SEG[seg],(", "+", ".join(organs)) if organs.size() else ""]
			if kind==0 and not fresh: return
			var color=hud.BLUE.lightened(.35) if mine else hud.RED.lightened(.3)
			for b in hud.banners:
				if b.size()>4 and b[4]==key_now:
					b[0]=line
					b[2]=2.4
					b[3]=organs.size()>0
					return
			hud.say(line,color,organs.size()>0)
			hud.banners[0].append(key_now)
		2:
			hud.say("Your sword is struck from your hand" if who==0 else "You strike the sword from his hand",hud.INK,true)
		3:
			hud.say("You have it again" if who==0 else "He has his sword again",hud.INK)
		4:
			sound.tone(3,.8)
		5:
			hud.say("You are senseless" if who==0 else "He is senseless",hud.INK,true)
		6:
			drawn_out=.9
			hud.say("You are dead" if who==0 else "He is dead",hud.INK,true)
		7:
			hud.word("Parried" if who==0 else "He parries",hud.GUARD if who==0 else hud.INK)
		8:
			stopped=.09
			sound.tone(0,1.)
			hud.word("Perfect parry" if who==0 else "He parries perfectly",hud.GOLD if who==0 else hud.INK)
		9:
			hud.word("Blocked" if who==0 else "He blocks",hud.INK)
		10:
			stopped=.06
			hud.word("Your guard is broken" if who==0 else "His guard is broken",hud.RED if who==0 else hud.GOLD)

# ---- The camera: it follows him, but holds still when he turns, cuts or leans. ----
func follow(dt):
	var a=men[0].bone(0).origin
	var b=men[1].bone(0).origin
	var mid=(a+b)*.5
	var want
	var at
	var quick=1.-exp(-dt*7.)
	var v=0 if demo and qa==null else int(setup.view)
	if mode=="menu" or demo and (qa==null or qa.view<0):
		orbit+=dt*.10
		want=mid+Vector3(sin(orbit)*3.5,.75,cos(orbit)*3.5)
		at=mid+Vector3(0,.15,0)
		quick=1.-exp(-dt*2.)
		men[0].hide_head(false)
	else:
		if qa!=null and qa.view>=0: v=qa.view
		# Only when the other man leaves the middle does it ease round to him.
		var to=b-a
		var bearing=atan2(-to.x,-to.z)
		if not setup.faces and not demo:
			# Turning by hand he may turn right away; the view comes after him then, or he could not see his sword.
			var turned=wrapf(float(state.m[0].faces)-view_yaw,-PI,PI)
			bearing=view_yaw if absf(turned)<deg_to_rad(35.) else float(state.m[0].faces)
		var off=wrapf(bearing-view_yaw,-PI,PI)
		var most=deg_to_rad(12. if v==0 else 20.)
		if absf(off)>most:
			view_yaw=wrapf(view_yaw+clampf(off-signf(off)*most*.4,-1.*dt,1.*dt),-PI,PI)
		var ahead=Vector3(-sin(view_yaw),0,-cos(view_yaw))
		var right=Vector3(cos(view_yaw),0,-sin(view_yaw))
		match v:
			0:
				var low=clampf(a.y/.95,.45,1.)
				want=Vector3(a.x,.95*low,a.z)-ahead*1.7+right*.86+Vector3.UP*.95
				at=Vector3(a.x,1.04*low,a.z)+ahead*1.9+right*.10
			1:
				var head=men[0].bone(4).origin
				want=head+ahead*.06+Vector3.UP*.05
				at=want+ahead*2.-Vector3.UP*.42
				quick=1.-exp(-dt*14.)
			2:
				var across=(b-a)
				across.y=0
				across=across.normalized() if across.length()>.2 else ahead
				var side=ahead.cross(Vector3.UP).normalized()
				want=mid+side*3.3+Vector3.UP*.35
				at=mid+Vector3.UP*.12
				quick=1.-exp(-dt*3.)
			3:
				want=a-ahead*2.1+Vector3.UP*2.1
				at=mid+Vector3(0,-.1,0)
		men[0].hide_head(v==1)
	if dt>=1.: quick=1.
	eye=eye.lerp(want,quick)
	look=look.lerp(at,quick)
	# Not through the walls.
	eye.x=clampf(eye.x,-5.6,5.6)
	eye.z=clampf(eye.z,-5.6,5.6)
	camera.global_position=eye
	if eye.distance_to(look)>.05:
		camera.look_at(look,Vector3.UP)
	camera.fov=74. if v==1 and mode!="menu" else 58.
