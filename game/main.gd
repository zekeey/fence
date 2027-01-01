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
var sparks
var dust
var men=[]
var swords=[]
var trails=[]
var was_doing=["",""]
var camera
var hud
var layer
var menu
var lessons
var mode="menu"          # menu, duel, paused, over
var demo=false
var ended=0.
var debt=0.
var slow=false
var setup={"mine":0,"his":0,"level":1,"gore":true,"sensitivity":1.,"volume":.6,"view":0,"faces":true,"warns":true,"opens":true,"beats":true,"learned":0,"terms":0,"exact":true,"dress":0,"fought":false}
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
var gave=0               # The tick he last told him something.
var drawing=false        # The left button is down: he is drawn back for an attack, and lets it go with the button.
var swing=1              # The side of the other man the attack goes in on: see SIDES. (Never the middle.)
# A cut may come from any way round him: that is an angle, as misura::way_of has it: 0 from above, PI/2 from the right, PI from below.
var swing_way=PI*.25     # The way mine is to come from,
var steered=false        # Whether he has moved his hand yet: where the cursor lies before that says nothing.
var ward_way=0.          # and the way his comes, as he sees it, that my parry is for.
var answers=0            # Told to strike while he still parries: his answer goes off as the blades meet. 1: the button was down before, 2: he clicked.
var left_down=false      # The left button itself, whatever has come of it.
var held_at=Vector2.UP   # Where he points from the middle of the other man, in rings; while he is drawn back only his hand moves it.
var turning=0.           # So long he has pointed to another side than the one he is drawn back for, s.
var meant=Vector3.ZERO   # Where on the other man he pointed as he let go.
var drawn_side=0         # The side he is drawn back for.
var his_was=Vector3.ZERO # Where the other man was, and how fast he goes.
var his_pace=Vector3.ZERO
# The marks go with the other man: the middle of his chest on the screen, and how big the ring round him is.
var foe=Vector2.ZERO
var foe_ring=100.
var ring_aim=Vector2.ZERO # Cursor relative to his chest, in ring radii, positive up.
var skip=0               # How many skips he has been told to make, and the way of the last.
var skip_way=Vector2.ZERO
var leaping=0.           # So long he still waits to be told the way of one, s.
var foul=0               # How many fouls he has been told to try, and which the last was: see FOULS.
var foul_kind=0
var leaves=false         # What he was drawing back for before the skip is given up when it comes.
var blows_was=0          # The blows of the exchange so far, to hear each new one.
var his_blood=[1.,1.]    # What each had left, to tell what a hit has cost.
var clock=0.
# The camera's own heading: it does not turn when he does.
var view_yaw=0.
var eye=Vector3.ZERO
var look=Vector3.ZERO
var orbit=0.
# A blow is felt: the eye is knocked the way it goes, and comes back.
var knock=Vector3.ZERO
var knock_v=Vector3.ZERO
var over_=1.             # From above he is looked at from over his right shoulder, 1, or his left, -1.
var closer=0.            # And it goes in a little with a stroke of his own.
var had_steps=[0,0]
var was_press=[0,0]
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
const SWORDS=["Sabre","Épée","Rapier"]
const LEVELS=["Apprentice","Rival","Master"]
const SEG=["pelvis","belly","chest","neck","head","shoulder","upper arm","forearm","hand","fingers","fingers","thumb","thumb","shoulder","upper arm","forearm","hand","fingers","fingers","thumb","thumb","thigh","shin","foot","foot","thigh","shin","foot","foot"]
const ORGANS=["brain","spine","heart","great artery","throat artery","collar artery","arm artery","wrist artery","thigh artery","shin artery","windpipe","lung","liver","stomach","bowel"]

func _ready():
	# (Checks are silent, always.)
	if "--qa" in OS.get_cmdline_user_args(): AudioServer.set_bus_mute(0,true)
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
	blood.core=core
	blood.setup(court.floor_mesh.material_override)
	blood.men=men
	sound=preload("res://view/sound.gd").new()
	add_child(sound)
	get_tree().auto_accept_quit=false
	sparks=preload("res://view/sparks.gd").new()
	add_child(sparks)
	dust=preload("res://view/dust.gd").new()
	add_child(dust)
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
	# (A check is the same whatever the player has chosen.)
	if not "--qa" in OS.get_cmdline_user_args(): recall()
	else: sound.volume=setup.volume
	lessons=preload("res://lessons.gd").new()
	lessons.game=self
	layer.add_child(lessons)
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
	# (There were four other swords once: longsword, rapier, scimitar, greatsword.)
	var old=not c.has_section_key("setup","three") and c.has_section_key("setup","mine")
	for k in ["mine","his"]: setup[k]=2 if old and int(setup[k])==1 else 0 if old else clampi(int(setup[k]),0,SWORDS.size()-1)
	# (The seventh lesson was another one before, and so were the ninth and the twelfth.)
	if not c.has_section_key("setup","exchange"): setup.learned=int(setup.learned)&~64
	if not c.has_section_key("setup","wounds"): setup.learned=int(setup.learned)&~(256|2048)
	# (Turning by hand was easily switched on without its being known what it does: the view then goes with him and
	# not with the other man. Once, it is put back; whoever wants it can have it again.)
	if not c.has_section_key("setup","facing"): setup.faces=true
	# (There were thirteen lessons once; the twelfth, on binding wounds, is no more.)
	if not c.has_section_key("setup","twelve"): setup.learned=int(setup.learned)&2047|(int(setup.learned)>>12&1)<<11
	sound.volume=setup.volume
	hud.show_help=not bool(setup.fought) and int(setup.learned)==0

func switch_blood(on):
	setup.gore=on
	# (It is seen at once, though everything stands still behind the menu.)
	blood.tell(1. if on else 0.)
	if state!=null and mode=="paused": frame_state(0.)
	keep()

func keep():
	if qa!=null:
		return
	var c=ConfigFile.new()
	for k in setup:
		c.set_value("setup",k,setup[k])
	c.set_value("setup","three",true)
	c.set_value("setup","exchange",true)
	c.set_value("setup","wounds",true)
	c.set_value("setup","facing",true)
	c.set_value("setup","twelve",true)
	c.save("user://misura1.cfg")

# ---- A duel. ----
func ask(line):
	# (Made whole, both are clean again too.)
	if line=="mend": for m in men: m.stains.clear()
	return JSON.parse_string(core.run(line))

# What they both wear: the cape, or the uniform. (That is read from its file when it is first wanted.)
const DRESSES=["Cape","Uniform"]
const Uniform=preload("res://view/fighter_model.gd")
var worn=0
var uniforms=[]
func wear(k):
	if k==worn: return
	worn=k
	if k==1 and uniforms.is_empty(): uniforms=Uniform.load_fighters()
	for i in 2:
		var f=(preload("res://view/uniformed.gd") if k==1 else preload("res://view/figure.gd")).new()
		if k==1: f.model=uniforms[i]
		add_child(f)
		men[i].queue_free()
		men[i]=f

