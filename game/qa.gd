extends Node
# A scripted run for checks: plays or watches a duel at its own pace and saves
# pictures. godot --path game -- --qa WHAT FOLDER [SEED]
var game
var plays=false
var view=-1
var words="0 0 0 0 0 0 0 0 0 0 0 0"
func order(): return words

func wait(n):
	for k in n: game.advance(1./60.)
func move(d):
	var e=InputEventMouseMotion.new()
	e.relative=d
	game._input(e)
func button(which,down):
	var e=InputEventMouseButton.new()
	e.button_index=which
	e.pressed=down
	game._input(e)

func shot(name):
	await get_tree().process_frame
	await RenderingServer.frame_post_draw
	get_viewport().get_texture().get_image().save_png(name)

func _ready():
	await get_tree().process_frame
	var args=OS.get_cmdline_user_args()
	var what=args[1]
	var folder=args[2]
	var seed_value=int(args[3]) if args.size()>3 else 3
	match what:
		"duel":
			# A whole duel by the computer, seen in turn from every side.
			game.begin(true,seed_value)
			game.hud.visible=true
			game.hud.show_help=false
			game.menu.close()
			for i in 24:
				view=[0,2,1,3][i%4]
				for k in 90:
					game.advance(1./60.)
				await shot("%s/duel_%02d.png" % [folder,i])
				if game.state.over>=0:
					game.menu.open("over")
					await shot(folder+"/end.png")
					break
		"menu":
			game.begin(true,seed_value)
			game.show_menu()
			for k in 120: game.advance(1./60.)
			await shot(folder+"/menu.png")
			game.menu.close()
			game.demo=false
			game.mode="duel"
			view=0
			game.begin(false,seed_value)
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			plays=true
			for k in 20: game.advance(1./60.)
			await shot(folder+"/start.png")
		"hands":
			# The player's hand, as events, and what comes of each.
			game.begin(false,seed_value)
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			view=0
			plays=false
			await get_tree().process_frame
			var failed=0
			for test in [["flick down",Vector2(0,40),1,0],["flick left",Vector2(-40,0),1,3],["flick right",Vector2(40,0),1,4],["flick up",Vector2(0,-40),1,5],["flick down left",Vector2(-30,30),1,1],["flick down right",Vector2(30,30),1,2],
					["draw down",Vector2(0,1),-1,0],["click",Vector2.ZERO,2,6],["space",Vector2.ZERO,3,6]]:
				game.begin(false,seed_value)
				Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				game.mode="duel"
				wait(30)
				if test[0].begins_with("flick"):
					for k in 6:
						move(test[1]); wait(1)
				elif test[0].begins_with("draw"):
					button(MOUSE_BUTTON_LEFT,true)
					for k in 50: move(test[1]); wait(1)
					wait(60)
					if game.state.m[0].doing!="raised": failed+=1; print("not held raised: ",game.state.m[0].doing)
					button(MOUSE_BUTTON_LEFT,false)
				elif test[0]=="click":
					button(MOUSE_BUTTON_LEFT,true); wait(4); button(MOUSE_BUTTON_LEFT,false)
				else:
					var k=InputEventKey.new(); k.physical_keycode=KEY_SPACE; k.pressed=true; game._input(k)
				wait(4)
				var m=game.state.m[0]
				var want_act=1 if test[2]<0 else test[2]
				var ok=int(m.act)==want_act and (want_act!=1 or int(m.cut)==test[3])
				var seen=[]
				for k in 110:
					wait(1)
					if not seen.has(game.state.m[0].doing): seen.append(game.state.m[0].doing)
				ok=ok and (seen.has("striking") or seen.has("lunging"))
				if not ok: failed+=1
				print(("PASS  " if ok else "FAIL  ")+test[0]+": act %d cut %d, then %s" % [m.act,m.cut,seen])
			# Slow moves choose a guard and never cut.
			for g in [["up",Vector2(0,-4),1],["down",Vector2(0,4),2],["right",Vector2(4,0),3],["left",Vector2(-4,0),4]]:
				game.begin(false,seed_value)
				Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				game.mode="duel"
				for k in 60: move(g[1]); wait(1)
				wait(60)
				var ok=int(game.state.m[0].guard)==g[2] and game.press==0
				if not ok: failed+=1
				print(("PASS  " if ok else "FAIL  ")+"slowly "+g[0]+": guard ",game.state.m[0].guard)
			for g in [["right button, hand up",Vector2(0,-4),0],["hand left",Vector2(-4,0),3],["hand right",Vector2(4,0),4]]:
				game.begin(false,seed_value)
				Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				game.mode="duel"
				for k in 60: move(g[1]); wait(1)
				button(MOUSE_BUTTON_RIGHT,true)
				wait(40)
				var m=game.state.m[0]
				var ok=m.doing=="parrying" and int(m.cut)==g[2]
				button(MOUSE_BUTTON_RIGHT,false)
				wait(90)
				ok=ok and game.state.m[0].doing=="on guard"
				if not ok: failed+=1
				print(("PASS  " if ok else "FAIL  ")+g[0]+": ",m.doing," ",m.cut,", then ",game.state.m[0].doing)
			# Pushing on past the edge turns him, and the view does not follow.
			game.begin(false,seed_value)
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			game.mode="duel"
			var before=game.view_yaw
			for k in 110: move(Vector2(-9,0)); wait(1)
			var turned=game.state.m[0].faces
			var ok_turn=turned>.4 and absf(game.view_yaw-before)<.02
			if not ok_turn: failed+=1
			print(("PASS  " if ok_turn else "FAIL  ")+"the edge turns him %.2f rad to the left, the view %.2f" % [turned,game.view_yaw-before])
			failed+=await faults(seed_value)
			print("%d FAILED" % failed if failed else "all passed")
		"speed":
			game.begin(true,seed_value)
			view=0
			var worst=0
			var total=0
			for k in 600:
				var t=Time.get_ticks_usec()
				game.advance(1./60.)
				var u=Time.get_ticks_usec()-t
				worst=maxi(worst,u)
				total+=u
				if k%60==0: await get_tree().process_frame
			print("a frame's work: %.2f ms on average, %.2f at worst; %d frames a second drawn" % [total/600000.,worst/1000.,Engine.get_frames_per_second()])
	get_tree().quit()

