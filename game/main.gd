extends Node3D
const InputAdapter=preload("res://input.gd")
const View=preload("res://view/stage.gd")
const Interface=preload("res://ui/interface.gd")
const Lesson=preload("res://training/lessons.gd")
const Sound=preload("res://view/sound.gd")
var adapter=InputAdapter.new()
var core
var stage=View.new()
var ui=Interface.new()
var sounds=Sound.new()
var lesson=Lesson.new()
var state
var page="home"
var kind="official"
var previous="home"
var return_to="home"
var skill=2
var slot=0
var cam=1
var distance=3.25
var partner=5
var progress=0
var armour=false
var style=false
var weapon=0
var rival=0
var contrast=false
var inspect=true
var rebind=0
var hud=true
var slow=false
var frozen=false
var elapsed=0.
var playing=false
var replay_rate=.25
var scrubbing=false
var orbiting=false
var saved=false
var replay=preload("res://replay.gd").new()
var playback={}
var replay_error=""
var has_replay=false
var game_seed=341
var rng=RandomNumberGenerator.new()
var active=false
var test=null
var reset_token=0
var forecast=null
var reach=null

func _exit_tree():
	if replay.worker:
		replay.finish()

func prefs(write):
	if test:
		return
	var config=ConfigFile.new()
	if not write:
		if config.load("user://misura.cfg")!=OK:
			return
	if write:
		for pair in links():
			for name_ in pair[1]:
				config.set_value("v1",name_,pair[0].get(name_))
		config.save("user://misura.cfg")
	else:
		restore(config)

func links():
	return [[self,["skill","slot","cam","progress","contrast","weapon","rival"]],[adapter,["codes","sensitivity","flip","scheme","travel"]],[sounds,["volume"]],[stage,["blood","reduced"]]]

# Settings from a saved profile. A profile from before the point in your hand
# has only the old on and off switch for the deliberate scheme. The user asked
# for the new scheme, so such a profile moves to it, once: the next save
# records the choice, and from then on it is kept.
func restore(config):
	for pair in links():
		for name_ in pair[1]:
			pair[0].set(name_,config.get_value("v1",name_,pair[0].get(name_)))
	if not config.has_section_key("v1","scheme"):
		adapter.scheme=adapter.POINT
	adapter.scheme=clampi(int(adapter.scheme),adapter.CLASSIC,adapter.POINT)
	adapter.travel=clampf(float(adapter.travel),.6,1.6)

func _ready():
	Input.use_accumulated_input=false
	rng.randomize()
	core=ClassDB.instantiate("MisuraCore")
	add_child(stage)
	add_child(sounds)
	var layer=CanvasLayer.new()
	add_child(layer)
	ui.app=self
	layer.add_child(ui)
	if "--qa" not in OS.get_cmdline_user_args():
		prefs(false)
		adapter.upgrade()
	else:
		# The scripted checks send raw commands, as the classic scheme does.
		adapter.scheme=adapter.CLASSIC
	# A profile from another version can name a weapon this one does not offer.
	weapon=clampi(weapon,0,ui.WEAPON.size()-1)
	rival=clampi(rival,0,ui.WEAPON.size()-1)
	go_home()
	active=true
	if "--qa" in OS.get_cmdline_user_args():
		test=load("res://training/verification.gd").new()
		add_child(test)
		test.begin(self)

func send(msg):
	var reply=JSON.parse_string(core.call("run",msg))
	# Floor tiles come only once, so take them from every reply.
	if reply is Dictionary and reply.has("blood"):
		stage.spill.receive(reply.blood)
	return reply

func swap_page(dest):
	page=dest
	elapsed=0
	adapter.choose(kind=="tutorial")
	adapter.flush()
	if not test:
		Input.mouse_mode=Input.MOUSE_MODE_CAPTURED if page=="live" else Input.MOUSE_MODE_VISIBLE
	if page!="live":
		sounds.hush()
	ui.hovered=Vector2(-1,-1)
	ui.queue_redraw()

func go_home():
	playback.clear()
	replay_error=""
	has_replay=replay.has_save()
	stage.injuries.clear_all()
	state=send("N 0 0 5.85 1 1 117 0 0 0")
	stage.view(state,7,0)
	swap_page("home")

func view_slot():
	return playback.get("slot",slot)