func begin(watch,seed_value=-1):
	demo=watch
	var seed_now=seed_value if seed_value>=0 else randi()%1000000
	var his=setup.his
	var mine=setup.mine
	state=ask("start %d %d %d %d %d %d" % [mine,his,setup.level,seed_now,1 if watch else 2 if lessons.on or qa!=null and qa.alone else 0,0 if watch and qa==null or lessons.on else int(setup.terms)])
	shapes=ask("shapes")
	wear(int(setup.dress))
	for i in 2:
		men[i].build(shapes,i,Uniform.DRESS[i] if worn==1 else men[i].model.DRESS[i])
		swords[i].build(shapes,i)
		trails[i].clear()
		was_doing[i]=""
		had_steps[i]=0
	sparks.clear()
	dust.clear()
	staggers=[-1,0.]
	foul=0
	knock=Vector3.ZERO
	knock_v=Vector3.ZERO
	closer=0.
	blood.clear()
	last=[0.,0.]
	was_in=[0.,0.]
	bound_at=-1
	tip_was=[Vector3.ZERO,Vector3.ZERO]
	tip_pace=[Vector3.ZERO,Vector3.ZERO]
	tip_hard=[Vector3.ZERO,Vector3.ZERO]
	cursor=Vector2.ZERO
	steered=false
	swing_way=PI*.25
	over_=1.
	press=0
	cancel_actions()
	last_word={}
	hurt_was=[[0,0,0,0,0,0],[0,0,0,0,0,0]]
	hud.me_told=[-1,"",0.]
	hud.him_told=[-1,"",0.]
	his_was=Vector3.ZERO
	his_pace=Vector3.ZERO
	astray=Vector2.ZERO
	astray_ring=0.
	open_astray=Vector2.ZERO
	hud.opening=Vector2(-999,-999)
	skip=0
	blows_was=0
	his_blood=[1.,1.]
	hud.hits=[]
	hud.said=["",Color.WHITE,0.]
	ended=0.
	debt=0.
	slow=false
	view_yaw=0.
	hud.banners=[]
	hud.dawn=9.
	eye=Vector3(0,1.7,4.)
	look=Vector3(0,1.2,0)
	mode="duel"
	hud.visible=not watch
	if not watch and int(state.terms)==1: hud.say("To first blood, the best of six",hud.GOLD,true)
	if not watch and not setup.faces: hud.say("You turn by hand, with the left and right arrows. (Esc, Always face him, to change it)",Color(1,1,1,.8))
	frame_state(0.)
	follow(1.)
	if not watch:
		Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

# Nothing is held any more: no parry, no cut kept raised.
func let_go():
	act=0
	hold=false
	drawing=false
	turning=0.

# A click, pending answer or delayed skip belongs to the bout it was made in.
func cancel_actions():
	let_go()
	winds=false
	gathers=false
	coil_was=-1.
	hud.moment=["",0.,0.]
	left_down=false
	answers=0
	leaping=0.
	leaves=false

func show_menu():
	mode="menu"
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	hud.visible=false
	menu.open("start")

func pause():
	if mode!="duel" or demo and qa==null:
		return
	mode="paused"
	cancel_actions()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	menu.open("pause")

func resume():
	mode="duel"
	menu.close()
	let_go()
	Input.mouse_mode=Input.MOUSE_MODE_CAPTURED

var quitting=false
func quit_game():
	if quitting: return
	quitting=true
	sound.stop()
	get_tree().paused=true
	# Start the wait on a fresh frame. A long loading frame can otherwise
	# exhaust the timer before the mixer releases stopped playbacks.
	await get_tree().process_frame
	await get_tree().create_timer(.2,true,false,true).timeout
	get_tree().quit()

func _notification(what):
	if what==NOTIFICATION_WM_CLOSE_REQUEST and sound!=null:
		quit_game()
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT and mode=="duel" and not demo and qa==null:
		pause()

# ---- His hand on the mouse. ----
func give(what,which=0,keep_up=false,hard=false):
	# (He knows the keys: the list of them goes out of the way, and stays away. H has it back.)
	if hud.show_help and not demo and not lessons.on and qa==null:
		hud.show_help=false
		setup.fought=true
		keep()
	if taking_up():
		hud.say("Not now: let go of G first",Color("f0b48a"))
		return
	if leaping>0.: spring_off()
	# (What he asks for now is not given up for a skip told before.)
	leaves=false
	press+=1
	gathers=false        # (What he had gathered goes into this.)
	gave=state.t
	turning=0.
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
	# (Thrown out of a skip he flies past where he pointed: the point stays on the place on the other man it was meant for.)
	if act==2 and not drawing and (m.doing=="skipping" or int(m.running)==1): mark=him+meant
	var centre=chest+ahead*deep+Vector3.UP*-.05
	middle=camera.unproject_position(centre)
	span=maxf(camera.unproject_position(centre+right*.5).distance_to(middle)*2.,60.)
	if (int(setup.view) if qa==null or qa.view<0 else qa.view)==2:
		# From the side that plane is seen on edge: there the screen itself is the plane.
		span=maxf(camera.unproject_position(centre+Vector3.UP*.5).distance_to(middle)*2.,60.)
		point=Vector2(clampf((at.x-middle.x)/span,-.9,.9),clampf((middle.y-at.y)/span-.05,-1.,.85))
	elif not drawing and not (act==4 and hold):
		# The cursor goes no farther than the sword can, or it would have to come all the way back.
		var seen=camera.unproject_position(chest+ahead*deep+right*point.x+Vector3.UP*point.y)-screen*.5
		var over=cursor-seen
		# (But all round the other man it goes where the hand goes: there it says where a swing comes from.)
		if over.length()>26. and at.distance_to(foe)>foe_ring*1.45 and not camera.is_position_behind(chest+ahead*deep):
			cursor=seen+over.limit_length(26.)
	at=screen*.5+cursor
	ring_aim=Vector2(at.x-foe.x,foe.y-at.y)/foe_ring
	side=side_at(ring_aim)
	if not drawing: held_at=ring_aim
	# (On his body one aims at a place, and a hair's breadth there would be another way altogether: it stays as it was. It is
	# what lies round him that says from where.)
	if steered and not on_body(held_at): swing_way=fposmod(atan2(held_at.x,held_at.y),TAU)
	swing=swing_at(Vector2(sin(swing_way),cos(swing_way)))
	if ring_aim.length()>=.50: ward_way=fposmod(atan2(-ring_aim.x,ring_aim.y),TAU)

