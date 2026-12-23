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
var camera
var hud
var layer
var menu
var mode="menu"          # menu, duel, paused, over
var demo=false
var ended=0.
var debt=0.
var slow=false
var setup={"mine":0,"his":0,"level":1,"gore":true,"sensitivity":1.,"volume":.6,"view":0}
# The player's hand.
var aim=Vector2.ZERO
var turn_push=0.
var press=0
var act=0
var cut=0
var hold=false
var strong=false
var drawing=false        # The left button is down,
var path=Vector2.ZERO    # and has been drawn so far.
var chosen=-1
var recent=[]            # What the mouse did in the last moments: [when, how far].
var flicked=-9.
var clock=0.
# The camera's own heading: it does not turn when he does.
var view_yaw=0.
var eye=Vector3.ZERO
var look=Vector3.ZERO
var orbit=0.
var qa=null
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
	state=ask("start %d %d %d %d %d" % [mine,his,setup.level,seed_now,1 if watch else 0])
	shapes=ask("shapes")
	for i in 2:
		men[i].build(shapes,i,DRESS[i])
		swords[i].build(shapes,i)
	blood.clear()
	aim=Vector2.ZERO
	turn_push=0.
	press=0
	let_go()
	last_word={}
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

# Nothing is held any more: no parry, no cut half drawn.
func let_go():
	act=0
	hold=false
	drawing=false
	chosen=-1
	path=Vector2.ZERO
	recent=[]
	hud.gesture=[]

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
	act=what
	cut=which
	hold=keep_up
	strong=hard

# He holds G, and has no sword in hand yet or is still getting hold of it.
func taking_up():
	var m=state.m[0]
	return Input.is_physical_key_pressed(KEY_G) and (not m.armed or m.doing=="taking up his sword")

# Which cut a line drawn that way is (x to the right, y up).
func cut_of(d):
	var a=rad_to_deg(atan2(d.y,d.x))
	if a>112.5+45. or a<-157.5: return 3      # To the left: a level cut from the right.
	if a<-112.5: return 1                       # Down and to the left.
	if a<-67.5: return 0                        # Down.
	if a<-22.5: return 2                        # Down and to the right.
	if a<22.5: return 4                         # To the right.
	return 5                                    # Upward.

# Which cut of his a parry with the hand there meets.
func parry_of(p):
	if p.length()<.35: return 6
	var a=rad_to_deg(atan2(p.y,p.x))
	# (His right is on my left.)
	if a>67.5 and a<112.5: return 0
	if a>=112.5 and a<157.5: return 1
	if a>22.5 and a<=67.5: return 2
	if a>=157.5 or a<-157.5: return 3
	if absf(a)<=22.5: return 4
	return 5

func guard_of(p):
	if p.length()<.38: return 0
	if absf(p.y)>absf(p.x): return 1 if p.y>0 else 2
	return 3 if p.x>0 else 4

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
			KEY_F: if not demo: give(2)
			KEY_SPACE: if not demo: give(3)
			KEY_G: if not demo and state.m[0].armed: hud.say("Your sword is in your hand",Color(1,1,1,.8))
	if demo:
		return
	if e is InputEventMouseMotion:
		var d=Vector2(e.relative.x,-e.relative.y)*float(setup.sensitivity)
		if drawing:
			path+=d
			hud.gesture.append(Vector2(clampf(path.x*.35,-70,70),-clampf(path.y*.35,-70,70)))
			if hud.gesture.size()>40: hud.gesture.pop_front()
			if path.length()>38. and chosen<0:
				chosen=cut_of(path)
				give(1,chosen,true,Input.is_physical_key_pressed(KEY_SHIFT))
			return
		recent.append([clock,d])
		while recent.size() and clock-recent[0][0]>.085:
			recent.pop_front()
		var far=Vector2.ZERO
		var long=0.
		for r in recent:
			far+=r[1]
			long+=r[1].length()
		# Fast and straight, it is a cut; slow, it moves the guard.
		if far.length()>120. and far.length()>.8*long and clock-flicked>.45 and act!=4:
			flicked=clock
			recent=[]
			give(1,cut_of(far),false,Input.is_physical_key_pressed(KEY_SHIFT))
			return
		if clock-flicked<.22:
			return
		var speed=.0042
		var next=aim+d*speed
		if absf(next.x)>1.:
			turn_push=clampf(turn_push-(next.x-signf(next.x))*4.,-1.,1.)
		aim=Vector2(clampf(next.x,-1.,1.),clampf(next.y,-1.,1.))
		if aim.length()>1.: aim=aim.normalized()
	elif e is InputEventMouseButton:
		if e.button_index==MOUSE_BUTTON_LEFT:
			if e.pressed:
				drawing=true
				path=Vector2.ZERO
				chosen=-1
				hud.gesture=[Vector2.ZERO]
			elif drawing:
				drawing=false
				hud.gesture=[]
				if chosen<0: give(2)
				if act==1: hold=false
				chosen=-1
				recent=[]
		elif e.button_index==MOUSE_BUTTON_RIGHT:
			if e.pressed:
				# (A cut half drawn is given up for it.)
				drawing=false
				chosen=-1
				hud.gesture=[]
				give(4,parry_of(aim),true)
			elif act==4:
				hold=false
				act=0