func rate_label():
	return "Normal speed" if slow else "Slow motion"

func start(which,trial=0,demo=false,keep_seed=false):
	kind=which
	slow=false
	adapter.slot=slot
	if not keep_seed:
		game_seed=rng.randi_range(111,9999999)
	var level=skill
	var gap=5.85
	var scenario=0
	if which=="practice":
		level=partner
		gap=distance
	elif which=="tutorial":
		lesson.init(lesson.lesson,trial,demo)
		gap=lesson.gap()
		level=lesson.guide()
	stage.injuries.clear_all()
	sounds.seen=0
	sounds.last_impact=0
	sounds.last_touch=0
	sounds.last_opening=-1
	state=send("N %d %d %.3f %d %d %d %d %d %d %d" % [0 if slot==0 else level,level if slot==0 else 0,gap,1,1,game_seed,scenario,int(armour and which!="tutorial"),int(style and which!="tutorial"),0 if which=="tutorial" else (weapon<<slot|rival<<(1-slot))])
	hud=true
	frozen=false
	saved=false
	replay_error=""
	reset_token+=1
	swap_page("live")
	show_world()

func show_world():
	stage.view(state,6 if page=="review" else cam,view_slot(),(kind=="tutorial" or (kind=="practice" and inspect)) and hud and page=="live")
	# Ask where the planned stroke would go, from the same pose code the arm uses.
	forecast=null
	reach=null
	if page=="live" and adapter.planning and hud and state.finish<0 and not state.p[slot].limp and state.p[slot].ready_hand:
		var a=adapter.strike
		var ends=a.ends() if a.stroke()!=Vector2.ZERO else [a.marker(),a.marker()]
		forecast=send("P %d %.6f %.6f %.6f %.6f %.3f" % [slot,ends[0].x,ends[0].y,ends[1].x,ends[1].y,.045 if a.stroke()!=Vector2.ZERO else .30])
		if a.point:
			# The point swept across the reach in which the feet stay put.
			reach=send("P %d %.6f %.6f %.6f %.6f 0" % [slot,-a.TURN_FROM,ends[0].y,a.TURN_FROM,ends[0].y])
	ui.queue_redraw()

func open_review():
	return_to=page
	replay_error=""
	playing=not playback.is_empty()
	replay_rate=1.0 if playing else .25
	scrubbing=false
	orbiting=false
	stage.radius=clampf(2.01+(stage.geom.vec(state.p[0].pos)-stage.geom.vec(state.p[1].pos)).length()*.61,3.,7.7)
	stage.orbit=-.47
	stage.focus=0
	swap_page("review")
	seek(0 if playing else state.end)

func seek(tick):
	state=send("S %d" % clampi(int(tick),0,int(state.end)))
	show_world()

func jump_contact(direction):
	playing=false
	elapsed=0.
	var dest=0 if direction<0 else state.end
	for e in state.events:
		if direction<0 and e<state.t:
			dest=e
		if direction>0 and e>state.t:
			dest=e
			break
	seek(dest)

func trace():
	if not playback.is_empty() or saved:
		return
	replay_error=replay.save(core,slot,int(state.end))
	saved=replay_error.is_empty()

func watch():
	replay_error=""
	if not replay.begin(not has_replay):
		replay_error="Could not start the replay."

func finish_watch():
	var result=replay.finish()
	if result.has("error"):
		replay_error=result.error
		has_replay=false
		ui.queue_redraw()
		return
	playback=result
	core=playback.core
	stage.injuries.clear_all()
	state=send("S 0")
	open_review()

func back():
	match page:
		"review":
			playing=false
			if not playback.is_empty():
				go_home()
				return
			state=send("S %d" % state.end)
			swap_page(return_to)
			show_world()
		"options":
			rebind=0
			swap_page(previous)
			if previous=="pause" or previous=="result":
				show_world()
		"live": swap_page("pause")
		"pause": swap_page("live")
		"home": pass
		_: go_home()

func change_lesson(d):
	var next=lesson.lesson+d
	if next<0 or next>7:
		go_home()
		swap_page("lessons")
		return
	lesson.lesson=next
	start("tutorial",0,true)