var open_place=-1
var open_astray=Vector2.ZERO
var open_since=1.
# What is drawn on the two of them, once the camera has moved.
func place_marks():
	hud.cursor=cursor
	var eye_on=not camera.is_position_behind(men[1].bone(4).origin)
	hud.over_him=camera.unproject_position(men[1].bone(4).origin+Vector3.UP*.30) if eye_on else Vector2(-999,-999)
	hud.tip=camera.unproject_position(vec(state.m[0].tip))
	var near_him=men[1].bone(0).origin.distance_to(men[0].bone(0).origin)
	var open_at=vec(state.m[1].opening)
	# (Where he is open changes from one place on him to another: the mark slides there, and does not hop.)
	var seen_open=setup.opens and eye_on and near_him<4. and not state.m[1].dead
	var open_is=camera.unproject_position(open_at) if seen_open else Vector2(-999,-999)
	if not seen_open or hud.opening.x<-900.: open_astray=Vector2.ZERO
	elif int(state.m[1].opening_at)!=open_place:
		open_astray=hud.opening-open_is
		open_since=0.
	open_place=int(state.m[1].opening_at)
	hud.opening=open_is+open_astray
	# (Seen through himself a mark would seem to be on him.)
	hud.behind_me=0.
	if eye_on and not camera.is_position_behind(men[0].bone(4).origin) and not int(setup.view)==1:
		for q in [[4,.13],[2,.19],[1,.17]]:
			var mine_=men[0].bone(q[0]).origin
			if camera.global_position.distance_to(mine_)>camera.global_position.distance_to(open_at): continue
			var on_me=camera.unproject_position(mine_)
			var wide_=camera.unproject_position(mine_+camera.global_basis.x*q[1]).distance_to(on_me)
			hud.behind_me=maxf(hud.behind_me,1.-smoothstep(wide_*.9,wide_*1.25,hud.opening.distance_to(on_me)))
	hud.open_ring=maxf(camera.unproject_position(open_at+camera.global_basis.x*.08).distance_to(camera.unproject_position(open_at)),7.) if eye_on else 7.

# The ring round him, after the camera has moved. It is where he is. Only through the final swing it holds still, for whoever
# aims at a mark on it; and then it does not spring back to him but comes, in a sixth of a second.
var astray=Vector2.ZERO     # How far it is from where he is, on the screen, and how much bigger.
var astray_ring=0.
var let_loose=1.        # Since it was let go again, s.
func ring_follows(dt):
	var him=men[1].bone(2).origin
	if camera.is_position_behind(him): return
	var is_at=camera.unproject_position(him)
	var is_big=clampf(camera.unproject_position(him+camera.global_basis.x*.40).distance_to(is_at),56.,170.)
	if state.m[1].doing in ["striking","lunging"] and not demo:
		astray=foe-is_at
		astray_ring=foe_ring-is_big
		let_loose=0.
	else:
		let_loose+=dt
		var left=exp(-dt*20.*minf(let_loose/.09,1.))
		astray*=left
		astray_ring*=left
	var foe_was=foe
	var ring_was=foe_ring
	foe=is_at+astray
	foe_ring=is_big+astray_ring
	# (A parry that is held goes with him as he moves: only the hand takes it off its mark. So does a cursor that lies on the
	# ring round him, or the way a swing comes from would change by itself. On his body it does not: there one has to aim.)
	var middle_=get_viewport().get_visible_rect().size*.5
	var lies_=(middle_+cursor).distance_to(foe_was)/maxf(ring_was,1.)
	# (And drawn back for a swing, only his hand takes it round.)
	if not steered and mode!="menu" and not demo: cursor=foe-middle_      # (Till he moves his hand it rests on him.)
	elif act==4 and hold or drawing or lies_>.55 and lies_<1.5:
		cursor=foe+(middle_+cursor-foe_was)*foe_ring/ring_was-middle_
	# (Nor does he slip out from above it as the two come nearer and the eye looks down: it stays at the height of him it was at.)
	elif lies_<=.55: cursor.y=foe.y+(middle_.y+cursor.y-foe_was.y)*foe_ring/ring_was-middle_.y

func meets(from,way,on,normal):
	var towards=way.dot(normal)
	if absf(towards)<.05:
		return on
	var far=(on-from).dot(normal)/towards
	return from+way*clampf(far,.3,12.)

# The side of the ring round him a place is on; within its middle it is a thrust.
func side_at(d):
	if d.length()<.50:
		return 0
	var best=-9.
	var next=0
	for k in range(1,SIDES.size()):
		var near=d.normalized().dot(SIDES[k].way.normalized())+(.05 if k==side else 0.)
		if near>best:
			best=near
			next=k
	return next

# The side of him an attack goes in on: the way to the cursor from the middle of him.
# (Near the line between two sides, and in the middle itself, it stays as it was.)
func swing_at(d):
	if d.length()<.30: return swing
	var best=-9.
	var next=swing
	for k in range(1,SIDES.size()):
		var near=d.normalized().dot(SIDES[k].way.normalized())+(.10 if k==swing else 0.)
		if near>best:
			best=near
			next=k
	return next

# Whether that place, in rings from the middle of his chest, is on his body: breast and belly.
func on_body(d): return Vector2(d.x/.55,(d.y+.20)/.72).length()<1.

# How far one way round is from another.
func ways_apart(a,b): return absf(wrapf(a-b,-PI,PI))

# He is told to make the attack from there.
func strike(keep_up):
	drawn_side=swing
	give(1,SIDES[swing].cut,keep_up)

# And to parry what comes from there: a cut, or in the middle of him a thrust.
func parry_there():
	give(4,SIDES[side].parry,true)

# While he parries and the stroke is still on its way, the parry goes before anything else.
func comes_on():
	return act==4 and hold and float(state.m[0].open)<=0. and (state.m[1].doing in ["raising","striking","lunging"] or state.m[1].doing=="raised" and state.m[0].doing=="beaten")

func draw_back():
	answers=0
	aim()
	drawing=true
	strike(true)

# While the button is down he may take it round with him: a little way, and his arm goes along; far round, and it is another
# stroke: he shows him one, and the other comes.
const ANOTHER=.70
const TURNS=1.05         # For a swing it takes more: nearer than that, his arm only goes along.
func turn_over(dt):
	var m=state.m[0]
	# The blades have met: now his answer, kept back only if the button is still down.
	if answers>0 and act!=4: answers=0
	if answers==3 and (float(m.open)>0. or not comes_on()): thrust()
	# (The stroke never came: a click is then an attack of his own, and with the button down he goes on parrying.)
	if answers>0 and not comes_on() and (float(m.open)>0. or answers==2 and not left_down):
		draw_back()
		if not left_down:
			drawing=false
			strike(false)
	# (After a skip, too, with the button still down.)
	if left_down and not drawing and act==0 and m.doing in ["on guard","recovering"]: draw_back()
	if not drawing or not act in [1,2]: return
	if m.doing in ["raising","raised"] and ways_apart(swing_way,float(m.way))>TURNS:
		turning+=dt
		if turning>.07: strike(true)
	else: turning=0.
	# (Struck or stopped while he held it, he draws back again as soon as he can.)
	if m.doing=="on guard" and state.t-gave>36 and m.wind>.15 and int(m.foul)==0: strike(true)

