extends Node
# A scripted run for checks: plays or watches a duel at its own pace and saves
# pictures. godot --path game -- --qa WHAT FOLDER [SEED]
var game
var plays=false
var alone=false          # The other man stands still.
var view=-1
var words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
func order(): return words

func wait(n):
	for k in n: game.advance(1./60.)
func move(d):
	var e=InputEventMouseMotion.new()
	e.relative=d
	game._input(e)
func button(which,down):
	# (With SHIFT set, all that is done with the right button is done with that key instead.)
	if which==MOUSE_BUTTON_RIGHT and OS.has_environment("SHIFT"): return tap(KEY_SHIFT,down)
	var e=InputEventMouseButton.new()
	e.button_index=which
	e.pressed=down
	game._input(e)

func shot(name):
	await get_tree().process_frame
	await RenderingServer.frame_post_draw
	var im=get_viewport().get_texture().get_image()
	im.convert(Image.FORMAT_RGB8)
	im.save_png(name)

func _ready():
	await get_tree().process_frame
	var args=OS.get_cmdline_user_args()
	var what=args[1]
	var folder=args[2]
	var seed_value=int(args[3]) if args.size()>3 else 3
	match what:
		"sheet":
			# One attack as a strip of pictures, from his right side and from in front, for whoever draws it:
			# --qa sheet FOLDER WEAPON WHICH (0..5 by Cut, 6 thrust, 7 lunge, 8..14 parries, 15 on guard; -1 all)
			await sheets(folder,int(args[3]),int(args[4]) if args.size()>4 else -1)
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
			for k in 3:
				game.menu.shown=k
				game.menu.open("books")
				await shot("%s/books_%d.png" % [folder,k])
				game.menu.shown=k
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
			button(MOUSE_BUTTON_LEFT,true); wait(62)
			await shot(folder+"/gather.png")
			button(MOUSE_BUTTON_LEFT,false); wait(14)
			await shot(folder+"/lunge.png")
			fresh_duel(seed_value); game.hud.show_help=false
			tap(KEY_W,true); wait(44); tap(KEY_W,false); wait(20)
			point_to(Vector2(130,-60)); wait(20)
			button(MOUSE_BUTTON_LEFT,true); wait(34)
			await shot(folder+"/ready.png")
			button(MOUSE_BUTTON_LEFT,false)
			for k in 4:
				wait(4)
				await shot("%s/strike_%d.png" % [folder,k])
		"looks":
			# What the player sees from each view as he draws back and strikes: --qa looks FOLDER [SEED] [WEAPON]
			alone=true
			game.setup.mine=int(args[4]) if args.size()>4 else 0
			for v in [0,3]:
				view=v
				for k in [2,3,5]:
					fresh_duel(seed_value); game.hud.show_help=false
					game.ask("place 1.75"); wait(40)
					point_at_side(k); wait(12)
					button(MOUSE_BUTTON_LEFT,true); wait(40)
					await shot("%s/look_%d_%d_0.png" % [folder,v,k])
					button(MOUSE_BUTTON_LEFT,false)
					for n in 3:
						wait(5)
						await shot("%s/look_%d_%d_%d.png" % [folder,v,k,n+1])
		"fouls":
			# Each foul as a strip of pictures: --qa fouls FOLDER WEAPON HIS
			alone=true
			plays=true
			game.setup.mine=int(args[3])
			game.setup.his=int(args[4])
			for f in range(1,7):
				var strip=[[],[]]
				for v in 2:
					view=10+v
					game.begin(false,3)
					Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.hud.visible=false
					words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
					game.ask("place %.2f" % (1.9 if f==3 else 1.35))
					if f==6: game.ask("drop")
					game.men[1].visible=v==0
					game.swords[1].visible=v==0
					for j in 40: game.advance(1./60.)
					game.follow(1.)
					var head=game.men[1].bone(4).origin
					var at=[head,game.men[1].bone(2).origin+Vector3(.12,-.2,0),game.men[1].bone(21).origin,head,head,game.swords[1].global_position,Vector3(0,.1,-.5)][f]
					words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 %.3f %.3f %.3f 0 0 0 1 %d 1" % [at.x,at.y,at.z,[0,1,2,3,1,5,2][f]]
					for k in 14:
						game.debt=0.
						game.state=game.ask("step 9 "+words)
						game.frame_state(.0375)
						game.follow(.1)
						await get_tree().process_frame
						await RenderingServer.frame_post_draw
						var im=get_viewport().get_texture().get_image()
						var h=im.get_height()
						im=im.get_region(Rect2i(int(im.get_width()*.5-h*.315),int(h*.17),int(h*.63),int(h*.75)))
						im.resize(252,300,Image.INTERPOLATE_LANCZOS)
						im.convert(Image.FORMAT_RGB8)
						strip[v].append(im)
				var all=Image.create(252*7,1200,false,Image.FORMAT_RGB8)
				for i in 14:
					for v in 2: all.blit_rect(strip[v][i],Rect2i(0,0,252,300),Vector2i(252*(i%7),600*(i/7)+300*v))
				all.save_png("%s/foul_%d.png" % [folder,f])
				print("foul ",f," ",game.state.m[0].fouled," him: ",game.state.m[1].doing)
		"clinch":
			# Each thing one can do body to body, as a strip from either side: --qa clinch FOLDER WEAPON HIS [ONLY]
			# (1 stab, 2 stab met by the pin, 3 throw, 4 throw at a man who tears loose, 5 tear loose, 6 a man without a sword stabs)
			alone=true
			plays=true
			game.setup.mine=int(args[3])
			game.setup.his=int(args[4])
			for f in range(1,7):
				if args.size()>5 and int(args[5])!=f: continue
				var strip=[[],[]]
				for v in 2:
					view=12+v
					game.begin(false,3)
					Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.hud.visible=false
					game.ask("practice")
					if f==6: game.ask("lose")
					game.ask("place 1.40")
					var o=func(act,hold,press,skips,fouls,which): return "0 0 0 0 0 0 0 %d 0 %d %d 0 0 0 0 0 0 0 %d 0 -1 %d %d 0" % [act,hold,press,skips,fouls,which]
					words=o.call(0,0,0,0,0,0)
					for j in (90 if f==6 else 40): game.advance(1./60.)
					game.follow(1.)
					for k in 28:
						# Taken hold of at 0.4 s or so; then what he does, at 0.75, and what the other does, at 0.95.
						words=o.call(0,0,0,0,1,5)
						if k>=10:
							if f in [1,2,6]: words=o.call(2,0,1,0,1,5)
							if f in [3,4]: words=o.call(0,0,0,0,2,1)
							if f==5: words=o.call(0,0,0,1,1,5)
						if k==14 and f==2: game.ask("answer 4")
						if k==13 and f==4: game.ask("answer 9")
						game.debt=0.
						game.state=game.ask("step 18 "+words)
						game.frame_state(.075)
						game.follow(.1)
						await get_tree().process_frame
						await RenderingServer.frame_post_draw
						var im=get_viewport().get_texture().get_image()
						var h=im.get_height()
						im=im.get_region(Rect2i(int(im.get_width()*.5-h*.36),int(h*.08),int(h*.72),int(h*.857)))
						im.resize(252,300,Image.INTERPOLATE_LANCZOS)
						im.convert(Image.FORMAT_RGB8)
						if k>=2 and k%2==0 or k in [15,17,19]: strip[v].append(im)
				var n=strip[0].size()
				var wide=8
				var all=Image.create(252*wide,1200,false,Image.FORMAT_RGB8)
				for i in mini(n,16):
					for v in 2: all.blit_rect(strip[v][i],Rect2i(0,0,252,300),Vector2i(252*(i%wide),600*(i/wide)+300*v))
				all.save_png("%s/clinch_%d.png" % [folder,f])
				print("clinch ",f," ",game.state.m[0].fouled," blood ",game.state.m[1].blood," dagger ",game.state.m[0].dagger[0])
		"locked":
			# What the player sees body to body, from each view he plays in: --qa locked FOLDER [WEAPON]
			alone=true
			game.setup.mine=int(args[3]) if args.size()>3 else 1
			for v in [0,3,1,2]:
				view=v
				for k in [0,1,4,3]:
					game.begin(false,3); game.hud.show_help=false; Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.ask("practice"); game.ask("place 1.4"); wait(30)
					tap(KEY_Q,true); tap(KEY_Q,false); wait(60)
					game.ask("answer %d" % k); wait([10,34,14,18][[0,1,4,3].find(k)])
					await shot("%s/locked_%d_%d.png" % [folder,v,k])
		"suffers":
			# What the player sees as each foul is done to him, and the end of a duel fought so: --qa suffers FOLDER
			alone=true
			view=0
			for f in [1,3,4,5]:
				fresh_duel(seed_value)
				game.hud.show_help=f==5
				game.ask("place %.2f" % (1.9 if f==3 else 1.4)); wait(20)
				game.ask("suffer %d" % f); wait(20)
				await shot("%s/suffer_%d.png" % [folder,f])
			tap(KEY_F,true); tap(KEY_F,false); wait(30)
			for k in 3: tap(KEY_E,true); tap(KEY_E,false); wait(70)
			game.state.over=game.state.t
			game.state.winner=0
			game.mode="over"
			game.menu.open("over")
			game.menu.judge()
			await shot(folder+"/suffer_end.png")
		"lessons":
			# Every lesson played as it asks, with a picture of each: --qa lessons FOLDER [ONLY, or -1; 13: only what a newcomer does wrong] [WEAPON]
			game.setup.learned=0
			if args.size()>4: game.setup.mine=int(args[4]); game.setup.his=int(args[4])
			var only=int(args[3]) if args.size()>3 else -1
			var bad=0
			game.menu.close()
			for i in game.lessons.ALL.size():
				if only>=0 and i!=only: continue
				game.lessons.begin(i)
				Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				view=0
				wait(30)
				await shot("%s/lesson_%02d.png" % [folder,i])
				var frames=await learn(i)
				bad+=check(int(game.setup.learned)>>i&1==1,"%d %s: learned in %.0f s" % [i+1,game.lessons.ALL[i].name,frames/60.])
			if only<0 or only>=game.lessons.ALL.size(): bad+=await clumsy()
			game.lessons.leave()
			game.begin(true); game.show_menu(); game.menu.open("learn")
			await shot(folder+"/learn.png")
			game.menu.open("learned")
			await shot(folder+"/learned.png")
			print("%d FAILED" % bad if bad else "all passed")
		"skip":
			# A skip forward and the lunge out of it, and one back, from the side; and the beat as the player sees it.
			alone=true
			view=2
			for part in ["in","back"]:
				fresh_duel(seed_value); game.hud.show_help=false
				if part=="in": tap(KEY_W,true)
				tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(1)
				tap(KEY_W,false)
				if part=="in": click_now()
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
				if k%50==20: click_now()
				wait(1)
				var mine=game.state.m[0].dead
				if mine: break
				if (game.hud.hits.size() or game.hud.heat>0.) and k>next and n<8:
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
			# Pointed at a side of him, the left button strikes there: with every weapon its own attack.
			for weapon in 3:
				game.setup.mine=weapon
				var made=[]
				for k in range(1,7):
					fresh_duel(seed_value)
					point_at_side(k); wait(12)
					button(MOUSE_BUTTON_LEFT,true); wait(20)
					var held=game.state.m[0].doing in ["raising","raised"]
					button(MOUSE_BUTTON_LEFT,false)
					if held and int(game.state.m[0].act)==1 and int(game.state.m[0].cut)==game.SIDES[k].cut and doings(120).has("striking"): made.append(game.called(0,game.SIDES[k].cut)[0])
				failed+=check(made.size()==6,"%s, by side: %s" % [game.SWORDS[weapon],", ".join(made)])
			game.setup.mine=0
			# Shown on one side and let go on another, it comes on the other; and it takes the time of a feint, not of two strokes.
			var fooled=[]
			for k in range(1,7):
				for early in [1,8]:
					fresh_duel(seed_value)
					var to=1+(k+2)%6
					point_at_side(k); wait(12)
					button(MOUSE_BUTTON_LEFT,true); wait(50)
					var first=int(game.state.m[0].cut)==game.SIDES[k].cut and game.state.m[0].doing=="raised"
					point_at_side(to); wait(early)
					button(MOUSE_BUTTON_LEFT,false)
					var n=0
					while game.state.m[0].doing!="striking" and n<60: wait(1); n+=1
					if not (first and n<26 and int(game.state.m[0].cut)==game.SIDES[to].cut): fooled.append([k,to,early,n])
			failed+=check(fooled.is_empty(),"shown on one side and let go on another, it comes on the other %s" % [fooled])
			# Only passed over, a side is not shown.
			fresh_duel(seed_value)
			point_at_side(2); wait(12)
			button(MOUSE_BUTTON_LEFT,true); wait(50)
			var before=int(game.state.m[0].press)
			point_at_side(1); wait(1); point_at_side(6); wait(12)
			failed+=check(int(game.state.m[0].press)==before+1,"a side passed over on the way is not shown")
			button(MOUSE_BUTTON_LEFT,false)
			# Struck out of it while he holds the button, he draws back again by himself.
			fresh_duel(seed_value)
			point_at_side(3); wait(12)
			button(MOUSE_BUTTON_LEFT,true); wait(400)
			button(MOUSE_BUTTON_LEFT,false); wait(3)
			failed+=check(game.state.m[0].doing in ["striking","raising","raised","recovering","on guard"],"held for ever, nothing sticks: %s" % game.state.m[0].doing)
			fresh_duel(seed_value)
			button(MOUSE_BUTTON_LEFT,true); wait(100)
			var kept=game.state.m[0].doing=="raised" and game.state.m[0].charge>.9
			button(MOUSE_BUTTON_LEFT,false); wait(3)
			failed+=check(kept and game.state.m[0].doing=="striking" and int(game.state.m[0].strong)==1,"a cut waited for is a strong one")
			# In his middle the same button thrusts; held a little longer it is a lunge, and longer still one with all he has.
			for t in [["let go at once",1,2,"striking"],["held a moment",52,3,"lunging"],["held long",90,3,"lunging"]]:
				fresh_duel(seed_value)
				point_at_side(0); wait(6)
				button(MOUSE_BUTTON_LEFT,true); wait(t[1]); button(MOUSE_BUTTON_LEFT,false)
				var seen=doings(60)
				failed+=check(seen.has(t[3]) and int(game.state.m[0].act)==t[2] and (t[1]<90 or game.state.m[0].charge>.9),"pointed at his middle and %s: %s" % [t[0],seen])
			# From a thrust over to a cut and back, as between any two sides.
			var over=[]
			for t in [[0,1],[1,0],[0,5]]:
				fresh_duel(seed_value)
				point_at_side(t[0]); wait(6)
				button(MOUSE_BUTTON_LEFT,true); wait(40); point_at_side(t[1]); wait(8)
				button(MOUSE_BUTTON_LEFT,false); wait(3)
				if int(game.state.m[0].act)==(2 if t[1]==0 else 1) and doings(40).has("striking"): over.append(t)
			failed+=check(over.size()==3,"from the thrust over to a side, and back %s" % [over])
			fresh_duel(seed_value)
			point_at_side(0)
			button(MOUSE_BUTTON_LEFT,true); wait(500)
			failed+=check(game.state.m[0].doing in ["on guard","raising","raised","recovering"],"held for ever, nothing sticks")
			button(MOUSE_BUTTON_LEFT,false)
			# Pressed and kept down, whenever it is, he draws back as soon as he can.
			var lost=[]
			for when in range(0,70,5):
				fresh_duel(seed_value)
				click()
				wait(when)
				point_at_side(0)
				button(MOUSE_BUTTON_LEFT,true); wait(75)
				if not (game.state.m[0].doing in ["raising","raised"]): lost.append(when)
				button(MOUSE_BUTTON_LEFT,false)
			failed+=check(lost.is_empty(),"no press is lost, in a stroke or after it %s" % [lost])
			# What no gentleman does.
			var played=[]
			for t in [[KEY_Q,7,0,1.45],[KEY_E,1,0,1.3],[KEY_E,4,1,1.3],[KEY_R,3,1,1.9],[KEY_F,2,5,1.3]]:
				fresh_duel(seed_value)
				game.ask("place %.2f" % t[3]); wait(10)
				if t[1]==4: point_to(game.camera.unproject_position(game.men[1].bone(4).origin)-game.get_viewport().get_visible_rect().size*.5)
				else: point_at_side(t[2])
				wait(4)
				tap(t[0],true); wait(26 if t[1]==7 else 16); tap(t[0],false)
				var m=game.state.m[1]
				var told={7:m.doing=="clinched",1:true,4:m.doing=="hurt",3:m.blind>0.,2:m.hobbled>0.}[t[1]]
				if int(game.state.m[0].fouled[t[1]])==1 and told: played.append(game.FOULS[t[1]])
			# Body to body, each of the four on its key; and what he keeps down goes on after it.
			var four=[]
			for what_now in ["stab","pin","throw","loose"]:
				fresh_duel(seed_value)
				game.ask("place 1.4"); wait(20); game.ask("suffer 5"); wait(54)
				var held=game.state.m[0].doing=="clinched"
				match what_now:
					"stab": button(MOUSE_BUTTON_LEFT,true)
					"pin": button(MOUSE_BUTTON_RIGHT,true)
					"throw": tap(KEY_E,true); tap(KEY_E,false)
					"loose": tap(KEY_SPACE,true); tap(KEY_SPACE,false)
				wait(4)
				var does_it=str(game.state.m[0].lock)==what_now
				# (Moving the mouse meanwhile changes nothing.)
				point_at_side(2); wait(4); point_at_side(5); wait(4)
				does_it=does_it and str(game.state.m[0].lock)==what_now
				var goes_on=doings(200)
				button(MOUSE_BUTTON_LEFT,false); button(MOUSE_BUTTON_RIGHT,false)
				var after={"stab":"raising","pin":"parrying","throw":"on guard","loose":"on guard"}[what_now]
				if held and does_it and goes_on.has(after): four.append(what_now)
				else: print("      ",what_now," held ",held," does it ",does_it," then ",goes_on)
			failed+=check(four.size()==4,"body to body, the four things on their keys, and the sword again after it: %s" % [four])
			# The dagger shown and given up for a throw; letting the button go does not draw it again.
			fresh_duel(seed_value)
			game.ask("place 1.4"); wait(20); game.ask("suffer 5"); wait(54)
			button(MOUSE_BUTTON_LEFT,true); wait(12); tap(KEY_E,true); tap(KEY_E,false); wait(4)
			button(MOUSE_BUTTON_LEFT,false); wait(3)
			var throws_now=str(game.state.m[0].lock)
			failed+=check(throws_now=="throw","the dagger shown, then the throw, and the button let go: %s" % throws_now)
			# A parry kept down through a foul of his own, or being held, is there again after it.
			var warded=[]
			for t in [KEY_E,KEY_F,KEY_R,KEY_Q,0]:
				fresh_duel(seed_value)
				game.ask("place 1.4"); point_at_side(3); wait(10)
				button(MOUSE_BUTTON_RIGHT,true); wait(20)
				if t: tap(t,true); tap(t,false)
				else: game.ask("suffer 5")
				wait(240)
				if game.state.m[0].doing=="parrying": warded.append(t)
				button(MOUSE_BUTTON_RIGHT,false)
			failed+=check(warded.size()==5,"a parry kept down is there again after any foul, his or mine: %s" % [warded])
			# His cursor kept on the other man's chest while he walks about him, a thrust stays a thrust.
			var kept_to=0
			for walk in [KEY_A,KEY_D,KEY_W,0]:
				fresh_duel(seed_value)
				point_at_side(0); wait(4)
				button(MOUSE_BUTTON_LEFT,true)
				if walk: tap(walk,true)
				var same=true
				for k in 45:
					wait(1); point_at_side(0)
					same=same and game.act==2
				if walk: tap(walk,false)
				button(MOUSE_BUTTON_LEFT,false)
				kept_to+=int(same)
			failed+=check(kept_to==4,"following him with the cursor, a thrust stays a thrust: %d of 4" % kept_to)
			failed+=check(played.size()==5,"the five fouls, each on its key: %s" % [played])
			fresh_duel(seed_value)
			game.ask("place 2.4"); wait(6)
			tap(KEY_R,true); tap(KEY_R,false); wait(60); tap(KEY_R,true); tap(KEY_R,false); wait(4)
			var none=game.state.m[0].refused
			tap(KEY_B,true); wait(60); tap(KEY_B,false); wait(4)
			failed+=check(none.begins_with("no dust") and int(game.state.m[0].dust)==1,"one handful, and another for kneeling")
			# With the left button down through a foul, he draws back again after it.
			fresh_duel(seed_value)
			game.ask("place 1.6"); point_at_side(3); wait(6)
			button(MOUSE_BUTTON_LEFT,true); wait(40)
			tap(KEY_E,true); tap(KEY_E,false); wait(3)
			var down=not game.state.m[0].doing in ["raising","raised"]
			var up_again=doings(70).has("raised")
			failed+=check(down and up_again,"a foul puts his stroke down, and with the button held he draws back again")
			button(MOUSE_BUTTON_LEFT,false)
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
			for part in [2,4]:
				fresh_duel(seed_value)
				tap(KEY_W,true)
				while game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>1.75 and game.state.t<1500: wait(1)
				tap(KEY_W,false); wait(20)
				point_to(game.camera.unproject_position(game.men[1].bone(part).origin)-game.get_viewport().get_visible_rect().size*.5)
				wait(20)
				click_now()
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
			point_at_side(0)
			tap(KEY_W,true); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(6)
			click_now(); tap(KEY_W,false)
			var ran=false
			for k in 60:
				wait(1)
				ran=ran or game.state.m[0].doing=="lunging" and int(game.state.m[0].running)==1
			failed+=check(ran,"W and Space, then R: a running lunge")
			fresh_duel(seed_value)
			point_at_side(0)
			button(MOUSE_BUTTON_LEFT,true); wait(40)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(4); button(MOUSE_BUTTON_LEFT,false); wait(60)
			failed+=check(game.state.m[0].doing=="on guard","a skip takes him out of what he is drawn back for")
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
					if k==20: click_now()
					wait(1)
					if game.hud.hits.size(): break
				told.append([game.hud.hits[0][1],game.hud.hits[0][2]] if game.hud.hits.size() else [0.,"nothing"])
			failed+=check(told[0][1].begins_with("Opening") and told[0][0]>=told[1][0],"aimed at the mark %.0f (%s), beside it %.0f (%s)" % [told[0][0],told[0][1],told[1][0],told[1][1]])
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
						click()
					else:
						point_at_side(0)
						button(MOUSE_BUTTON_LEFT,true)
						if what_now=="gather": wait(45)
						button(MOUSE_BUTTON_LEFT,false)
					var seen=doings(60)
					if not (seen.has("raising") or seen.has("lunging") or seen.has("striking")): gone_by.append([what_now,when])
			failed+=check(gone_by.is_empty(),"what is begun in a skip comes after it %s" % [gone_by])
			# Out of breath, Space takes nothing from him.
			fresh_duel(seed_value)
			for k in 6: tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(30)
			point_at_side(0); button(MOUSE_BUTTON_LEFT,true); wait(60)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(5)
			var keeps=game.state.m[0].doing=="raised"
			button(MOUSE_BUTTON_LEFT,false); wait(3)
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
			# The other man goes about; his hand is still: no feint he did not make.
			alone=false
			var unasked=0
			for k in 4:
				fresh_duel(seed_value+k)
				game.state.m[0].wind=1.
				point_to(game.foe+Vector2(12,-9)-game.get_viewport().get_visible_rect().size*.5); wait(2)
				button(MOUSE_BUTTON_LEFT,true); wait(2)
				var first=game.cut
				for j in 60:
					wait(1)
					if game.cut!=first: unasked+=1; break
				button(MOUSE_BUTTON_LEFT,false)
			failed+=check(unasked==0,"with the hand still he never goes over to another side: %d of 4 did" % unasked)
			alone=true
			# The left button kept down through a parry or a skip: he draws back again after it.
			var again=[]
			for way in ["parry","skip"]:
				fresh_duel(seed_value)
				button(MOUSE_BUTTON_LEFT,true); wait(30)
				if way=="parry": button(MOUSE_BUTTON_RIGHT,true); wait(12); button(MOUSE_BUTTON_RIGHT,false)
				else: tap(KEY_SPACE,true); tap(KEY_SPACE,false)
				wait(20)
				var up=doings(60)
				button(MOUSE_BUTTON_LEFT,false)
				if up.has("raised") and doings(30).has("striking"): again.append(way)
			failed+=check(again.size()==2,"the left button kept down, he draws back again after %s" % [again])
			fresh_duel(seed_value)
			button(MOUSE_BUTTON_LEFT,true); wait(40)
			tap(KEY_W,true); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(2); tap(KEY_W,false)
			button(MOUSE_BUTTON_LEFT,false)
			button(MOUSE_BUTTON_RIGHT,true); wait(50)
			failed+=check(game.state.m[0].doing=="parrying","a parry held since a skip was told is there after it")
			button(MOUSE_BUTTON_RIGHT,false)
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