func key(a):
	return 1. if Input.is_physical_key_pressed(a) else 0.

func order():
	var fwd=key(KEY_W)-key(KEY_S)
	var side=key(KEY_D)-key(KEY_A)
	var turn=key(KEY_Z)-key(KEY_X)+turn_push+key(KEY_LEFT)-key(KEY_RIGHT)
	var lean=key(KEY_E)-key(KEY_Q)
	var guard=guard_of(aim)
	if taking_up():
		if act!=5:
			press+=1
			act=5
		hold=true
	elif act==5:
		act=0
		hold=false
		press+=1
	hud.turning=turn
	return "%.2f %.2f %.3f %.2f %d %d %d %d %d %d %d %d" % [fwd,side,clampf(turn,-1.,1.),lean,int(key(KEY_C)),int(key(KEY_B)),guard,act,cut,int(hold),press,int(strong)]

# ---- Every frame. ----
func _process(dt):
	if core==null or qa!=null:
		return
	advance(dt)

func advance(dt):
	dt=minf(dt,.05)
	clock+=dt
	turn_push=move_toward(turn_push,0.,dt*3.)
	if mode=="paused":
		return
	debt+=dt*TICKS*(.25 if slow else 1.)
	var n=int(debt)
	debt-=n
	if n>0:
		var words=qa.order() if qa!=null and qa.plays else ("0 0 0 0 0 0 0 0 0 0 0 0" if demo else order())
		state=ask("step %d %s" % [n,words])
	frame_state(dt*(.25 if slow else 1.))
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

func vec(a,k=0):
	return Vector3(a[k],a[k+1],a[k+2])

func frame_state(dt):
	var gore=1. if setup.gore else 0.
	var contacts=PackedVector4Array()
	for i in 2:
		var m=state.m[i]
		men[i].place(state.b)
		swords[i].place(state.b)
		swords[i].update(state.t,gore)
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
	hud.aim=aim
	hud.guard=guard_of(aim)
	hud.held=""
	# What he is really doing, not what the buttons ask.
	var doing=state.m[0].doing
	if drawing and chosen>=0 and act==1 and doing in ["raising","raised"]: hud.held=hud.CUTS[chosen]+(" (strong)" if strong else "")+": let go"
	elif act==4 and hold and doing=="parrying": hud.held="Parrying: "+["above","high left","high right","left","right","low","the point"][cut]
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
			hud.say("You lost your sword" if who==0 else "He lost his sword",hud.INK)
		3:
			hud.say("You have it again" if who==0 else "He has his sword again",hud.INK)
		4:
			sound.tone(3,.8)
		5:
			hud.say("You are senseless" if who==0 else "He is senseless",hud.INK,true)
		6:
			hud.say("You are dead" if who==0 else "He is dead",hud.INK,true)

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