func _input(e):
	if mode=="menu" or mode=="paused" or mode=="over" and ended>1.2:
		return
	if lessons.input(e):
		# (Or the same press would go on to the button that has just come up.)
		get_viewport().set_input_as_handled()
		return
	if state.halted>=0 or state.over>=0:
		# View, help, speed and pause still work. A held parry is read at the restart.
		if not (e is InputEventKey and e.physical_keycode in [KEY_ESCAPE,KEY_H,KEY_V,KEY_T]):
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
			KEY_Q: if not demo: thrust()
			KEY_E: if not demo: winds=true; gathers=true
			KEY_R: if not demo: foul_play(3)
			KEY_F: if not demo: without_honour()
			KEY_SPACE: if not demo: leap()
			KEY_G: if not demo and state.m[0].armed: hud.say("Your sword is in your hand",Color(1,1,1,.8))
	if demo:
		return
	if e is InputEventKey and e.physical_keycode==KEY_E and not e.pressed: lunge()
	if e is InputEventKey and e.physical_keycode==KEY_SHIFT and not e.echo:
		ward(e.pressed,Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT))
	if e is InputEventMouseMotion:
		var d=e.relative*float(setup.sensitivity)
		steered=steered or d!=Vector2.ZERO
		var half=get_viewport().get_visible_rect().size*.5-Vector2(12,12)
		cursor=(cursor+d).clamp(-half,half)
		if drawing:
			# (Where he points on him now, if that is still the same side: then he is only following him.)
			var at=get_viewport().get_visible_rect().size*.5+cursor
			held_at=Vector2(at.x-foe.x,foe.y-at.y)/foe_ring
		if act==4 and hold:
			# A parry goes along to the side he points to.
			aim()
			# (Without exact parries, one that is right as the stroke comes stays so.)
			var right=not setup.exact and state.m[1].doing in ["striking","lunging"] and state.m[0].covered and (cut==6)==(int(state.m[1].act)!=1)
			if not right and ((side==0)!=(cut==6) or side>0 and ways_apart(ward_way,float(state.m[0].way))>ANOTHER): parry_there()
	elif e is InputEventMouseButton:
		if e.button_index==MOUSE_BUTTON_LEFT:
			if e.pressed:
				left_down=true
				if comes_on(): answers=2
				else: draw_back()
			else:
				left_down=false
				if answers==1: answers=0
				if drawing:
					aim()
					drawing=false
					meant=mark-men[1].bone(2).origin
					# (Gone over to another side, or knocked out of it meanwhile, it is told anew: it comes as soon as it can.)
					if act in [1,2]:
						var off_=ways_apart(swing_way,float(state.m[0].way))
						if off_>TURNS or off_>ANOTHER and state.m[0].doing=="raised" or not state.m[0].doing in ["raising","raised"]: strike(false)
						hold=false
		elif e.button_index==MOUSE_BUTTON_RIGHT:
			ward(e.pressed,Input.is_physical_key_pressed(KEY_SHIFT))

# The parry: the right button, or Shift for a hand on a trackpad. (With both down, it lasts till both are up.)
func ward(down,other):
	if other and act==4 and hold: return
	if down:
		# (What he was about is given up for it. The button still down, he means to answer.)
		drawing=false
		answers=int(left_down)
		aim()
		parry_there()
	elif act==4:
		# (Tapped, it is still made: the parry lasts its shortest time.)
		hold=false
		# The left button still down, he goes over from the parry to his answer.
		if left_down: draw_back()

# Space: a skip the way he is going; standing still, back.
# (Space may come a moment before the key that says where: he waits a blink for it.)
func leap():
	leaping=.045
	leaves=drawing
	if way_pressed()!=Vector2.ZERO: spring_off()

func way_pressed():
	return Vector2(key(KEY_D)-key(KEY_A),key(KEY_W)-key(KEY_S))

func spring_off():
	leaping=0.
	skip+=1
	skip_way=way_pressed()

# E held: he gathers himself for a lunge; let go, it goes. There are three marks to let it go at, each later and stronger than
# the last (timing::ripe, second, third). Before the first there is nothing in it, and nothing comes of it.
const MARKS=[.40,.95,1.60]
var gathers=false        # The key is down for it.
func lunge():
	if not gathers: return
	gathers=false
	if state.m[0].coil<MARKS[0]:
		if state.m[0].armed and state.m[0].coil>=0.: hud.moment=["Hold E to the first mark",0.,1.2]
		return
	answers=0
	drawing=false
	aim()
	meant=mark-men[1].bone(2).origin
	give(3,SIDES[0].cut)

# Q: the thrust, where he points, as quick as the key. (While he parries it is his answer, as the blades meet.)
func thrust():
	if comes_on():
		answers=3
		return
	answers=0
	drawing=false
	aim()
	meant=mark-men[1].bone(2).origin
	give(2,SIDES[0].cut)

# F: whatever is nearest to hand: his sword, after a perfect parry; else by where he points the hilt, the shoulder or the boot.
func without_honour():
	aim()
	if int(state.m[0].wrests)==1 and state.m[1].armed: foul_play(5)
	elif not state.m[1].armed or mark.y<men[1].bone(0).origin.y+.08: foul_play(2)
	else: foul_play(1)

# What no gentleman does. (Told while he is drawn back, it puts that down; with the button still held he draws back again after it.)
func foul_play(kind):
	aim()
	foul+=1
	foul_kind=kind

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
	if taking_up():
		if act!=5:
			press+=1
			act=5
		hold=true
	elif act==5:
		act=0
		hold=false
		press+=1
	# (Pointed at the middle of him, a cut goes where it usually goes from its side.)
	var ring=ring_aim
	if act==1 and on_body(ring): ring=Vector2(sin(swing_way),cos(swing_way))*1.05
	if not (setup.exact or act==1 and state.m[0].doing in ["raising","raised","striking"]): ring=Vector2(99,99)
	var way=swing_way if act==1 else ward_way if act==4 and cut!=6 else -1.
	return "%.2f %.2f %.3f %.2f %d %d 0 %d %d %d %d %d %.3f %.3f 1 %.3f %.3f %.3f %d %.1f %.1f %d %d %d%s" % [fwd,across,clampf(turn,-1.,1.),lean,int(key(KEY_C)),int(key(KEY_B)),act,cut,int(hold),press,int(strong)+2*int(winding()),point.x,point.y,mark.x,mark.y,mark.z,skip,skip_way.x,skip_way.y,foul,foul_kind,0," %.4f %.4f %.4f" % [ring.x,ring.y,way]]

# E held, he winds himself back, for the lunge or whatever else comes next. (Touched and let go between two frames, it is told all the same.)
var winds=false
func winding():
	var told=winds or Input.is_physical_key_pressed(KEY_E)
	winds=false
	return told and not taking_up()

# ---- Every frame. ----
func _process(dt):
	if core==null or qa!=null:
		return
	advance(dt)
	keep_up(dt)

