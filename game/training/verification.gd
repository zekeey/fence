extends Node
# Only constructed by the explicit --qa launch flag.
var app
var out
var kind
var tick_capture=0
func begin(root):
	app=root
	out=OS.get_environment("SHOT")
	kind=OS.get_environment("CASE")
	call_deferred("run")

func shot(id):
	if kind in ["duel-frames","wound-frames","blood-frames","injuries","pull","pull-frames"]:
		# A background window may never send frame_post_draw. Capture the
		# requested simulation tick even when the window is covered.
		await get_tree().process_frame
		RenderingServer.force_draw(false)
	else:
		await RenderingServer.frame_post_draw
	var err=get_viewport().get_texture().get_image().save_png(out+"/"+id+".png")
	print("capture ",id," tick ",app.state.t," result ",err)
	if err!=OK:
		get_tree().quit(1)

func run():
	app.sounds.muted=true
	if kind in ["replay-save","replay-open"]:
		await check_replay()
		return
	if kind in ["pull","pull-frames"]:
		await check_pull()
		return
	if kind=="injuries":
		await check_injuries()
		return
	if kind in ["duel-frames","wound-frames","blood-frames"]:
		var trace=FileAccess.get_file_as_string("res://training/exchange.misura")
		if OS.get_environment("TRACE")!="":
			trace=FileAccess.get_file_as_string(OS.get_environment("TRACE"))
		var meta=app.send("L"+trace)
		if not meta.has("duration"):
			return fail_replay("Bundled duel")
		app.swap_page("live")
		app.kind="official"
		app.playback={"slot":0,"example":true}
		app.cam=1
		app.hud=true
		app.stage.blood=1
		var ticks=range(2120,2360) if kind=="wound-frames" else range(0,int(meta.duration),10)
		if kind=="blood-frames":
			# Chosen ticks and camera, for looking at the blood.
			ticks=Array(OS.get_environment("TICKS").split(",")).map(func(x): return int(x))
			app.cam=int(OS.get_environment("CAM")) if OS.get_environment("CAM")!="" else 1
			app.stage.blood=0
			app.hud=OS.get_environment("HUD")!="0"
			# The free camera, for a close look: focus 2 is the latest wound.
			for k in ["orbit","elevation","radius"]:
				if OS.get_environment(k.to_upper())!="":
					app.stage.set(k,float(OS.get_environment(k.to_upper())))
			if OS.get_environment("FOCUS")!="":
				app.stage.focus=int(OS.get_environment("FOCUS"))
			if OS.get_environment("SLOT")!="":
				app.playback.slot=int(OS.get_environment("SLOT"))
		for n in ticks.size():
			app.state=app.send("S %d" % ticks[n])
			# For looking only: pretend a gash of the given kind across the
			# trunk of the fighter in SLOT, to see what it shows.
			if kind=="blood-frames" and OS.get_environment("GASH")!="":
				var who=int(OS.get_environment("SLOT")) if OS.get_environment("SLOT")!="" else 0
				var p=app.state.p[who]
				var pelvis=app.stage.geom.vec(p.rig[0])
				var top=pelvis.direction_to(app.stage.geom.vec(p.rig[1]))
				var front=top.cross(app.stage.geom.vec(p.rig[2])-app.stage.geom.vec(p.rig[8])).normalized()
				var high=[.12,.25,.37][int(OS.get_environment("GASH"))]
				var at=pelvis+top*high+front*.13
				p.gashes=[{"at":[at.x,at.y,at.z],"n":[front.x,front.y,front.z],"along":[top.x,top.y,top.z],"length":.22,"kind":int(OS.get_environment("GASH")),"t":ticks[n]-120}]
			app.show_world()
			await shot("motion%04d" % n if kind!="blood-frames" else "blood%d-%d" % [app.cam,ticks[n]])
		get_tree().quit()
		return
	if kind=="figures":
		await shot("title")
		app.click("practice")
		app.click("train")
		app.cam=1
		app.advance(1)
		await shot("side")
		app.advance(212)
		await shot("contact")
		app.adapter.release_body(1)
		app.advance(151)
		await shot("fall")
		app.advance(214)
		await shot("floor")
		app.adapter.release_body(1)
		app.advance(226)
		await shot("rising")
		app.advance(222)
		app.advance(222)
		await shot("stood")
		app.cam=0
		app.show_world()
		await shot("shoulder")
		get_tree().quit()
		return
	if kind=="hands":
		check_hands()
		return
	if kind=="ground":
		check_ground()
		return
	if kind=="smoke":
		assert(app.state.t==0)
		app.click("official")
		app.adapter.send(1)
		app.advance(132)
		app.live_action(15)
		app.click("review")
		app.seek(84)
		assert(app.state.t==84)
		app.click("back")
		app.click("resume")
		app.click("home")
		app.click("practice")
		app.click("train")
		app.advance(200)
		app.open_review()
		app.seek(72)
		app.click("take")
		assert(app.state.t==72)
		app.advance(19)
		print("PASS run, pause, review, practice branch ",app.state.t)
		get_tree().quit()
		return
	if kind=="clip" or kind=="end":
		await clip()
		get_tree().quit()
		return
	await shot("title")
	for key in ["options","setup","practice","learn"]:
		app.click(key)
		await shot(key)
		app.click("home")
	app.click("trial0")
	app.advance(41)
	await shot("tutorial")
	app.start("official")
	app.advance(15)
	await shot("opening")
	app.kind="practice"
	app.partner=5
	app.distance=2.68
	app.cam=1
	app.start("practice")
	app.adapter.send(1)
	app.advance(64)
	app.adapter.send(1,0.)
	app.advance(25)
	await shot("practice-play")
	app.live_action(15)
	await shot("pause")
	app.open_review()
	await shot("review")
	app.kind="official"
	app.cam=1
	app.swap_page("live")
	app.state=app.send("N 2 2 5.85 3 0 1000 0 0 0")
	for i in 99:
		app.state=app.send("A 210 0")
		if app.state.marks and app.state.marks.size()==1:
			app.show_world()
			await shot("first-hit")
			app.cam=6
			app.stage.focus=2
			app.stage.radius=1.19
			app.show_world()
			await shot("close")
			app.cam=1
			break
	for i in 99:
		app.state=app.send("A 180 0")
		if app.state.finish>0:
			app.show_world()
			app.swap_page("result")
			await shot("results")
			break
	get_tree().quit()