func click(k):
	if k.begins_with("key"):
		rebind=int(k.trim_prefix("key"))
	elif k.begins_with("trial"):
		lesson.lesson=int(k.trim_prefix("trial"))
		start("tutorial",0,true)
	match k:
		"official":
			start("official")
		"setup","practice":
			swap_page(k)
		"options":
			previous=page
			swap_page("options")
		"learn": swap_page("lessons")
		"back": back()
		"home": go_home()
		"quit": get_tree().quit()
		"begin": start("official")
		"train": start("practice")
		"again": start(kind,0,kind=="tutorial")
		"skill": skill=skill%3+1
		"camera": cam=(cam+1)%6
		"side": slot=1-slot
		"partner": partner=(partner+1)%7
		"distance": distance=distance+.5 if distance<6.25 else 1.75
		"markers": inspect=not inspect
		"armour": armour=not armour
		"style": style=not style
		"weapon": weapon=(weapon+1)%ui.WEAPON.size()
		"rival": rival=(rival+1)%ui.WEAPON.size()
		"resume": swap_page("live")
		"review": open_review()
		"watch": watch()
		"prev": jump_contact(-1)
		"next": jump_contact(1)
		"minus","plus":
			playing=false
			elapsed=0.
			seek(state.t+(-1 if k=="minus" else 1))
		"play":
			if state.t>=state.end: seek(0)
			playing=not playing
		"speed": replay_rate=replay_rate*2 if replay_rate<2 else .125
		"focus":
			stage.focus=(stage.focus+1)%3
			stage.radius=3.7 if stage.focus==0 else 1.12
			show_world()
		"take":
			if kind=="official" or not playback.is_empty():
				return
			saved=false
			state=send("B %d" % state.t)
			playing=false
			frozen=false
			if kind=="tutorial":
				lesson.init(lesson.lesson,mini(lesson.phase,lesson.COUNTS[lesson.lesson]-1),false)
				lesson.rebase(state,slot)
			swap_page("live")
			show_world()
		"save": trace()
		"sens": adapter.sensitivity=adapter.sensitivity+.25 if adapter.sensitivity<2.5 else .25
		"flip": adapter.flip=not adapter.flip
		"scheme": adapter.scheme=(adapter.scheme+1)%3
		"travel": adapter.travel=roundf(adapter.travel*10.+2.)/10. if adapter.travel<1.55 else .6
		"audio": sounds.volume=roundf(sounds.volume*4+1)/4 if sounds.volume<1 else 0.
		"blood": stage.blood=(stage.blood+1)%3
		"contrast": contrast=not contrast
		"reduced": stage.reduced=not stage.reduced
		"defaults":
			adapter=InputAdapter.new()
			adapter.slot=slot
			sounds.volume=.63
			stage.blood=0
			contrast=false
			stage.reduced=false
	if page in ["options","setup","practice","pause"]:
		prefs(true)
	ui.queue_redraw()

func live_action(a):
	var training=kind!="official"
	match a:
		9:
			cam=(cam+1)%6
			adapter.flush()
			show_world()
		10:
			if training:
				start(kind,mini(lesson.phase,lesson.COUNTS[lesson.lesson]-1) if kind=="tutorial" else 0,false,true)
		11:
			if training:
				if frozen:
					frozen=false
				else:
					slow=not slow
		12:
			if training:
				frozen=true
				advance(1)
		13: open_review()
		14: hud=not hud
		15: swap_page("pause")
		16:
			if training:
				inspect=not inspect
				show_world()
		17:
			if training:
				slot=1-slot
				start(kind,0,false,true)
		18:
			if training:
				saved=false
				var dest=maxi(0,int(state.t)-360)
				state=send("B %d" % dest)
				if kind=="tutorial":
					lesson.init(lesson.lesson,mini(lesson.phase,lesson.COUNTS[lesson.lesson]-1),false)
					lesson.rebase(state,slot)
				adapter.flush()
				show_world()
		19,20:
			if kind=="tutorial":
				change_lesson(1 if a==19 else -1)