# If the machine cannot draw it fast enough at full sharpness, the scene (not the words on it) is drawn a little coarser.
# If that is no help (the screen itself may be the slow one), it is left as sharp as it was.
const SHARPNESS=[1.,.85,.72,.6]
var sharp=0
var lagging=0.
var frame_time=.008
var slower=0.            # How long a frame took before it was made coarser, or 0.
var enough=0.            # And how long it may take.
func keep_up(dt):
	if enough<=0.: enough=1.35/clampf(DisplayServer.screen_get_refresh_rate(),50.,100.)
	if dt<.1: frame_time=lerpf(frame_time,dt,.04)
	lagging=lagging+dt if frame_time>enough else 0.
	if lagging<1.5 or sharp<0: return
	lagging=0.
	if slower>0. and frame_time>slower*.93:
		sharp=-1
		get_viewport().scaling_3d_scale=1.
	elif sharp<SHARPNESS.size()-1:
		slower=frame_time
		sharp+=1
		get_viewport().scaling_3d_scale=SHARPNESS[sharp]

func advance(dt):
	dt=minf(dt,.05)
	clock+=dt
	if mode=="paused":
		return
	# (A blow that tells holds everything still for a moment, and the last one is seen slowly. The duel does that itself,
	# DuelState::dwells: it is told of every tick all the same.)
	var held=float(state.pace)
	var clocked=.25 if slow and held>0. else 1.
	var pace=clocked*held
	if leaping>0.:
		leaping-=dt
		if leaping<=0. or way_pressed()!=Vector2.ZERO: spring_off()
	if state.halted<0 and state.over<0: turn_over(dt*pace)
	debt+=dt*TICKS*clocked
	var n=int(debt)
	debt-=n
	if n>0:
		var words=qa.order() if qa!=null and qa.plays else ("0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0" if demo else order())
		var fighting=state.halted<0 and state.over<0
		core.run("at %.4f" % debt)
		state=ask("step %d %s" % [n,words])
		if fighting and (state.halted>=0 or state.over>=0):
			cancel_actions()
	frame_state(dt*pace)
	lessons.think(dt*pace,dt)
	follow(dt)
	# (The camera has moved: the ring is drawn where he is seen now, if he is seen.)
	var body=men[1].bone(2).origin
	if camera.is_position_behind(body):
		hud.foe=Vector2(-9999,-9999)
		hud.coming=-1
	else:
		ring_follows(dt)
		open_since+=dt
		open_astray*=exp(-dt*20.*minf(open_since/.09,1.))
		hud.foe=foe
		hud.ring=foe_ring
	place_marks()
	if mode=="duel" and state.over>=0:
		if ended==0. and int(state.terms)==1 and not state.m[0].dead and not state.m[1].dead:
			# The last bout over, they are bound as after the others.
			for i in 2: men[i].dressed(state.m[i])
			hud.dawn=0.
		ended+=dt
		if ended>3.:
			if demo:
				begin(true)
				if menu.visible: mode="menu"
			else:
				mode="over"
				Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				hud.me_told=[-1,"",0.]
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

# How the points of the swords go, m/s.
var was_in=[0.,0.]       # How deep each one's blade has been in the other, while it is.
var tip_pace=[Vector3.ZERO,Vector3.ZERO]
var tip_hard=[Vector3.ZERO,Vector3.ZERO]      # (and how they went a moment ago: a blow is stopped by what it hits)
var tip_was=[Vector3.ZERO,Vector3.ZERO]

# What is left in a man who is dead comes out of his worst wound, in jets that sink, for as long as it lasts.
var bound_at=-1          # When their wounds were last bound, between two bouts.
var last=[0.,0.]
func last_of(i,dt):
	var m=state.m[i]
	last[i]+=dt
	if last[i]>4.5: return
	var worst=-1
	var most=-1.
	for k in m.wounds.size():
		var w=m.wounds[k]
		if int(w[1])==0: continue
		var much=w[4]+(.02 if int(w[5])&1020 else 0.)+(.03 if state.t-w[6]<TICKS*(last[i]+1.) else 0.)+w[2]*.05
		if much>most: most=much; worst=k
	if worst<0: return
	var w=m.wounds[worst]
	var beats=fmod(last[i]*(1.9-.13*last[i]),1.)
	blood.bleed(i*100+99,vec(w,7),-vec(w,10),.030*exp(-last[i]*.34),dt,true,false,.35+1.5*exp(-20.*(beats-.2)*(beats-.2)),last[i],i,.55*exp(-last[i]*.62))

func vec(a,k=0):
	return Vector3(a[k],a[k+1],a[k+2])