func clip():
	var file=FileAccess.open(OS.get_environment("TRACE"),FileAccess.READ)
	if not file:
		push_error("Missing trace")
		return
	var header=file.get_line().split(" ",false)
	var ticks=int(header[4])
	var events={}
	while not file.eof_reached():
		var fields=file.get_line().split(" ",false)
		if fields.size()!=8:
			continue
		var t=int(fields[0])
		if not events.has(t):
			events[t]=[]
		events[t].append("%s %s %s %s %s %s" % [fields[1],fields[3],fields[4],fields[5],fields[6],fields[7]])
	app.state=app.send("N 0 0 %s %s %s %s %s %s %s" % [header[5],header[8],header[9],header[3],header[10],header[11],header[12]])
	app.cam=1
	app.kind="official"
	app.swap_page("live")
	var last_tick=0
	var index=0
	app.hud=kind=="end"
	while last_tick<ticks:
		var next=mini(ticks,last_tick+10)
		var cmds=[]
		for t in range(last_tick+1,next+1):
			if events.has(t):
				for e in events[t]:
					cmds.append(str(t-last_tick-1)+" "+e)
		app.state=app.send("A %d %d " % [next-last_tick,cmds.size()]+" ".join(cmds))
		app.show_world()
		if kind=="end" and next>430:
			app.swap_page("result")
		await shot("frame%04d"%index)
		index+=1
		last_tick=next
	print("TRACE RESULT ",app.state.winner," reason ",app.state.reason," marks ",app.state.marks)
	if kind=="end":
		app.open_review()
		app.stage.radius=3.25
		app.stage.orbit=-.31
		for k in 47:
			app.seek(100+roundi(k*2.5))
			await shot("frame%04d"%index)
			index+=1

func wait_for_replay():
	app.click("watch")
	while app.replay.worker:
		await get_tree().process_frame
	await get_tree().process_frame

func fail_replay(message):
	printerr("FAIL ",message," ",app.replay_error)
	get_tree().quit(1)