func sheets(folder,weapon,which):
	alone=true
	plays=true
	game.setup.mine=weapon
	game.setup.his=0
	game.hud.visible=false
	for k in range(16) if which<0 else [which]:
		var strip=[[],[]]
		var names=[]
		for v in 2:
			view=10+v
			game.begin(false,3)
			Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			game.hud.visible=false
			words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
			var far=game.shapes.far[weapon][k] if k<8 else 2.6
			game.ask("place %.2f" % far)
			game.men[1].visible=v==0
			game.swords[1].visible=v==0
			for j in 30: game.advance(1./60.)
			game.follow(1.)
			var act=0 if k==15 else 4 if k>7 else 3 if k==7 else 2 if k==6 else 1
			var at=game.men[1].bone(4 if k==0 else 0 if k==5 else 2).origin
			words="0 0 0 0 0 0 0 %d %d %d 1 0 0 0 1 %.3f %.3f %.3f 0 0 0 0 0 0" % [act,k if k<6 else 6 if k<8 else (k-8)%7,1 if k>7 else 0,at.x,at.y,at.z]
			# Fourteen pictures: on the way up, held ready, and then every 1/40 s through the stroke.
			var takes=0
			while takes<14 and game.state.t<2000:
				game.debt=0.
				game.state=game.ask("step %d %s" % [6 if game.state.m[0].doing in ["striking","lunging"] else 24,words])
				game.frame_state(.025)
				game.follow(.1)
				await get_tree().process_frame
				await RenderingServer.frame_post_draw
				var im=get_viewport().get_texture().get_image()
				var h=im.get_height()
				im=im.get_region(Rect2i(int(im.get_width()*.5-h*.315),int(h*.17),int(h*.63),int(h*.75)))
				im.resize(252,300,Image.INTERPOLATE_LANCZOS)
				im.convert(Image.FORMAT_RGB8)
				strip[v].append(im)
				if v==0: names.append("%s %.2f" % [game.state.m[0].doing,game.state.m[0].through])
				takes+=1
				if k==15 and takes>1: break
				if k>7 and k<15 and takes>3: break
		var n=mini(strip[0].size(),strip[1].size())
		var wide=mini(n,7)
		var rows=ceili(n/7.)
		var all=Image.create(252*wide,600*rows,false,Image.FORMAT_RGB8)
		for i in n:
			for v in 2: all.blit_rect(strip[v][i],Rect2i(0,0,252,300),Vector2i(252*(i%7),600*(i/7)+300*v))
		all.save_png("%s/sheet_%d_%02d.png" % [folder,weapon,k])
		print("sheet_%d_%02d: %s; pictures: %s" % [weapon,k,game.called(0,k)[0] if k<8 else "",", ".join(names)])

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
func click_now():
	button(MOUSE_BUTTON_LEFT,true); button(MOUSE_BUTTON_LEFT,false)