func frame_state(dt):
	# (A wound may have got better: blood dries, or in a lesson he is made whole.)
	for i in 2:
		if i==0 and hurt_was[0][0]>int(state.m[0].hurt[0]) and not lessons.on and int(state.halted)<0 and int(state.m[0].hurt[0])==0: hud.word("Your eye clears",hud.GOOD)
		for k in 6: hurt_was[i][k]=mini(hurt_was[i][k],int(state.m[i].hurt[k]))
	if dt>0.:
		var here=vec(state.m[1].com)
		if his_was!=Vector3.ZERO: his_pace=his_pace.lerp(((here-his_was)/dt).limit_length(3.),1.-exp(-dt*12.))
		his_was=here
	var gore=1. if setup.gore else 0.
	var contacts=PackedVector4Array()
	for i in 2:
		var m=state.m[i]
		swords[i].place(state.b)
		men[i].handle=swords[i].handle() if int(m.armed)==1 and not m.dead else null
		men[i].place(state.b,dt)
		swords[i].update(state.t,gore)
		var strikes=state.halted<0 and state.over<0 and m.doing in ["striking","lunging"]
		var kind=weapon_of(i)
		trails[i].weight=1.5 if m.strong else 1. if int(m.act)==1 else .8
		var tip=vec(m.tip)
		trails[i].follow(tip.lerp(swords[i].global_position,.55),tip,strikes and m.through>.12,dt)
		if strikes and not was_doing[i] in ["striking","lunging"]:
			sound.swing(kind,1. if m.strong else .6)
			if i==0 and not demo: closer=1.
		# (Drawing back he taps with his foot; showing one side and then another he does it again.)
		if m.doing=="raising" and (was_doing[i]!="raising" or m.press!=was_press[i]): sound.foot(.30)
		was_press[i]=m.press
		# His steps, and the stamp that goes with a blow.
		if int(m.steps)>had_steps[i]: sound.foot(.9 if strikes or was_doing[i] in ["striking","lunging"] else .16)
		had_steps[i]=int(m.steps)
		was_doing[i]=m.doing
		# (A hand held to a wound in the belly or the chest draws it together.)
		var pressed=int(m.presses) if int(m.on_it)==1 else -1
		var open=men[i].wound(m.wounds,state.t,gore,pressed)
		# And it grows red with it.
		men[i].bloody_hand(dt if pressed>=0 else 0.,gore)
		men[i].organs.update(open,m,dt,gore)
		men[i].bandages(m,gore)
		men[i].pale(m.blood)
		for seg in [23,24,27,28,0,2]:
			var k=(men[i].first+seg)*7
			contacts.append(Vector4(state.b[k],state.b[k+1],state.b[k+2],.06 if seg>20 else .14))
		if m.lodged>.0:
			swords[i].stain(m.lodged+.02,state.t)
		# (As it comes out, what it held back comes after it.)
		if was_in[i]>.02 and m.lodged<=0. and dt>0. and gore>0. and state.m[1-i].wounds.size():
			var w=state.m[1-i].wounds[-1]
			blood.burst(vec(w,7),-vec(w,10),(vec(m.tip)-vec(w,7)).normalized()*4.,clampf(was_in[i]*7.,.25,.8),true,1-i)
			sound.spurt(.5)
		was_in[i]=maxf(m.lodged,was_in[i]) if m.lodged>0. else 0.
		if dt>0.:
			tip_pace[i]=((tip-tip_was[i])/dt).limit_length(30.) if tip_was[i]!=Vector3.ZERO else Vector3.ZERO
			tip_was[i]=tip
			tip_hard[i]=tip_pace[i] if tip_pace[i].length()>tip_hard[i].length() else tip_hard[i]*exp(-dt*9.)
		if gore>0. and dt>0.:
			# (A wet blade that is swung throws off what is on it.)
			if swords[i].coat>.01 and state.t-swords[i].bloody_at<240*9 and tip_pace[i].length()>4.: blood.flung(tip,tip_pace[i],dt)
			if m.dead: last_of(i,dt)
			else: for k in m.wounds.size():
				var w=m.wounds[k]
				if w[4]>.00012:
					# What comes from an artery comes with the beat of the heart, in a jet, and there is more of it to be
					# seen than it costs him. A hand on it stops the jet: then it wells out between the fingers.
					# (What has been bound no longer jets, unless it is opened again.)
					var artery=int(w[5])&1020!=0 and (w[6]>=bound_at or w[4]>.0020)
					blood.bleed(i*100+k,vec(w,7),-vec(w,10),w[4],dt,artery,k==pressed,men[i].organs.pulse(),(state.t-w[6])/TICKS,i)
	court.update_contacts(contacts)
	var paving=court.floor_mesh.material_override
	paving.set_shader_parameter("gore",gore)
	paving.set_shader_parameter("now",state.t/TICKS)
	if dt>0.:
		blood.flows=gore>0.
		blood.advance(dt)
		sparks.advance(dt)
		if staggers[1]>0.:
			staggers[1]-=dt
			var pace=vec(state.m[staggers[0]].com)-staggered_from
			for seg in [23,27]: if pace.length()>.004: dust.scuff(men[staggers[0]].bone(seg).origin,pace.normalized(),.34)
		if staggers[0]>=0: staggered_from=vec(state.m[staggers[0]].com)
		dust.advance(dt)
	hud.state=state
	hud.gore=bool(setup.gore)
	# (A skip has taken him out of what he was drawing back for.)
	if state.m[0].doing=="skipping" and leaves:
		leaves=false
		let_go()
	place_marks()
	hear_exchange()
	hud.side=side
	hud.parried=0
	for k in SIDES.size():
		if SIDES[k].parry==int(state.m[0].cut): hud.parried=k
	hud.parried_way=float(state.m[0].way)
	# (Drawn back, it is where his arm has come to that counts.)
	hud.swing_way=float(state.m[0].way) if drawing and state.m[0].doing in ["raising","raised"] else swing_way
	hud.raised=drawing and act in [1,2]
	tell_moment()
	hud.swing=swing
	hud.goes_for=int(state.m[0].aims) if int(state.m[0].aims)>=0 else int(called(0,int(SIDES[swing].cut))[4])
	hud.parrying=act==4
	# Where his stroke is coming from: the side to parry on.
	hud.coming=-1
	hud.coming_near=his_near()
	var his=state.m[1]
	if (setup.warns or lessons.on) and not demo and his.doing in ["raising","raised","striking","lunging"] and men[1].bone(0).origin.distance_to(men[0].bone(0).origin)<3.2:
		for k in SIDES.size():
			if SIDES[k].parry==(int(his.cut) if int(his.act)==1 else 6): hud.coming=k
		hud.coming_way=float(his.way)
	for i in 2: his_blood[i]=maxf(his_blood[i],state.m[i].blood) if state.t<2 else his_blood[i]
	for e in state.e:
		happen(e)
		lessons.saw(e)
	for i in 2: his_blood[i]=state.m[i].blood
	state.e=[]

# How much he has gathered, and how strong the lunge was that came of it.
var thrust_was=0
var coil_was=-1.
func tell_moment():
	var m=state.m[0]
	hud.coil=float(m.coil) if m.armed else -1.
	for k in 3:
		if m.coil>=MARKS[k] and coil_was<MARKS[k] and coil_was>=0. and not demo: sound.tone(6,.10+.08*k,1.6+.35*k)
	# (Gathered for too long he has let it go, with the key still down.)
	if coil_was>2.6 and m.coil<0. and int(m.thrusts)==thrust_was and m.doing=="on guard" and gathers: hud.moment=["Too long: E again",0.,1.]
	coil_was=float(m.coil)
	if int(m.thrusts)<thrust_was: thrust_was=0
	if int(m.thrusts)==thrust_was: return
	thrust_was=int(m.thrusts)
	if int(m.power)>1 and int(m.running)==0: hud.moment=[["","","Strong lunge","With all you have"][int(m.power)],.6 if int(m.power)==2 else 1.,1.]

# What goes on between them is heard: a drum with every blow that follows blow, louder and fuller the
# longer it lasts, and nothing when it stops.
func hear_exchange():
	var x=state.exchange
	var n=int(x[0])
	hud.heat=x[1]
	if n>blows_was and not demo:
		hud.pulse=clampf(.25+.15*n,0.,1.)
		if setup.beats and n>1: sound.beat(clampf(.16*n,0.,1.),n-2,clampf(x[2],.3,1.1))
	if int(x[3])>=5 and blows_was>0 and not demo: hud.word("%d blows" % int(x[3]),hud.INK)
	blows_was=n

