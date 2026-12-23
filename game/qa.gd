extends Node
# A scripted run for checks: plays or watches a duel at its own pace and saves
# pictures. godot --path game -- --qa WHAT FOLDER [SEED]
var game
var plays=false
var alone=false          # The other man stands still.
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
			for i in 40:
				view=[0,2,0,2,1,3][i%6]
				for k in 37:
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
		"moves":
			# Each movement, a few pictures of it, from the side.
			alone=true
			view=2
			for part in [["cut",1,6],["level",3,6],["lunge",-1,6],["parry",1,3]]:
				fresh_duel(seed_value)
				if part[0]=="lunge": game.give(3)
				elif part[0]=="parry": game.give(4,part[1],true)
				else: game.give(1,part[1])
				for k in part[2]:
					wait(7)
					await shot("%s/%s_%d.png" % [folder,part[0],k])
		"mark":
			# What the player sees when a stroke comes at him, and what comes of parrying it.
			game.begin(false,seed_value)
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			game.mode="duel"
			view=0
			game.hud.show_help=false
			var shots=0
			for k in 1500:
				wait(1)
				if game.hud.coming>=0 and game.state.m[1].doing=="striking" and shots<3:
					await shot("%s/coming_%d.png" % [folder,shots])
					shots+=1
				if game.hud.coming>=0 and shots>=1:
					game.stick=game.SIDES[game.hud.coming].way
					game.side=game.hud.coming
					if game.act!=4 and game.state.m[1].through>.5: button(MOUSE_BUTTON_RIGHT,true)
				elif game.act==4: button(MOUSE_BUTTON_RIGHT,false)
				if game.hud.said[0].contains("arr") and game.hud.said[2]>1.0 and shots>=1:
					await shot(folder+"/parried_%d.png" % shots)
					shots+=1
				if shots>4: break
		"hands":
			alone=true
			# The player's hand, as events, and what comes of each.
			game.begin(false,seed_value)
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			view=0
			plays=false
			await get_tree().process_frame
			var failed=0
			var names=["middle","above","upper right","right","below","left","upper left"]
			var ways=[Vector2.ZERO,Vector2(0,-6),Vector2(6,-4),Vector2(6,0),Vector2(0,6),Vector2(-6,0),Vector2(-6,-4)]
			for k in 7:
				fresh_duel(seed_value)
				push(ways[k])
				var s=game.SIDES[k]
				var chosen=game.side==k and game.press==0
				button(MOUSE_BUTTON_LEFT,true); wait(4); button(MOUSE_BUTTON_LEFT,false)
				var m=game.state.m[0]
				var seen=doings(110)
				failed+=check(chosen and seen.has("striking") and int(m.act)==(2 if k==0 else 1) and (k==0 or int(m.cut)==s.cut),"left button, %s: %s" % [names[k],"thrust" if k==0 else game.hud.CUTS[int(m.cut)]])
				fresh_duel(seed_value)
				push(ways[k])
				button(MOUSE_BUTTON_RIGHT,true); wait(40)
				m=game.state.m[0]
				var ok=m.doing=="parrying" and int(m.cut)==s.parry
				button(MOUSE_BUTTON_RIGHT,false); wait(90)
				failed+=check(ok and game.state.m[0].doing=="on guard","right button, %s: parries his %s" % [names[k],game.hud.CUTS[int(m.cut)]])
			fresh_duel(seed_value)
			push(Vector2(6,0)); push(Vector2(-6,0),8)
			var back=game.side==0
			push(Vector2(-6,0),8)
			failed+=check(back and game.side==5,"pushed back from the right: the middle; and on: the left")
			var astray=[]
			for from in range(1,7):
				for to in range(1,7):
					game.stick=Vector2.ZERO; game.side=0
					push(ways[from].normalized()*7.,14)
					push(ways[to].normalized()*7.,16)
					if game.side!=to: astray.append([names[from],names[to],names[game.side]])
			failed+=check(astray.is_empty(),"from any side to any other in one push %s" % [astray])
			fresh_duel(seed_value)
			button(MOUSE_BUTTON_LEFT,true); push(Vector2(0,-6)); wait(100)
			var kept=game.state.m[0].doing=="raised" and int(game.state.m[0].cut)==0
			push(Vector2(6,0),20); wait(100)
			kept=kept and game.state.m[0].doing=="raised" and int(game.state.m[0].cut)==3
			button(MOUSE_BUTTON_LEFT,false)
			failed+=check(kept and doings(40).has("striking"),"a cut kept raised goes over to another side, and falls when he lets go")
			# (The view may ease round after the other man: so the same second is played with and without.)
			fresh_duel(seed_value)
			wait(24)
			var before=game.view_yaw
			fresh_duel(seed_value)
			tap(KEY_Z,true); wait(24); tap(KEY_Z,false)
			failed+=check(game.state.m[0].faces>.4 and absf(game.view_yaw-before)<.1,"Z turns him %.2f rad, the view %.2f" % [game.state.m[0].faces,game.view_yaw-before])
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
func push(d,n=14):
	for k in n: move(d); wait(1)
