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
	await RenderingServer.frame_post_draw
	var err=get_viewport().get_texture().get_image().save_png(out+"/"+id+".png")
	print("capture ",id," tick ",app.state.t," result ",err)

func run():
	app.sounds.muted=true
	if kind in ["replay-save","replay-open"]:
		await check_replay()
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
			await shot("first-blood")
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
	app.actual_target=int(header[8])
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
		if app.playing or app.state.t!=140:
			return fail_replay("Pause at contact")
		app.seek(844)
		if app.state.marks.size()!=1 or app.state.p[1].win!=1:
			return fail_replay("Bundled exchange")
		app.click("back")
		if app.page!="home":
			return fail_replay("Exit example")
		app.slot=1
		app.points=5
		app.skill=2
		app.continuous=true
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
		print("PASS example, first contact, first point, save and replace ",app.state.end)
	else:
		app.go_home()
		if not app.has_replay:
			return fail_replay("File missing on restart")
		await wait_for_replay()
		if app.page!="review" or not app.playing or app.state.t!=0 or app.state.end!=648:
			return fail_replay("Reopen after restart")
		if not app.is_continuous() or app.actual_target!=5 or app.view_slot()!=1:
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
		if app.page!="home" or app.slot!=0 or app.points!=3 or app.is_continuous():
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
		if app.state.t!=8 or app.actual_target!=3:
			return fail_replay("New game after playback")
		print("PASS restart, timeline, rules, read-only replay, preferences and damaged save")
	get_tree().quit()

# Test the rendered soles, including mesh scale and the court's world transform.
# Leave the presentation-only fall after the final result outside this check.
func check_ground():
	var floor_mesh=app.stage.court.floor_mesh
	var paving=(floor_mesh.global_transform*floor_mesh.get_aabb()).end.y
	var samples=0
	var bound=0
	var stepped=[false,false]
	app.game_seed=34009
	app.points=3
	app.skill=2
	app.continuous=false
	for slot in 2:
		app.slot=slot
		app.start("official",0,false,true)
		while app.state.t<8000 and app.state.finish<0:
			var n=8
			if app.state.pause>0:
				n=mini(n,int(app.state.pause))
			elif app.state.age<=1:
				n=1
				if app.state.age==1:
					app.adapter.send(1)
			app.advance(n)
			if app.state.bind:
				bound+=1
			for actor in app.stage.fighters:
				var lowest=INF
				for leg in actor.legs:
					var sole=leg[2].get_child(1)
					var bottom=(sole.global_transform*sole.get_aabb()).position.y
					lowest=minf(lowest,bottom)
					if bottom>paving+.03:
						stepped[actor.who]=true
				if absf(lowest-paving)>.00001 or absf(actor.root.global_position.y-paving)>.00001:
					printerr("FAIL ground player ",actor.who," tick ",app.state.t," sole ",lowest," paving ",paving)
					get_tree().quit(1)
					return
				samples+=1
	if bound<50 or not (stepped[0] and stepped[1]):
		printerr("FAIL expected movement and sustained contact")
		get_tree().quit(1)
		return
	print("PASS both slots, ",samples," rendered stances on paving, ",bound," frames of contact")
	get_tree().quit()