var last_word={}
func happen(e):
	var who=int(e[2])
	var at=vec(e,9)
	match int(e[0]):
		0:
			sound.clash(weapon_of(0),weapon_of(1),e[3])
			var way=(vec(state.m[1-who].tip)-at).normalized()
			sparks.burst(at,way,e[3])
			strike_eye(way,.35*e[3] if not demo else 0.)
		1:
			var worse=tell_hurt(who)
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
			# What it cost him there and then, and what made it so.
			# (He may have none left that a wound could take at once: then it still says what it was.)
			var cost=maxf(his_blood[who]-state.m[who].blood,float(e[3]))/.55*100.
			his_blood[who]=state.m[who].blood
			var how=int(e[12])
			if mine:
				var praise=[]
				if how&2: praise.append("Opening")
				elif how&1: praise.append("Clean")
				elif how&16: praise.append("Glancing")
				if how&8: praise.append("caught him")
				hud.hit(camera.unproject_position(at),cost,", ".join(praise),how&3)
				if how&3: sound.tone(6,.55 if how&2 else .32,1.25 if how&2 else 1.)
			if fresh:
				sound.hit(kind==2,clampf(.35+e[6]*7.+(.2 if how&2 else 0.),.35,1.))
				var into=(men[who].bone(2).origin-men[1-who].bone(2).origin).normalized()
				strike_eye(into,1.3 if mine else 1.9)
				if setup.gore and e[6]>.005:
					# (Out of the wound this hit has made, and the way the blade went that made it.)
					var out=(at-men[who].bone(seg).origin).normalized()
					for w in state.m[who].wounds:
						if int(w[0])==seg and vec(w,7).distance_to(at)<.12: out=-vec(w,10)
					var hard=clampf(.25+e[6]*9.,.3,1.5)
					blood.burst(at,out,tip_hard[1-who],hard,kind==2,who)
					sound.spurt(hard)
					# Run through, it comes out behind him as well.
					if kind==2 and e[6]>.18: blood.burst(at-out*minf(e[6],.26),-out,Vector3.ZERO,hard*.7,true,who)
				swords[1-who].stain(clampf(.12+e[6]*2.,.1,.5),state.t)
			# Said once it is as deep as it goes: the last word on it stands.
			var organs=[]
			for k in ORGANS.size():
				if int(e[7])>>k&1: organs.append(ORGANS[k])
			var word=("Scratch" if kind==0 else "Cut" if kind==1 else "Pierced")
			if kind==1 and e[6]>.03: word="Deep cut"
			if kind==2 and e[6]>.18: word="Run through"
			if how&16 and kind>0: word="Grazed"
			var line="%s: %s%s" % [word,SEG[seg],(", "+", ".join(organs)) if organs.size() else ""]
			if not mine: worse=""
			if worse!="": line+=".  "+worse
			if kind==0 and not fresh: return
			var color=hud.BLUE.lightened(.35) if mine else hud.RED.lightened(.3)
			for b in hud.banners:
				if b.size()>4 and b[4]==key_now:
					if worse!="" or b.size()<6 or b[5]=="": b[0]=line
					b[2]=2.4
					b[3]=organs.size()>0
					return
			hud.say(line,color,organs.size()>0)
			hud.banners[0].append(key_now)
			hud.banners[0].append(worse)
		2:
			hud.say("Your sword is struck from your hand" if who==0 else "You strike the sword from his hand",hud.INK,true)
			# (Core: Mind::answer_in_kind.)
			if who==0 and not demo and not lessons.on and int(state.halted)<0 and conduct_of(0)=="":
				hud.say("Get clear, then hold G: he will wait, once" if int(state.waited)==0 else "He has waited once. He will not again",hud.INK if int(state.waited)==0 else hud.RED)
		3:
			hud.say("You have it again" if who==0 else "He has his sword again",hud.INK)
		4:
			sound.tone(3,.8)
		5:
			hud.say("You are senseless" if who==0 else "He is senseless",hud.INK,true)
		6:
			var again_=": struck once too often" if int(state.m[who].slain)==1 else ""
			hud.say(("You are dead" if who==0 else "He is dead")+again_,hud.INK,true)
		7:
			hud.word(parry_of(0) if who==0 else "He parries",hud.GUARD if who==0 else hud.INK)
		8:
			hud.word("Perfect: "+parry_of(0) if who==0 else "He parries perfectly",hud.GOLD if who==0 else hud.INK)
		9:
			hud.word("Blocked" if who==0 else "He blocks",hud.INK)
		10:
			hud.word("Your guard is broken" if who==0 else "His guard is broken",hud.RED if who==0 else hud.GOLD)
		11:
			sound.tone(1,.55,1.5)
		12: fouled(who,int(e[3]),int(e[12])==1,at)
		14:
			if not setup.gore: return
			sound.hit(true,1.)
			hud.say(("Your belly is cut open" if int(e[3])==4 else "Your chest is laid open") if who==0 else "His belly is cut open" if int(e[3])==4 else "His chest is laid open",hud.RED if who==0 else hud.GOLD,true)
		13:
			# A bout is decided.
			sound.tone(6,.5 if who==0 else .25,.7)
			# (What this very hit did stays.)
			hud.banners=hud.banners.filter(func(b): return b[2]>(3.39 if b[3] else 2.39))
			hud.said[2]=0.
			hud.say(("Both at once" if int(state.mortal)==1 else "Both at once: this bout is fought again") if who<0 else "First blood is yours" if who==0 else "First blood is his",hud.INK if who<0 else hud.GOLD if who==0 else hud.RED,true)
			if int(state.mortal)==1: hud.say("There will be no other bout: the wound is mortal",hud.INK)
		15:
			# And the next begins: both in their places, their wounds bound.
			bound_at=state.t
			for i in 2:
				men[i].dressed(state.m[i])
				trails[i].clear()
				hurt_was[i]=[]
				for k in 6: hurt_was[i].append(int(state.m[i].hurt[k]))
			cancel_actions()
			blows_was=0
			his_was=Vector3.ZERO
			view_yaw=0.
			follow(1.)
			hud.banners=[]
			hud.dawn=0.
			hud.me_told=[-1,"",0.]
			hud.him_told=[-1,"",0.]
			hud.hits=[]
			hud.said[2]=0.
			hud.say("Bout %d" % int(e[3]),hud.INK,true)
			# A parry held all the while he has at once.
			if not demo and (key(KEY_SHIFT)>0. or Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT)): ward(true,false)

# Where a man can be hurt (Core: Where), and what it does to him: hurt, and badly hurt.
const PLACES=["your brow","your sword arm","your left arm","your chest","your belly","your leg"]
const HIS_PLACES=["his brow","his sword arm","his left arm","his chest","his belly","his leg"]
const EFFECTS=[
	["Blood in his eye: he sees that side badly","His head, badly: he sways","His head: he is dizzy. Once more there is his death"],
	["His sword arm: he strikes slower","His sword arm, badly: his guard sinks","His sword arm hardly serves him: no strength in it"],
	["His left arm: he shoves and throws weakly","His left arm hangs","His left arm is no use to him"],
	["His chest: he is short of breath","His chest, badly: he is bent over it","His chest: he hardly gets his breath. Once more there is his death"],
	["His belly is hurt","His belly, badly: he is bent over it","His belly: he can hardly stand up straight. Once more there is his death"],
	["His leg: he limps","His leg, badly: he drags it","His leg gives way: he goes down on his knee"]]
const MY_EFFECTS=[
	["Blood in your eye","Your head, badly: you sway","Your head: you are dizzy. Once more there is your death"],
	["Your sword arm: you strike slower","Your sword arm, badly: your guard sinks","Your sword arm hardly serves you: no strength in it"],
	["Your left arm: you shove and throw weakly","Your left arm hangs","Your left arm is no use to you"],
	["Your chest: you are short of breath","Your chest, badly: you are bent over it","Your chest: you hardly get your breath. Once more there is your death"],
	["Your belly is hurt","Your belly, badly: you are bent over it","Your belly: you can hardly stand up straight. Once more there is your death"],
	["Your leg: you limp","Your leg, badly: you drag it","Your leg gives way: you go down on your knee"]]
var hurt_was=[[0,0,0,0,0,0],[0,0,0,0,0,0]]
func tell_hurt(who):
	var now=state.m[who].hurt
	var words=""
	for k in 6:
		if int(now[k])>hurt_was[who][k]:
			words=(MY_EFFECTS if who==0 else EFFECTS)[k][int(now[k])-1]
			hud.told_hurt(who,k,words)
		hurt_was[who][k]=int(now[k])
	return words