# Two independent launches, using an isolated QA file and no player preferences.
func check_replay():
	app.replay.path="user://misura-test-only.misura"
	var file_path=ProjectSettings.globalize_path(app.replay.path)
	if kind=="replay-save":
		if app.replay.has_save():
			DirAccess.remove_absolute(file_path)
		app.go_home()
		await get_tree().process_frame
		if not app.ui.buttons.has("watch") or app.ui.get_button(app.ui.buttons.watch.get_center()*app.ui.factor)!="watch":
			return fail_replay("Title replay button")
		await wait_for_replay()
		if app.page!="review" or not app.playing or not app.playback.get("example",false):
			return fail_replay("Example playback")
		app.click("next")
		if app.playing or app.state.t<=0 or app.state.bind<=0:
			return fail_replay("Pause at contact")
		app.seek(app.state.end)
		if app.state.marks.size()<2 or app.state.finish<0 or app.state.winner<0:
			return fail_replay("Bundled duel")
		var loser=app.state.p[1-int(app.state.winner)]
		if not loser.limp or loser.attached or loser.rig[1][1]>.55:
			return fail_replay("Final physical pose")
		var initial=app.state.marks[0].t
		app.seek(initial+5)
		if app.state.marks.is_empty() or app.state.finish>=0 or app.state.pause:
			return fail_replay("Early round break")
		app.click("back")
		if app.page!="home":
			return fail_replay("Exit example")
		app.slot=1
		app.skill=2
		app.game_seed=1731
		app.start("official",0,false,true)
		app.adapter.send(1)
		app.advance(120)
		app.adapter.send(1,0.)
		for i in 4:
			app.advance(120)
		app.open_review()
		app.seek(120)
		app.click("save")
		if not app.saved or not app.replay.has_save():
			return fail_replay("Save from an earlier frame")
		# A new save must replace the previous file, including its checksum.
		app.back()
		app.advance(48)
		if app.saved:
			return fail_replay("Stale saved indicator")
		app.open_review()
		app.click("save")
		if not app.saved:
			return fail_replay("Replace replay")
		print("PASS example, first contact, ongoing duel, final fall, save and replace ",app.state.end)
	else:
		app.go_home()
		if not app.has_replay:
			return fail_replay("File missing on restart")
		await wait_for_replay()
		if app.page!="review" or not app.playing or app.state.t!=0 or app.state.end!=648:
			return fail_replay("Reopen after restart")
		if not app.playback.continuous or app.view_slot()!=1:
			return fail_replay("Restore recorded rules and slot")
		if app.ui.buttons.has("take") or app.ui.buttons.has("save"):
			return fail_replay("Saved playback must be read-only")
		app.click("plus")
		if app.playing or app.state.t!=1:
			return fail_replay("Single step while playing")
		app.seek(600)
		var snapshot=JSON.stringify(app.state)
		app.seek(48)
		app.seek(600)
		if JSON.stringify(app.state)!=snapshot:
			return fail_replay("Saved game reverse seek")
		app.back()
		if app.page!="home" or app.slot!=0:
			return fail_replay("Replay changed preferences")
		var file=FileAccess.open(file_path,FileAccess.READ_WRITE)
		file.seek_end(-6)
		file.store_string("zz")
		file.close()
		await wait_for_replay()
		if app.page!="home" or not app.replay_error or app.has_replay:
			return fail_replay("Corrupt file handling")
		DirAccess.remove_absolute(file_path)
		await wait_for_replay()
		if app.page!="review" or not app.playback.get("example",false):
			return fail_replay("Sample fallback")
		app.back()
		app.click("official")
		app.advance(8)
		if app.state.t!=8:
			return fail_replay("New game after playback")
		print("PASS restart, timeline, rules, read-only replay, preferences and damaged save")
	get_tree().quit()

# Check the exported meshes, dynamic floor support and replayable motor switch.
func check_ground():
	var floor_mesh=app.stage.court.floor_mesh
	var paving=(floor_mesh.global_transform*floor_mesh.get_aabb()).end.y
	var samples=0
	for slot in 2:
		app.slot=slot
		app.partner=0
		app.distance=4.25
		app.start("practice",0,false,true)
		app.advance(90)
		app.adapter.release_body(1-slot)
		var low=INF
		for frame in 160:
			if frame==48:
				app.adapter.release_body(1-slot)
			app.advance(8)
			var actor=app.stage.fighters[1-slot]
			var body=app.state.p[1-slot]
			low=minf(low,actor.chest.position.y)
			if actor.root.position.distance_to(actor.g.vec(body.rig[0]))>.0001 or actor.head.position.distance_to(actor.g.vec(body.rig[14]))>.0001:
				return fail_replay("Detached rendered link")
			for pair in actor.sockets:
				var sphere=pair[0]
				var bottom=(sphere.global_transform*sphere.get_aabb()).position.y
				if bottom<paving-.0001:
					return fail_replay("Ground penetration")
			samples+=1
		if low>.48 or app.state.p[1-slot].down or app.state.p[1-slot].rig[1][1]<1.18:
			return fail_replay("Drop and recovery")
		app.open_review()
		app.seek(366)
		var fallen=JSON.stringify(app.state)
		app.seek(80)
		app.seek(366)
		if fallen!=JSON.stringify(app.state) or not app.state.p[1-slot].limp:
			return fail_replay("Rewind in free motion")
		app.back()
	print("PASS both slots, ",samples," articulated poses, floor, collapse, standing and rewind")
	get_tree().quit()