func click():
	button(MOUSE_BUTTON_LEFT,true); wait(4); button(MOUSE_BUTTON_LEFT,false)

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
	button(MOUSE_BUTTON_LEFT,true); wait(8)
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
	button(MOUSE_BUTTON_LEFT,true); wait(8)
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
	failed+=shift_key(seed_value)
	view=1
	fresh_duel(seed_value)
	fresh_duel(seed_value)
	failed+=check(not game.men[0].parts[4].visible,"in his own eyes his head is hidden in the second duel too")
	view=0
	game.last_word={"0_4_1":99999}
	fresh_duel(seed_value)
	failed+=check(not game.last_word.has("0_4_1"),"what was said in the last duel is forgotten")
	return failed

# Shift does all that the right button does.
func shift_key(seed_value):
	var failed=0
	var wrong=[]
	for k in 7:
		fresh_duel(seed_value); wait(10)
		point_at_side(k)
		tap(KEY_SHIFT,true); wait(30)
		var m=game.state.m[0]
		var ok=m.doing=="parrying" and int(m.cut)==game.SIDES[k].parry
		tap(KEY_SHIFT,false); wait(60)
		if not ok or game.state.m[0].doing!="on guard": wrong.append(k)
	failed+=check(wrong.is_empty(),"Shift parries on each of the seven sides, and lets go %s" % [wrong])
	# It goes along to the side he points to, and walking on goes with it.
	fresh_duel(seed_value); wait(10)
	point_at_side(3); tap(KEY_SHIFT,true); tap(KEY_A,true); wait(20)
	point_at_side(5); wait(20)
	var m=game.state.m[0]
	failed+=check(m.doing=="parrying" and int(m.cut)==game.SIDES[5].parry,"held, the parry on Shift follows the cursor while he walks")
	tap(KEY_A,false); tap(KEY_SHIFT,false)
	fresh_duel(seed_value); wait(10)
	tap(KEY_SHIFT,true); wait(1); tap(KEY_SHIFT,false)
	failed+=check(doings(30).has("parrying"),"a quick tap of Shift is a parry")
	# Drawn back, he parries on Shift, and answers with the button still down.
	fresh_duel(seed_value); wait(10)
	point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(40)
	tap(KEY_SHIFT,true); wait(20)
	var wards=game.state.m[0].doing=="parrying"
	tap(KEY_SHIFT,false)
	var after=doings(60)
	button(MOUSE_BUTTON_LEFT,false)
	failed+=check(wards and after.has("raising"),"with left held, Shift parries, and let go he draws back again: %s" % [after])
	# With both down, one let go does not end it.
	fresh_duel(seed_value); wait(10)
	var right=func(down):
		var e=InputEventMouseButton.new()
		e.button_index=MOUSE_BUTTON_RIGHT
		e.pressed=down
		Input.parse_input_event(e)
		Input.flush_buffered_events()
	tap(KEY_SHIFT,true); wait(10); right.call(true); wait(10); right.call(false); wait(60)
	var stays=game.state.m[0].doing=="parrying"
	right.call(true); wait(10); tap(KEY_SHIFT,false); wait(60)
	stays=stays and game.state.m[0].doing=="parrying"
	right.call(false); wait(60)
	failed+=check(stays and game.state.m[0].doing=="on guard","Shift and the right button together: the parry lasts till both are up")
	# Body to body it pins.
	fresh_duel(seed_value)
	game.ask("place 1.4"); wait(20); game.ask("suffer 5"); wait(54)
	tap(KEY_SHIFT,true); wait(4)
	var pins=str(game.state.m[0].lock)
	tap(KEY_SHIFT,false)
	failed+=check(pins=="pin","body to body, Shift pins his arm: %s" % pins)
	return failed

