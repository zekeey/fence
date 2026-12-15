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