# Replay the actual crossing and falls through the presentation code. Check
# each player's hands in shoulder, side and both first-person cameras.
func check_hands():
	var trace=FileAccess.get_file_as_string("res://training/exchange.misura")
	var meta=app.send("L"+trace)
	if not meta.has("duration"):
		return fail_replay("Could not load the example")
	var samples=0
	var moving=[false,false]
	var recovering=[false,false]
	var crossing=false
	var worst=0.
	var meshes=[]
	var floor_mesh=app.stage.court.floor_mesh
	var paving=(floor_mesh.global_transform*floor_mesh.get_aabb()).end.y
	for actor in app.stage.fighters:
		for part in actor.get_children()+actor.blade.get_children():
			if part is MeshInstance3D:
				meshes.append([part,part.mesh.surface_get_arrays(0)[Mesh.ARRAY_VERTEX]])
	var poses=0
	for tick in range(0,int(meta.duration)+1,10):
		var s=app.send("S %d" % tick)
		app.stage.view(s,1,0)
		# The ankle and toe can both be clear while the shell between
		# them intersects the paving. Include the final settling interval.
		for item in meshes:
			# Parts not shown, such as organs in a trunk not opened, do not count.
			if not item[0].is_visible_in_tree():
				continue
			var xf=item[0].global_transform
			if (xf*item[0].get_aabb()).position.y>=paving-.0001:
				continue
			for v in item[1]:
				if (xf*v).y<paving-.0001:
					return fail_replay("Mesh below paving at %d" % tick)
		poses+=1
		if s.finish>=0:
			continue
		crossing=crossing or s.bind>20
		for slot in 2:
			var p=s.p[slot]
			moving[slot]=moving[slot] or Vector2(p.vel[0],p.vel[2]).length()>.6
			recovering[slot]=recovering[slot] or (p.down and p.vel[1]>.1 and p.control>.5)
			var actor=app.stage.fighters[slot]
			for camera in [0,1,4,5]:
				app.stage.view(s,camera,slot)
				for side in 2:
					var palm=actor.arms[side][2]
					var joint=actor.g.vec(p.rig[4+side*6])
					if not palm.is_visible_in_tree() or palm.position.distance_to(joint)>.00001:
						return fail_replay("Missing or displaced hand at %d" % tick)
					if not in_frame(app.stage.camera,joint):
						return fail_replay("Palm outside camera %d, slot %d at %d" % [camera,slot,tick])
					# Fingers still closing on a sword from the ground.
					if side==int(p.holding) and p.attached and p.closing<=0.:
						var a=actor.blade.to_global(Vector3(0,0,.135))
						var b=actor.blade.to_global(Vector3(0,0,-.104))
						worst=maxf(worst,Geometry3D.get_closest_point_to_segment(joint,a,b).distance_to(joint))
				if camera==1:
					for player in s.p:
						for k in [0,1,4,7,10,13,14,15,16,17,18,19,20]:
							if not in_frame(app.stage.camera,actor.g.vec(player.rig[k])):
								return fail_replay("Joint %d outside side view at %d" % [k,tick])
				samples+=1
	if worst>.007 or not crossing or moving.has(false) or not recovering.has(true):
		return fail_replay("Grip or pose coverage, worst error %.3f mm" % (worst*1000))
	print("PASS both hands in ",samples," shoulder, side and first-person poses, feet and equipment in side view, maximum grip gap %.3f mm" % (worst*1000))
	print("PASS both figures and equipment above paving in ",poses," samples through settling, 0.1 mm tolerance")
	get_tree().quit()