# Does what a lesson asks for, till it is learned or a minute has gone.
func learn(i):
	var l=game.lessons
	var n=0
	var wards=false
	while l.on and l.at==i and l.done<=0. and n<3600:
		var m=game.state.m[0]
		var him=game.state.m[1]
		match i:
			0:
				tap(KEY_W,l.step==0)
				if l.step==1: tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(20); n+=20
			1:
				if m.doing=="on guard":
					point_at_side([3,5,1][l.step]); wait(4); button(MOUSE_BUTTON_LEFT,true); wait(8); button(MOUSE_BUTTON_LEFT,false); wait(60); n+=72
			2:
				if m.doing=="on guard":
					if l.step==1: wait(40); n+=40
					point_at_side(0); wait(4); button(MOUSE_BUTTON_LEFT,true); wait(4 if l.step==0 else 62); button(MOUSE_BUTTON_LEFT,false); wait(60); n+=72
			3,4:
				if game.hud.coming>=0: point_at_side(game.hud.coming)
				if game.hud.coming>=0 and not wards and him.doing=="raising" and him.through>.7: button(MOUSE_BUTTON_RIGHT,true); wards=true
				if m.open>0. and i==4:
					button(MOUSE_BUTTON_RIGHT,false); wards=false; point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(2); button(MOUSE_BUTTON_LEFT,false); wait(50); n+=52
				if game.hud.coming<0 and wards: button(MOUSE_BUTTON_RIGHT,false); wards=false
			5:
				if m.doing=="on guard":
					point_at_side(3); wait(4); button(MOUSE_BUTTON_LEFT,true); wait(40); point_at_side(5); wait(8); button(MOUSE_BUTTON_LEFT,false); wait(60); n+=112
			6:
				if game.hud.coming>=0: point_at_side(game.hud.coming)
				if game.hud.coming>=0 and not wards and him.doing in ["raising","striking"] and him.through>.6: button(MOUSE_BUTTON_RIGHT,true); wards=true
				if m.open>0. and wards and him.doing=="beaten": button(MOUSE_BUTTON_RIGHT,false); wards=false; point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(2); button(MOUSE_BUTTON_LEFT,false); n+=2
				if game.hud.coming<0 and wards: button(MOUSE_BUTTON_RIGHT,false); wards=false
			7:
				if m.doing=="on guard":
					point_at_side(0); tap(KEY_W,true); wait(1); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(8); tap(KEY_W,false)
					point_at_side(0); click_now(); wait(60); n+=70
			8:
				if m.doing=="on guard" and int(m.foul)==0 and float(m.unclinched)>2.5: tap(KEY_Q,true); tap(KEY_Q,false); wait(20); n+=20
				if m.doing=="clinched" and float(m.settled)>.1 and str(m.lock)=="":
					if l.step==1: tap(KEY_E,true); tap(KEY_E,false); wait(6); n+=6
					if l.step==2: button(MOUSE_BUTTON_LEFT,true); wait(4); button(MOUSE_BUTTON_LEFT,false); n+=4
			9:
				var k=KEY_F if l.step==1 else KEY_E
				if l.step==2: point_to(game.camera.unproject_position(game.men[1].bone(4).origin)-game.get_viewport().get_visible_rect().size*.5)
				else: point_at_side(0)
				wait(2); tap(k,true); tap(k,false); wait(70); n+=72
			10:
				if l.step==0: tap(KEY_R,true); tap(KEY_R,false); wait(40); n+=40
				tap(KEY_B,l.step==1)
			11:
				if m.doing=="clinched" and str(him.lock)!="":
					wait(20); n+=20
					match str(game.state.m[1].lock):
						"stab": button(MOUSE_BUTTON_RIGHT,true); wait(50); button(MOUSE_BUTTON_RIGHT,false); n+=50
						"throw": tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(20); n+=20
						"pin": tap(KEY_E,true); tap(KEY_E,false); wait(20); n+=20
			12: tap(KEY_G,true)
		wait(1); n+=1
		if OS.has_environment("SAY") and n%30==0: print(n," step ",l.step," said ",l.said," clock %.1f parried %.1f " % [l.clock,l.parried],him.doing," ",m.doing," act ",game.act," far %.2f" % l.far()," coming ",game.hud.coming," foul ",m.foul," dust ",m.dust)
	for k in [KEY_W,KEY_Q,KEY_B,KEY_G]: tap(k,false)
	button(MOUSE_BUTTON_LEFT,false)
	button(MOUSE_BUTTON_RIGHT,false)
	await get_tree().process_frame
	return n