# What no gentleman does: shove, kick, dust, hilt, his sword torn from his hand, his fallen sword kicked away.
const FOULS=["","shove","kick","dust","hilt","sword torn away","sword kicked away"]
var staggered_from=Vector3.ZERO
var staggers=[-1,0.]     # Who is sent back just now, and for how long still, s: his feet scrape up the dust.
func fouled(who,which,met,at):
	var mine=who==0
	var way=(men[1-who].bone(2).origin-men[who].bone(2).origin).normalized()
	match which:
		1:
			sound.foot(.7)
			sound.hit(false,.75 if met else .1)
			if met:
				strike_eye(way,1.3 if mine else 3.2)
				dust.beat_out(at,way,.8)
				staggers=[1-who,.42]
		2:
			sound.foot(1. if met else .5)
			if met:
				sound.hit(false,1.2)
				strike_eye(way,1.6 if mine else 3.6)
				dust.beat_out(men[1-who].bone(0).origin-way*.15,way,1.4)
				staggers=[1-who,.30]
		3:
			dust.throw_at(at,men[1-who].bone(4).origin)
			sound.tone(1,.5,1.7)
		4:
			sound.hit(false,1. if met else .1)
			if met:
				strike_eye((men[1-who].bone(2).origin-men[who].bone(2).origin).normalized(),1. if mine else 2.8)
		6: sound.clash(weapon_of(1-who),weapon_of(1-who),.8)
	var said=[["Missed him","He misses"],["You shove him back","He shoves you"],["You kick the breath out of him","He kicks the breath out of you"],["Dust in his eyes","Dust in your eyes"],["Your hilt in his face","His hilt in your face"],["You tear the sword from his hand","He tears your sword from your hand: hold G"],["You kick his sword away","He kicks your sword away"]]
	hud.word(said[which if met else 0][0 if mine else 1],hud.INK if not met else hud.GOLD if mine else hud.RED)

# How he has fought, in a line, for the end.
func conduct_of(who):
	var m=state.m[who]
	var did=[]
	for k in range(1,FOULS.size()):
		var n=int(m.fouled[k])
		if n>0: did.append(FOULS[k] if n==1 else "%s x%d" % [FOULS[k],n])
	if int(m.unarmed_hits)>0: did.append("struck an unarmed man")
	return ", ".join(did)

# And the parry he has just made.
func parry_of(who):
	var name=shapes.schools[weapon_of(who)].parries[int(state.m[who].cut)]
	return name if name!="" else "Parried"

func weapon_of(i):
	return int(setup.his if i else setup.mine)

# The eye is knocked that way (world), so hard.
func strike_eye(way,hard):
	if demo: return
	knock_v+=(way+Vector3.DOWN*.25)*hard*.55

# What an attack of his weapon is called: 0..5 by Cut, 6 a thrust, 7 a lunge.
func called(who,which):
	return shapes.schools[weapon_of(who)].lines[which]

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
			# (Gently, but the quicker the farther he gets: he is not to go out of the picture.)
			var fast=1.+3.*clampf((absf(off)-most)/.30,0.,1.)
			view_yaw=wrapf(view_yaw+clampf(off-signf(off)*most*.4,-fast*dt,fast*dt),-PI,PI)
		var ahead=Vector3(-sin(view_yaw),0,-cos(view_yaw))
		var right=Vector3(cos(view_yaw),0,-sin(view_yaw))
		match v:
			10,11:
				# For drawing by: close to him, from his right side, or from where the other man stands.
				var out=Vector3(-sin(state.m[0].faces),0,-cos(state.m[0].faces))
				var beside=Vector3(-out.z,0,out.x)
				at=Vector3(a.x,1.05,a.z)+out*(.45 if v==10 else 0.)
				want=at+(beside*3.1 if v==10 else out*3.0+beside*.5)+Vector3.UP*.12
			14:
				# From near by, on the part of the other man that is asked for.
				var part=men[1].bone(qa.close_up).origin
				var out=Vector3(-sin(state.m[1].faces),0,-cos(state.m[1].faces))
				at=part+Vector3.DOWN*(.10 if qa.close_up<2 else 0.)
				want=part+out*.72+Vector3(out.z,0,-out.x)*(-.30 if qa.close_up in [21,6] else .28)+Vector3.UP*.14
			17:
				# Straight into the other man's last wound, from a foot away.
				var w=state.m[1].wounds[-1]
				at=vec(w,7)
				want=at-vec(w,10)*.34+Vector3.UP*.05
			15,16:
				# From near by, on the player's own chest, from before him and from his left.
				at=men[0].bone(2).origin+Vector3.UP*.02
				var out=Vector3(-sin(state.m[0].faces),0,-cos(state.m[0].faces))
				want=at+(out if v==15 else (out*.5+Vector3(out.z,0,-out.x)).normalized())*.62+Vector3.UP*.06
			12,13:
				# Both of them, from either side: for drawing by.
				var line=(b-a)
				line.y=0
				var aside=line.normalized().cross(Vector3.UP)*(1. if v==12 else -1.)
				at=Vector3(mid.x,1.08,mid.z)
				want=at+aside*2.6+Vector3.UP*.18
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
				# From over his sword arm, and high: so he does not stand before his own sword, nor before the other man.
				var steep=clampf(1.-a.distance_to(b)/2.6,0.,.6)
				var beside_=right*(1.35+.25*steep)
				var behind_=a-ahead*(1.55-.5*steep)+Vector3.UP*(1.95+.45*steep)
				# (With the wall on that side there is no room for the eye: then from over the other shoulder.)
				var out_=func(q): return maxf(maxf(absf(q.x),absf(q.z))-5.6,0.)
				if out_.call(behind_+beside_*over_)>.45 and out_.call(behind_-beside_*over_)<.10: over_=-over_
				want=behind_+beside_*over_
				at=mid+ahead*.20+Vector3(0,.12,0)
		men[0].hide_head(v==1)
	if dt>=1.: quick=1.
	eye=eye.lerp(want,quick)
	look=look.lerp(at,quick)
	# Not through the walls.
	eye.x=clampf(eye.x,-5.6,5.6)
	eye.z=clampf(eye.z,-5.6,5.6)
	camera.global_position=eye
	knock_v+=(knock*-420.-knock_v*26.)*minf(dt,.02)
	knock+=knock_v*minf(dt,.02)
	knock=knock.limit_length(.10)
	closer=maxf(closer-dt*3.2,0.)
	if eye.distance_to(look)>.05:
		camera.look_at(look,Vector3.UP)
		if v<4:
			camera.global_position+=knock*.6
			camera.rotate_object_local(Vector3.FORWARD,camera.global_basis.x.dot(knock)*.35)
	camera.fov=(74. if v==1 and mode!="menu" else 58.)-(2.6*sin(closer*PI) if v!=2 and mode!="menu" else 0.)