func click():
	button(MOUSE_BUTTON_LEFT,true); wait(2); button(MOUSE_BUTTON_LEFT,false)
func doings(n):
	var seen=[]
	for k in n:
		wait(1)
		if not seen.has(game.state.m[0].doing): seen.append(game.state.m[0].doing)
	return seen
func tap(key,down):
	var e=InputEventKey.new()
	e.physical_keycode=key
	e.keycode=key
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
	click()
	failed+=check(doings(60).has("raising"),"a parry let go while paused does not stop the next cut")
	fresh_duel(seed_value)
	button(MOUSE_BUTTON_LEFT,true)
	wait(110)
	game.pause(); button(MOUSE_BUTTON_LEFT,false); game.resume()
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	failed+=check(not doings(90).has("striking"),"a cut held raised is put down by a pause, not struck")
	fresh_duel(seed_value)
	click()
	while game.state.m[0].doing!="striking" and game.state.t<1200: wait(1)
	button(MOUSE_BUTTON_RIGHT,true)
	var honest=true
	var parried=false
	for k in 150:
		wait(1)
		var p=game.state.m[0].doing=="parrying"
		parried=parried or p
		if (game.hud.parrying and game.state.m[0].doing=="parrying")!=p: honest=false
	button(MOUSE_BUTTON_RIGHT,false)
	failed+=check(parried and honest,"a parry pressed too soon comes when it can")
	fresh_duel(seed_value)
	button(MOUSE_BUTTON_LEFT,true)
	wait(100)
	button(MOUSE_BUTTON_RIGHT,true); wait(10)
	button(MOUSE_BUTTON_LEFT,false); wait(40)
	failed+=check(game.state.m[0].doing=="parrying","letting the left button go does not end a parry on the right")
	button(MOUSE_BUTTON_RIGHT,false)
	fresh_duel(seed_value)
	tap(KEY_G,true)
	click()
	failed+=check(doings(60).has("raising"),"with his sword in hand, G held down does not swallow a cut")
	tap(KEY_G,false)
	# A quick click of the right button, whenever it comes, is a parry.
	var missed=[]
	for held_for in [0,1,2,4]:
		fresh_duel(seed_value)
		button(MOUSE_BUTTON_RIGHT,true); wait(held_for); button(MOUSE_BUTTON_RIGHT,false)
		if not doings(30).has("parrying"): missed.append(held_for)
		fresh_duel(seed_value)
		click()
		while game.state.m[0].doing!="striking" and game.state.t<1200: wait(1)
		wait(12)
		button(MOUSE_BUTTON_RIGHT,true); wait(held_for); button(MOUSE_BUTTON_RIGHT,false)
		if not doings(40).has("parrying"): missed.append(100+held_for)
	failed+=check(missed.is_empty(),"a quick click of the right button is a parry, on guard and at the end of a stroke %s" % [missed])
	view=1
	fresh_duel(seed_value)
	fresh_duel(seed_value)
	failed+=check(not game.men[0].parts[4].visible,"in his own eyes his head is hidden in the second duel too")
	view=0
	game.last_word={"0_4_1":99999}
	fresh_duel(seed_value)
	failed+=check(not game.last_word.has("0_4_1"),"what was said in the last duel is forgotten")
	return failed