# What the first review of the window found, each kept as a check.
func fresh_duel(seed_value):
	game.begin(false,seed_value)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	game.mode="duel"
	wait(30)
func check(ok,what):
	print(("PASS  " if ok else "FAIL  ")+what)
	return 0 if ok else 1
func flick():
	for k in 6: move(Vector2(0,40)); wait(1)
func doings(n):
	var seen=[]
	for k in n:
		wait(1)
		if not seen.has(game.state.m[0].doing): seen.append(game.state.m[0].doing)
	return seen
func hold_g(down):
	var e=InputEventKey.new()
	e.physical_keycode=KEY_G
	e.keycode=KEY_G
	e.pressed=down
	Input.parse_input_event(e)
	Input.flush_buffered_events()

func faults(seed_value):
	var failed=0
	fresh_duel(seed_value)
	button(MOUSE_BUTTON_RIGHT,true); wait(20)
	game.pause(); button(MOUSE_BUTTON_RIGHT,false); game.resume()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	wait(90)
	flick()
	failed+=check(doings(60).has("raising"),"a parry let go while paused does not stop the next cut")
	fresh_duel(seed_value)
	button(MOUSE_BUTTON_LEFT,true)
	for k in 50: move(Vector2(0,1)); wait(1)
	wait(60)
	game.pause(); button(MOUSE_BUTTON_LEFT,false); game.resume()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	failed+=check(not doings(90).has("striking") and game.hud.gesture.is_empty(),"a cut held raised is put down by a pause, not struck")
	fresh_duel(seed_value)
	flick()
	while game.state.m[0].doing!="striking" and game.state.t<1200: wait(1)
	button(MOUSE_BUTTON_RIGHT,true)
	var honest=true
	var parried=false
	for k in 150:
		wait(1)
		var p=game.state.m[0].doing=="parrying"
		parried=parried or p
		if game.hud.held.begins_with("Parrying")!=p: honest=false
	button(MOUSE_BUTTON_RIGHT,false)
	failed+=check(parried and honest,"a parry pressed too soon comes when it can, and is shown only then")
	fresh_duel(seed_value)
	button(MOUSE_BUTTON_LEFT,true)
	for k in 50: move(Vector2(0,1)); wait(1)
	wait(50)
	button(MOUSE_BUTTON_RIGHT,true); wait(10)
	button(MOUSE_BUTTON_LEFT,false); wait(40)
	failed+=check(game.state.m[0].doing=="parrying" and game.hud.held.begins_with("Parrying"),"letting the left button go does not end a parry on the right")
	button(MOUSE_BUTTON_RIGHT,false)
	fresh_duel(seed_value)
	hold_g(true)
	flick()
	failed+=check(doings(60).has("raising"),"with his sword in hand, G held down does not swallow a cut")
	hold_g(false)
	view=1
	fresh_duel(seed_value)
	fresh_duel(seed_value)
	failed+=check(not game.men[0].parts[4].visible,"in his own eyes his head is hidden in the second duel too")
	view=0
	game.last_word={"0_4_1":99999}
	fresh_duel(seed_value)
	failed+=check(not game.last_word.has("0_4_1"),"what was said in the last duel is forgotten")
	return failed