# Headless builds have no render-server frustum. Our cameras preserve
# vertical FOV, so test the same projection directly in camera space.
func in_frame(camera,point):
	var local=camera.to_local(point)
	var half_height=-local.z*tan(deg_to_rad(camera.fov)*.5)
	var size=get_viewport().get_visible_rect().size
	return -local.z>camera.near and -local.z<camera.far and absf(local.y)<half_height and absf(local.x)<half_height*size.aspect()

# Verify the example as the player sees it. Seeking backwards must also
# restore an earlier state of the same wound and the healthy limb material.
func check_injuries():
	var trace=FileAccess.get_file_as_string("res://training/exchange.misura")
	var meta=app.send("L"+trace)
	if not meta.has("duration"):
		return fail_replay("Injury example")
	# Where each moment of the example happens and who it happens to, as
	# tests/make_trace.cpp found them when it made the recording.
	var at={}
	var who={}
	for line in FileAccess.get_file_as_string("res://training/exchange.ticks").split("\n",false):
		var f=line.split(" ")
		at[f[0]]=int(f[1])
		if f.size()>2:
			who[f[0]]=int(f[2])
	for k in ["before","lodged","opened","drive","freed","scratch","reach","picked","first_up","recovered","kneel","out","finish"]:
		if not at.has(k):
			return fail_replay("Example moments")
	var lung="Right lung" if at.organ==10 else "Left lung"
	app.swap_page("live")
	app.kind="official"
	app.playback={"slot":0,"example":true}
	app.cam=1
	app.hud=true
	app.stage.blood=0
	var held_snapshot=""
	var order=[0,at.before,at.lodged,at.opened-1,at.opened,at.drive,at.freed,at.scratch,at.reach,at.picked,at.first_up,at.recovered,at.kneel,at.out,at.finish,at.lodged,at.before]
	for t in order:
		app.state=app.send("S %d" % t)
		app.show_world()
		var s=app.state
		var label=app.ui.damage_label(s,false)
		# Each part has its own material and only the parts around a wound open.
		var holes=[0,0]
		var drained=[0.,0.]
		for i in 2:
			for m in app.stage.fighters[i].torso_skins:
				holes[i]=maxi(holes[i],m.get_shader_parameter("holes"))
			for limb in app.stage.fighters[i].limb_skins:
				drained[i]=maxf(drained[i],limb[0].get_shader_parameter("drain"))
		if t==at.before and (label!="" or drained.max()>0. or holes.max()!=0):
			return fail_replay("Marks before the first wound")
		if t==at.lodged:
			var v=s.p[who.lodged]
			if not label.contains(lung) or not (label.contains("Lodged") or label.contains("Run through")) or not v.embedded or s.marks[0].opened!=-1 or v.depth<=0:
				return fail_replay("Lodged state")
			# Floor tiles are sent only when they change, so leave them out.
			var same=s.duplicate(true)
			if same.has("blood"):
				same.blood.erase("tiles")
				same.blood.erase("clear")
			if held_snapshot and JSON.stringify(same)!=held_snapshot:
				return fail_replay("Rewound wound")
			held_snapshot=JSON.stringify(same)
		if t==at.opened:
			var v=s.p[who.opened]
			if not label.contains(lung) or not label.contains("Hole right through") or v.embedded or v.increase<=0 or v.opened!=t or not s.events.has(float(t)):
				return fail_replay("Opening feedback or timeline")
			if holes[who.opened]<1:
				return fail_replay("Missing hole")
		if t==at.drive:
			var d=s.p[who.drive]
			var k=s.p[1-who.drive]
			if d.brace<.9 or not d.paired or not k.driven or k.kneel<.9 or k.rig[1][1]>1.05 or k.rig[1][1]<.6:
				return fail_replay("Both hands on the sword, the other on his knees")
			var blade=app.stage.fighters[who.drive].blade
			for hand in [4,10]:
				var p=blade.to_local(app.stage.geom.vec(d.rig[hand]))
				if Vector2(p.x,p.y).length()>.01 or p.z<-.104 or p.z>.135:
					return fail_replay("A hand is off the grip")
		if t==at.freed:
			var l=s.p[who.freed]
			var o=s.p[1-who.freed]
			if l.attached or not l.down or o.freed!=t-1 or o.vigor<.5:
				return fail_replay("Broken free")
		if t==at.scratch and (not label.contains("Scratch") or s.marks[-1].bleed!=0):
			return fail_replay("Scratch indication")
		if t==at.first_up and (s.p[1-who.first_up].down or not s.p[who.first_up].down):
			return fail_replay("Back on his feet first")
		if t==at.reach and (s.p[who.reach].attached or not s.p[who.reach].near_sword or not s.p[who.reach].fetching):
			return fail_replay("Reaching for the sword")
		if t==at.picked and (not s.p[who.picked].attached or not s.p[who.picked].ready_hand or not s.p[who.picked].down):
			return fail_replay("Sword picked up")
		if t==at.recovered:
			var r=who.recovered
			var hurt=app.stage.fighters[r].limb_skins[at.limb-2][0]
			if s.p[0].down or s.p[1].down or s.p[r]["function"][at.limb]>=75. or hurt.get_shader_parameter("drain")<.25:
				return fail_replay("Recovery and gradual weakness")
		if t==at.kneel and (s.p[who.kneel].kneel<.9 or s.p[who.kneel].out):
			return fail_replay("On his knees")
		if t==at.out and (not s.p[who.out].out or not s.p[who.out].limp or s.finish>=0):
			return fail_replay("Unconscious before death")
		if t==at.finish and (s.finish!=t or not label.contains("Blood loss") or int(s.winner)!=who.finish):
			return fail_replay("Final result")
		if out:
			await shot("wound-%04d" % t)
	app.open_review()
	app.playing=false
	app.seek(at.opened)
	if out:
		await shot("wound-review")
	app.seek(at.opened-1)
	app.click("next")
	if app.state.t!=at.opened:
		return fail_replay("Next wound change")
	print("PASS scratch, lodged blade, open hole, two-handed drive on a kneeling man, breaking free, a sword picked up again, recovery, gradual weakness, unconsciousness, final result, reverse seek and timeline")
	get_tree().quit()