# What a newcomer does wrong, and what he is told.
func clumsy():
	var l=game.lessons
	var bad=0
	var lesson=func(i): l.begin(i); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; wait(30)
	lesson.call(0); tap(KEY_W,true); wait(60); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(10); tap(KEY_W,false)
	bad+=check(l.at==0 and l.step==1 and l.said.contains("forward"),"a skip into him is no skip away: "+l.said)
	lesson.call(2); point_at_side(0); click(); wait(50); wait(60); point_at_side(0); button(MOUSE_BUTTON_LEFT,true); wait(12); button(MOUSE_BUTTON_LEFT,false); wait(60)
	bad+=check(l.step==1 and l.said.contains("till it says Lunge"),"let go too soon for the lunge: "+l.said)
	lesson.call(3); point_at_side(1); button(MOUSE_BUTTON_RIGHT,true); wait(300); button(MOUSE_BUTTON_RIGHT,false)
	bad+=check(l.step>0 or l.said!="","with the right button down from the start he is still struck at: "+l.said)
	lesson.call(5); point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(6); point_at_side(5); wait(6); button(MOUSE_BUTTON_LEFT,false); wait(70)
	bad+=check(l.step==0 and l.said.contains("Too quick"),"a feint too quick for him: "+l.said)
	lesson.call(5); point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(35); point_at_side(5); wait(12)
	var stays=game.hud.hint
	wait(20); stays=stays==5 and game.hud.hint==5
	button(MOUSE_BUTTON_LEFT,false)
	bad+=check(stays,"the mark stays on the second side")
	lesson.call(8); l.step=1; tap(KEY_Q,true); tap(KEY_Q,false); wait(210)
	bad+=check(l.step==1 and l.said.contains("Too long"),"he takes hold and then does nothing: "+l.said)
	lesson.call(11); wait(300)
	bad+=check(l.step==0 and l.said.contains("right button"),"he lets himself be stabbed: "+l.said)
	lesson.call(8); l.step=1; tap(KEY_Q,true); tap(KEY_Q,false); wait(48); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(40)
	bad+=check(l.step==1 and l.said.contains("tore loose"),"he tears loose where he was to throw: "+l.said)
	# Failed once, the last step of the twelfth comes again.
	lesson.call(11); l.step=2
	var taken=0
	var had=false
	for k in 900:
		wait(1)
		var now=game.state.m[0].doing=="clinched"
		if now and not had: taken+=1
		had=now
	bad+=check(taken>=2,"he does nothing against the pin, and is taken hold of again: %d times" % taken)
	var ran=0
	for held in [25,30,40]:
		lesson.call(7); point_at_side(0); tap(KEY_W,true); wait(held); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(2); point_at_side(0); click_now(); tap(KEY_W,false); wait(60)
		ran+=int(l.done>0. or l.at!=7)
	bad+=check(ran==3,"a running lunge from nearer than he need: %d of 3 strike him" % ran)
	# The exchange: not by striking and being struck; but with a hand that is a little late for its answers.
	lesson.call(6)
	for k in 40: point_at_side(0); click_now(); wait(12)
	bad+=check(l.at==6 and l.step==0,"an exchange he never parried in does not count: "+l.said)
	lesson.call(6)
	var n=0
	while n<1500 and l.at==6 and l.done<=0.:
		if game.hud.coming>=0:
			wait(18); n+=18; point_at_side(game.hud.coming); button(MOUSE_BUTTON_RIGHT,true)
			var k=0
			while k<120 and game.state.m[0].open<=0.: wait(1); k+=1
			wait(8); button(MOUSE_BUTTON_RIGHT,false); wait(3); point_at_side(0); click_now(); n+=k+11
		wait(1); n+=1
	bad+=check(l.at!=6 or l.done>0.,"a third of a second to see and a hand that lets go late is quick enough for six blows (%.0f s)" % (n/60.))
	game.setup.warns=false; game.setup.beats=false
	lesson.call(3); wait(170)
	bad+=check(game.hud.coming>=0,"the red mark is seen in its lesson though it is turned off")
	game.setup.warns=true; game.setup.beats=true
	return bad
