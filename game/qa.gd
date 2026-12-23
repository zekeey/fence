extends Node
# A scripted run for checks: plays or watches a duel at its own pace and saves
# pictures. godot --path game -- --qa WHAT FOLDER [SEED]
var game
var plays=false
var alone=false          # The other man stands still.
var view=-1
var words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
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
		"point":
			alone=true
			game.setup.his=0
			var n=0
			for at in [Vector2(-220,-120),Vector2(0,-190),Vector2(230,-60),Vector2(120,150),Vector2(-170,120),Vector2(0,0)]:
				if n==0:
					fresh_duel(seed_value)
					game.hud.show_help=false
				view=[0,1][n%2]
				wait(30)
				point_to(game.middle-game.get_viewport().get_visible_rect().size*.5+at)
				wait(50)
				await shot("%s/point_%d.png" % [folder,n])
				n+=1
			view=0
			fresh_duel(seed_value); game.hud.show_help=false
			tap(KEY_W,true); wait(34); tap(KEY_W,false); wait(20)
			point_to(game.camera.unproject_position(game.men[1].bone(2).origin)-game.get_viewport().get_visible_rect().size*.5)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(62)
			await shot(folder+"/gather.png")
			tap(KEY_R,true); tap(KEY_R,false); wait(14)
			await shot(folder+"/lunge.png")
			fresh_duel(seed_value); game.hud.show_help=false
			tap(KEY_W,true); wait(44); tap(KEY_W,false); wait(20)
			point_to(Vector2(130,-60)); wait(20)
			button(MOUSE_BUTTON_LEFT,true); push(Vector2(-14,3),14); wait(18)
			await shot(folder+"/swipe.png")
			button(MOUSE_BUTTON_LEFT,false); wait(9)
			await shot(folder+"/swipe_cut.png")
		"skip":
			# A skip forward and the lunge out of it, and one back, from the side; and the beat as the player sees it.
			alone=true
			view=2
			for part in ["in","back"]:
				fresh_duel(seed_value); game.hud.show_help=false
				if part=="in": tap(KEY_W,true)
				tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(1)
				tap(KEY_W,false)
				if part=="in": tap(KEY_R,true); tap(KEY_R,false)
				for k in 8:
					wait(5)
					await shot("%s/%s_%d.png" % [folder,part,k])
			alone=false
			view=0
			game.setup.level=1
			fresh_duel(seed_value); game.hud.show_help=false
			var n=0
			var next=0
			for k in 1800:
				point_to(game.hud.opening-game.get_viewport().get_visible_rect().size*.5)
				if k%50==20: tap(KEY_R,true); tap(KEY_R,false)
				wait(1)
				var mine=game.state.m[0].dead
				if mine: break
				if (game.hud.hits.size() or int(game.state.m[0].flow)>0 or game.hud.beat>.9) and k>next and n<8:
					await shot("%s/beat_%d.png" % [folder,n])
					n+=1
					next=k+60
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
					point_at_side(game.hud.coming)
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
			# The sword's point comes to be seen where the cursor is, after it and not with it.
			var worst=0.
			for at in [Vector2(0,-60),Vector2(140,-40),Vector2(-160,0),Vector2(60,110),Vector2(-100,-150),Vector2(200,60)]:
				fresh_duel(seed_value)
				wait(20)
				var was=seen_tip()
				point_to(game.middle-game.get_viewport().get_visible_rect().size*.5+at)
				wait(4)
				var early=seen_tip().distance_to(was)/maxf(was.distance_to(cursor_at()),1.)
				wait(60)
				var off=seen_tip().distance_to(cursor_at())
				worst=maxf(worst,off)
				if early>.75 or off>20.: failed+=check(false,"point to %s: %.0f%% of the way in 4 frames, then %.0f pixels off" % [at,early*100.,off])
			failed+=check(worst<=20.,"the sword's point goes to the cursor: %.0f pixels off at most" % worst)
			for t in [["down",Vector2(0,12),0],["down left",Vector2(-9,9),1],["down right",Vector2(9,9),2],["left",Vector2(-12,0),3],["right",Vector2(12,0),4],["up",Vector2(0,-12),5]]:
				fresh_duel(seed_value)
				button(MOUSE_BUTTON_LEFT,true); push(t[1],10); button(MOUSE_BUTTON_LEFT,false)
				wait(3)
				var m=game.state.m[0]
				failed+=check(int(m.act)==1 and int(m.cut)==t[2] and doings(120).has("striking"),"a swipe %s: %s" % [t[0],game.hud.CUTS[int(m.cut)]])
			fresh_duel(seed_value)
			button(MOUSE_BUTTON_LEFT,true); push(Vector2(-12,0),10); wait(90)
			var kept=game.state.m[0].doing=="raised" and game.state.m[0].charge>.9
			button(MOUSE_BUTTON_LEFT,false); wait(3)
			failed+=check(kept and game.state.m[0].doing=="striking" and int(game.state.m[0].strong)==1,"a cut waited for is a strong one")
			fresh_duel(seed_value)
			tap(KEY_R,true); tap(KEY_R,false); wait(2)
			failed+=check(int(game.state.m[0].act)==2 and doings(90).has("striking"),"R thrusts")
			fresh_duel(seed_value)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(80)
			var gathered=game.state.m[0].doing=="raised" and game.state.m[0].charge>.9
			tap(KEY_R,true); tap(KEY_R,false); wait(3)
			failed+=check(gathered and game.state.m[0].doing=="lunging","Q gathers, R lets the lunge go")
			fresh_duel(seed_value)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(10)
			tap(KEY_R,true); tap(KEY_R,false)
			failed+=check(doings(90).has("lunging"),"Q and R at once: a plain lunge")
			fresh_duel(seed_value)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(60)
			tap(KEY_Q,true); tap(KEY_Q,false)
			failed+=check(not doings(60).has("lunging"),"Q again: he leaves it")
			fresh_duel(seed_value)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(500)
			failed+=check(not game.charging and game.state.m[0].doing=="on guard","waited for too long, he has to put it down")
			# Q, whenever it is pressed, comes as soon as it can.
			var lost=[]
			for when in range(0,70,5):
				fresh_duel(seed_value)
				button(MOUSE_BUTTON_LEFT,true); push(Vector2(0,12),8); button(MOUSE_BUTTON_LEFT,false)
				wait(when)
				tap(KEY_Q,true); tap(KEY_Q,false); wait(70)
				if not (game.charging and int(game.state.m[0].act)==3): lost.append(when)
			failed+=check(lost.is_empty(),"Q is never lost, in a stroke or after it %s" % [lost])
			fresh_duel(seed_value)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(40)
			button(MOUSE_BUTTON_LEFT,true); wait(2); button(MOUSE_BUTTON_LEFT,false); wait(40)
			failed+=check(game.state.m[0].doing=="on guard","the left button takes him out of a gather")
			# The cursor stops where the sword's reach does.
			fresh_duel(seed_value)
			point_to(Vector2(600,0)); wait(60)
			var far_off=seen_tip().distance_to(cursor_at())
			push(Vector2(-10,0),8); wait(20)
			failed+=check(far_off<60. and seen_tip().distance_to(cursor_at())<30.,"the cursor does not run away from the sword: %.0f pixels" % far_off)
			for k in 7:
				fresh_duel(seed_value)
				view=2
				wait(40)
				point_at_side(k)
				button(MOUSE_BUTTON_RIGHT,true); wait(20)
				var ok=int(game.state.m[0].cut)==game.SIDES[k].parry
				button(MOUSE_BUTTON_RIGHT,false)
				view=0
				if not ok: failed+=check(false,"from the side, pointing %s: parries %s" % [game.hud.SIDES[k][0],game.hud.CUTS[int(game.state.m[0].cut)]])
			for k in 7:
				fresh_duel(seed_value)
				wait(10)
				point_at_side(k)
				button(MOUSE_BUTTON_RIGHT,true); wait(30)
				var m=game.state.m[0]
				var ok=m.doing=="parrying" and int(m.cut)==game.SIDES[k].parry
				button(MOUSE_BUTTON_RIGHT,false); wait(60)
				failed+=check(ok and game.state.m[0].doing=="on guard","pointing %s, the right button parries his %s" % [game.hud.SIDES[k][0].to_lower(),game.hud.CUTS[int(m.cut)]])
			# Thrown by the hand at a place on him, the thrust arrives there.
			var astray=[]
			for part in [2,1,4]:
				fresh_duel(seed_value)
				tap(KEY_W,true)
				while game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>1.75 and game.state.t<1500: wait(1)
				tap(KEY_W,false); wait(20)
				point_to(game.camera.unproject_position(game.men[1].bone(part).origin)-game.get_viewport().get_visible_rect().size*.5)
				wait(20)
				tap(KEY_R,true); tap(KEY_R,false)
				var where=-1
				for k in 80:
					wait(1)
					if game.state.m[1].wounds.size(): where=int(game.state.m[1].wounds[0][0]); break
				astray.append([game.SEG[part],game.SEG[where] if where>=0 else "nothing"])
			print("      pointed at, and hit: ",astray)
			failed+=check(astray.all(func(x): return x[1]!="nothing"),"a thrust from close by meets him")
			# The skip: each way, and what the thrust out of it is.
			for t in [["back",[],Vector3(0,0,1)],["forward",[KEY_W],Vector3(0,0,-1)],["left",[KEY_A],Vector3(-1,0,0)],["right",[KEY_D],Vector3(1,0,0)]]:
				fresh_duel(seed_value)
				var from=game.men[0].bone(0).origin
				var ahead=(game.men[1].bone(0).origin-from)*Vector3(1,0,1)
				ahead=ahead.normalized()
				var way=-ahead*t[2].z+ahead.cross(Vector3.UP)*t[2].x
				for k in t[1]: tap(k,true)
				tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(5)
				for k in t[1]: tap(k,false)
				var skips=game.state.m[0].doing=="skipping"
				wait(22)
				var gone=(game.men[0].bone(0).origin-from).dot(way)
				failed+=check(skips and gone>.7,"Space skips %s: %.2f m" % [t[0],gone])
			fresh_duel(seed_value)
			tap(KEY_W,true); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(6)
			tap(KEY_R,true); tap(KEY_R,false); tap(KEY_W,false)
			var ran=false
			for k in 60:
				wait(1)
				ran=ran or game.state.m[0].doing=="lunging" and int(game.state.m[0].running)==1
			failed+=check(ran,"W and Space, then R: a running lunge")
			fresh_duel(seed_value)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(40)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(60)
			failed+=check(not game.charging and game.state.m[0].doing=="on guard","a skip takes him out of a gather")
			# A thrust pointed at the mark on him is worth more than one beside it.
			var told=[]
			for beside in [0.,34.]:
				fresh_duel(seed_value)
				tap(KEY_W,true)
				while game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>1.75 and game.state.t<1500: wait(1)
				tap(KEY_W,false); wait(40)
				game.hud.hits=[]
				for k in 90:
					point_to(game.hud.opening+Vector2(0,beside)-game.get_viewport().get_visible_rect().size*.5)
					if k==20: tap(KEY_R,true); tap(KEY_R,false)
					wait(1)
					if game.hud.hits.size(): break
				told.append([game.hud.hits[0][1],game.hud.hits[0][2]] if game.hud.hits.size() else [0.,"nothing"])
			failed+=check(told[0][1].begins_with("Opening") and told[0][0]>told[1][0]*1.3,"aimed at the mark %.0f (%s), beside it %.0f (%s)" % [told[0][0],told[0][1],told[1][0],told[1][1]])
			# Space a moment before the key that says where, or in a stroke or a parry: he still goes, and where he was told.
			fresh_duel(seed_value)
			var start=game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(1)
			tap(KEY_W,true); wait(3); tap(KEY_W,false); wait(22)
			var nearer=start-game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)
			failed+=check(nearer>.7,"Space, and W a moment after: %.2f m nearer" % nearer)
			var not_made=[]
			for when in range(1,16,2):
				fresh_duel(seed_value)
				point_at_side(1)
				button(MOUSE_BUTTON_RIGHT,true); wait(when)
				tap(KEY_SPACE,true); tap(KEY_SPACE,false)
				var made=doings(30).has("skipping")
				wait(10)
				if not (made and game.state.m[0].doing=="parrying"): not_made.append(when)
				button(MOUSE_BUTTON_RIGHT,false)
			failed+=check(not_made.is_empty(),"Space in a parry skips, and the parry held is there again after %s" % [not_made])
			# What is begun in the air comes when he lands, whatever it is.
			var gone_by=[]
			for when in range(0,16,3):
				for what_now in ["swipe","gather","thrust"]:
					fresh_duel(seed_value)
					tap(KEY_A,true); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(1+when); tap(KEY_A,false)
					if what_now=="swipe":
						button(MOUSE_BUTTON_LEFT,true); push(Vector2(0,14),6); button(MOUSE_BUTTON_LEFT,false)
					else:
						var k=KEY_Q if what_now=="gather" else KEY_R
						tap(k,true); tap(k,false)
					if not doings(60).has("raising"): gone_by.append([what_now,when])
			failed+=check(gone_by.is_empty(),"what is begun in a skip comes after it %s" % [gone_by])
			# Out of breath, Space takes nothing from him.
			fresh_duel(seed_value)
			for k in 4: tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(30)
			tap(KEY_Q,true); tap(KEY_Q,false); wait(45)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(5)
			var keeps=game.charging and game.state.m[0].doing=="raised"
			tap(KEY_R,true); tap(KEY_R,false); wait(3)
			failed+=check(keeps and game.state.m[0].doing=="lunging","a skip he has no breath for does not take his lunge from him")
			# A parry held goes along when the other man moves on the screen, once the hand moves at all.
			fresh_duel(seed_value)
			tap(KEY_W,true); wait(50); tap(KEY_W,false); wait(10)
			point_at_side(1)
			button(MOUSE_BUTTON_RIGHT,true); wait(4)
			tap(KEY_D,true); wait(40); tap(KEY_D,false)
			move(Vector2(1,0)); wait(8)
			failed+=check(game.SIDES[game.side].parry==int(game.state.m[0].cut) and game.state.m[0].doing=="parrying","the parry is always the side he points to")
			button(MOUSE_BUTTON_RIGHT,false)
			# A cut let go as the ring closes is in time, whenever the sword is up.
			var in_time=[0,0]
			for k in 10:
				fresh_duel(seed_value)
				game.ask("beat")
				button(MOUSE_BUTTON_LEFT,true); push(Vector2(-12,0),8)
				var closed=k%2==0
				var let=false
				for j in 90:
					wait(1)
					var b=game.hud.beat
					if not let and j>5+k and b>=0. and not game.hud.first_beat and (minf(b,1.-b)*game.hud.beat_period<.03 if closed else absf(b-.5)<.06):
						button(MOUSE_BUTTON_LEFT,false); let=true
					if game.state.m[0].doing=="striking": break
				button(MOUSE_BUTTON_LEFT,false)
				if int(game.state.m[0].timed)==1: in_time[k%2]+=1
			failed+=check(in_time==[5,0],"a cut let go as the ring closes is in time: %d of 5, between them %d of 5" % in_time)
			# While he stands still the marks are round him, on the screen.
			fresh_duel(seed_value); wait(20)
			var body=game.camera.unproject_position(game.men[1].bone(2).origin)
			failed+=check(game.hud.foe.distance_to(body)<2. and game.hud.over_him.y<game.hud.foe.y,"the marks go with the other man")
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
func point_to(p):
	move((p-game.cursor)/float(game.setup.sensitivity))
func point_at_side(k):
	var way=game.SIDES[k].way*1.05
	point_to(game.foe+Vector2(way.x,-way.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5)
func cursor_at():
	return game.get_viewport().get_visible_rect().size*.5+game.cursor
func seen_tip():
	return game.camera.unproject_position(game.vec(game.state.m[0].tip))
func click():
	button(MOUSE_BUTTON_LEFT,true); push(Vector2(0,12),8); button(MOUSE_BUTTON_LEFT,false)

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
	button(MOUSE_BUTTON_LEFT,true); push(Vector2(0,12),8)
	wait(50)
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
	button(MOUSE_BUTTON_LEFT,true); push(Vector2(0,12),8)
	wait(45)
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