func _input(e):
	if not active or test or replay.worker:
		return
	if e is InputEventKey and e.echo:
		return
	if e is InputEventKey or e is InputEventMouseButton:
		if not e.pressed:
			adapter.released(e)
		if page=="options" and rebind and e.pressed:
			var k=adapter.code(e)
			if k!=0 and k not in [-4,-5]:
				var old=adapter.codes.find(k)
				if old>0:
					adapter.codes[old]=adapter.codes[rebind]
				adapter.codes[rebind]=k
				rebind=0
				prefs(true)
				ui.queue_redraw()
			return
	if page=="live":
		var action=adapter.action(e)
		if kind=="tutorial" and lesson.done and e is InputEventKey and e.pressed and e.keycode==KEY_ENTER:
			change_lesson(1)
			return
		if kind=="tutorial" and lesson.demo and (action<=8 or action>=adapter.LEAN):
			return
		if kind=="practice" and e is InputEventKey and e.pressed and e.keycode==KEY_G and action<0:
			adapter.release_body(slot if e.shift_pressed else 1-slot)
			return
		var cmd=adapter.ingest(e)
		if cmd>=9:
			live_action(cmd)
		return
	if e is InputEventKey and e.pressed:
		if adapter.action(e)==15 or e.keycode==KEY_ESCAPE:
			back()
		elif e.keycode==KEY_ENTER and page=="home":
			click("official")
		elif page=="review":
			if e.keycode==KEY_SPACE: click("play")
			if e.keycode==KEY_LEFT: click("minus")
			if e.keycode==KEY_RIGHT: click("plus")
		return
	if e is InputEventMouseMotion:
		ui.get_button(e.position)
		if page=="review":
			if orbiting:
				stage.orbit-=e.relative.x*.006
				stage.elevation=clampf(stage.elevation+e.relative.y*.004,-.08,1.35)
				show_world()
			elif scrubbing:
				scrub(e.position.x)
		ui.queue_redraw()
	if e is InputEventMouseButton:
		if page=="review" and e.pressed and e.button_index in [4,5]:
			stage.radius=clampf(stage.radius*(.91 if e.button_index==4 else 1.1),.38,7.35)
			show_world()
			return
		if e.button_index!=MOUSE_BUTTON_LEFT:
			return
		if not e.pressed:
			scrubbing=false
			orbiting=false
			return
		var hit=ui.get_button(e.position)
		if hit!="":
			click(hit)
		elif page=="review":
			if ui.scrub.has_point(e.position/ui.factor):
				scrubbing=true
				scrub(e.position.x)
			else:
				orbiting=true

func scrub(x):
	playing=false
	seek(roundi((x/ui.factor-ui.scrub.position.x)/ui.scrub.size.x*state.end))

func _notification(what):
	if what==NOTIFICATION_APPLICATION_FOCUS_OUT and active and page=="live" and not test:
		swap_page("pause")
		adapter.needs_release.clear()

func advance(n):
	saved=false
	var old=state
	if kind=="tutorial" and lesson.demo:
		lesson.demonstration(state.t+n,adapter)
	if adapter.planning:
		adapter.strike.observe(state.p[slot],state.t)
	state=send(adapter.pack(n))
	if kind=="tutorial":
		if lesson.demo and state.t>=lesson.DEMO_TICKS:
			start(kind,0,false,true)
			return
		lesson.observe(state,old,slot)
		if lesson.state_changed:
			lesson.state_changed=false
			if lesson.done:
				progress|=1<<lesson.lesson
				if not test: prefs(true)
			elif lesson.lesson==4 and lesson.phase==3:
				start(kind,lesson.phase,false,true)
				return
	sounds.update(state)
	show_world()
	if state.finish>=0 and state.t-state.finish>=840 and kind!="tutorial":
		swap_page("result")

func _process(delta):
	if replay.worker:
		if not replay.worker.is_alive():
			finish_watch()
		return
	if not active or test:
		return
	if page=="review" and playing:
		elapsed+=delta*240*replay_rate
		var steps=int(elapsed)
		elapsed-=steps
		if steps>0:
			seek(state.t+steps)
			if state.t>=state.end:
				playing=false
				ui.queue_redraw()
	elif page=="live" and not frozen:
		if kind=="tutorial" and ((lesson.done and state.finish<0) or (state.finish>=0 and state.t-state.finish>=840)):
			adapter.queue.clear()
			return
		var rate=lesson.pace() if kind=="tutorial" else 1.
		if slow and kind!="official":
			rate=minf(rate,.25)
		elapsed+=minf(delta,.25)*240*rate
		var n=int(elapsed)
		elapsed-=n
		if n>0:
			advance(n)