# Run the actual input adapter for two different bindings. A single pulse
# must pull the held object, without queuing a fresh draw or scoring twice.
func check_pull():
	app.slot=0
	app.adapter.slot=0
	app.cam=1
	app.kind="official"
	app.hud=true
	app.swap_page("live")
	var a=app.adapter
	var ticks=[]
	for mode in (1 if kind=="pull-frames" else 3):
		a.flush()
		a.codes[7]=KEY_K if mode==1 else KEY_R
		a.flip=mode==2
		app.state=app.send("N 0 0 1.90 1 1 921 0 0 0")
		for slot in [1,0]:
			a.slot=slot
			a.send(5)
			a.send(0,1.85 if slot else .245,1.425 if slot else -.3175)
			a.send(5,0.)
		app.advance(1)
		app.advance(152)
		a.send(6)
		a.send(6,0.)
		app.advance(1)
		app.advance(55)
		if not app.state.p[1].embedded or not app.ui.pull_hint(app.state).begins_with(a.label(7)):
			return fail_replay("Missing pull prompt")
		if mode==2:
			var wheel=InputEventMouseButton.new()
			wheel.button_index=MOUSE_BUTTON_WHEEL_UP
			wheel.pressed=true
			a.ingest(wheel)
		else:
			var key=InputEventKey.new()
			key.keycode=a.codes[7]
			key.pressed=true
			a.ingest(key)
			key.pressed=false
			a.ingest(key)
		app.advance(1)
		if not app.state.p[0].pulling or not app.state.p[1].embedded or app.state.p[0].start>=0 or not app.ui.pull_hint(app.state).contains("Pulling"):
			return fail_replay("Instant release or unintended draw")
		app.advance(200)
		var s=app.state
		if s.marks.size()!=1 or s.marks[0].opened<=210 or s.p[0].pulling or s.p[1].embedded or app.ui.pull_hint(s)!="":
			return fail_replay("Pull failed to clear cleanly")
		ticks.append(s.marks[0].opened)
		if ticks[-1]!=ticks[0]:
			return fail_replay("Different release tick for the same input")
	if out:
		for t in (range(110,350) if kind=="pull-frames" else [153,209,224,285]):
			app.state=app.send("S %d" % t)
			app.show_world()
			await shot("motion%04d" % (t-110) if kind=="pull-frames" else "pull-%04d" % t)
	print("PASS withdrawal prompt, deliberate pull, one hit, released at ",ticks)
	get_tree().quit()
