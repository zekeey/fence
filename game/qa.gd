extends Node
# A scripted run for checks: plays or watches a duel at its own pace and saves
# pictures. godot --audio-driver Dummy --path game -- --qa WHAT FOLDER [SEED]
# (It makes no sound: see main.gd.)
var game
var plays=false
var alone=false          # The other man stands still.
var was_him_=""
var view=-1
var close_up=1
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
	# (By force: a window that is covered by another is not drawn by itself.)
	RenderingServer.force_draw(false)
	var im=get_viewport().get_texture().get_image()
	if im==null: return      # (Without a window there is no picture.)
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
			# --qa sheet FOLDER WEAPON WHICH (0..5 by Cut, 6 thrust, 7 lunge, 8..14 parries, 15 on guard; -1 all; 1000 and more: a swing from so many degrees round, as he sees it)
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
		"tells":
			# What the player sees of each attack with the marks turned off: a row for every side, as it is drawn back, held and
			# let go: --qa tells FOLDER WEAPON
			await tells(folder,int(args[3]) if args.size()>3 else 0)
		"art":
			# Whether all that is drawn keeps to its budget and to the style: --qa art FOLDER (or tools/art.sh)
			get_tree().quit(await load("res://art/check.gd").new().run(game))
			return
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
			# Escape stops the duel, goes back from a page, and goes on again: one step for each press.
			game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.menu.close(); wait(5)
			var went=[]
			for k in 4:
				if k==1: game.menu.open("settings"); await get_tree().process_frame
				tap(KEY_ESCAPE,true); tap(KEY_ESCAPE,false)
				went.append([game.mode,game.menu.visible,game.menu.back_to])
				await get_tree().process_frame
			check(went[0]==["paused",true,"go on"] and went[1]==["paused",true,"go on"] and went[2][0]=="duel" and not went[2][1] and went[3][0]=="paused","Escape in the menu goes one step at a time: %s" % [went])
			# And a line changes what it says, with a click and with the arrows.
			game.menu.open("start")
			var old_=int(game.setup.his)
			var line_=game.menu.list.get_children().filter(func(c): return c is Button and c.text=="His sword")[0]
			line_.pressed.emit()
			var then_=int(game.setup.his)
			line_.grab_focus(); tap(KEY_LEFT,true); tap(KEY_LEFT,false)
			check(then_==(old_+1)%3 and int(game.setup.his)==old_ and line_.get_child(0).text==game.SWORDS[old_],"a click goes to the next sword, the arrow back again")
			for w in ["settings","learn","learned"]:
				game.menu.open(w)
				await shot("%s/%s.png" % [folder,w])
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
				if part[0]=="lunge": game.give(2)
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
			# Each foul as strips of pictures: both men from the side, what he sees who does it, and what he sees to whom it is
			# done: --qa fouls FOLDER WEAPON HIS [WHICH, or 0 for all] 
			# (Nothing is drawn but the pictures themselves. Every man is moved by game.advance and "step", never by a frame drawn.)
			RenderingServer.render_loop_enabled=false
			alone=true
			plays=true
			game.setup.mine=int(args[3])
			game.setup.his=int(args[4])
			var only=int(args[5]) if args.size()>5 else 0
			for f in ([only] if only>0 else range(1,7)):
				var strip=[[],[],[]]
				for v in 3:
					if v==2 and f>4: continue
					view=[12,0,0][v]
					game.begin(false,3)
					game.mode="duel"
					Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.hud.visible=false
					words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
					game.ask("place %.2f" % (1.9 if f==3 else 1.35))
					if f==6: game.ask("drop")
					for j in 40: game.advance(1./60.)
					game.follow(1.)
					var head=game.men[1].bone(4).origin
					var at=[head,game.men[1].bone(2).origin+Vector3(.12,-.2,0),game.men[1].bone(21).origin,head,head,game.swords[1].global_position,Vector3(0,.1,-.5)][f]
					if v==2: game.ask("suffer %d" % f)
					else: words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 %.3f %.3f %.3f 0 0 0 1 %d 1" % [at.x,at.y,at.z,[0,1,2,3,1,5,2][f]]
					for k in 16:
						for j in 4: game.advance(1./60.)
						# (Two frames of nothing, for what has moved to be told to the server that draws.)
						for j in 2: await get_tree().process_frame
						RenderingServer.force_draw(false)
						var im=get_viewport().get_texture().get_image()
						var h=im.get_height()
						im=im.get_region(Rect2i(int(im.get_width()*.5-h*.46),int(h*.12),int(h*.92),int(h*.85)))
						im.resize(325,300,Image.INTERPOLATE_LANCZOS)
						im.convert(Image.FORMAT_RGB8)
						strip[v].append(im)
				for v in 3:
					if strip[v].is_empty(): continue
					var all=Image.create(325*4,1200,false,Image.FORMAT_RGB8)
					for i in 16: all.blit_rect(strip[v][i],Rect2i(0,0,325,300),Vector2i(325*(i%4),300*(i/4)))
					all.save_png("%s/foul_%d_%s.png" % [folder,f,["side","mine","his"][v]])
				print("foul ",f," ",game.state.m[0].fouled," him: ",game.state.m[1].doing)
		"wards":
			# A parry held and taken round from side to side, a picture every 1/30 s, from his right and from in front: --qa wards FOLDER WEAPON
			alone=true
			plays=true
			game.setup.mine=int(args[3])
			var turns_=[[0,4,5],[1,3,5],[2,6,3],[0,2,1]]
			for f in turns_.size():
				var strip=[[],[]]
				for v in 2:
					view=10+v
					game.begin(false,3)
					Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.hud.visible=false
					words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
					game.ask("practice"); game.ask("place 4.2")
					game.men[1].visible=false
					game.swords[1].visible=false
					for j in 40: game.advance(1./60.)
					game.follow(1.)
					for k in 14:
						var c=turns_[f][mini(k/5,2)]
						words="0 0 0 0 0 0 0 4 %d 1 %d 0 0 0 0 0 0 0 0 0 0 0 0 0" % [c,mini(k/5,2)+1]
						game.debt=0.
						game.state=game.ask("step 8 %s" % words)
						game.frame_state(.0333)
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
				all.save_png("%s/ward_%d.png" % [folder,f])
		"opens":
			# Wounds from near by, as they open: --qa opens FOLDER [WEAPON]
			alone=true
			game.setup.his=int(args[3]) if args.size()>3 else 0
			view=14
			for f in 6:
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				game.hud.visible=false
				game.ask("practice"); game.ask("place 2.6"); wait(40)
				game.men[0].visible=false; game.swords[0].visible=false
				game.ask(["gape 0 .12 1","gape 1 -.35 1","gape 0 .3 0","gape 2 1.2 0","gape 3 .5 0","gape 4 .9 0"][f])
				close_up=[1,2,1,21,6,4][f]
				# (His sword arm out of the way.)
				game.swords[1].visible=false
				if f<3: for p in range(6,13): game.men[1].show_part(p,false)
				for k in 4:
					wait([4,50,120,200][k])
					await shot("%s/open_%d_%d.png" % [folder,f,k])
		"follows":
			# How far from the middle of the screen the other man gets as the player goes round him, in each view: --qa follows FOLDER
			alone=true
			var lost=0
			for by_hand in [false,true]:
				game.setup.faces=not by_hand
				for v in [0,1,3]:
					view=v
					var worst=0.
					for way in [KEY_A,KEY_D]:
						for near in [1.5,2.4]:
							game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
							game.ask("place %.2f" % near); wait(30)
							tap(way,true)
							for k in 300:
								wait(1)
								var him=game.men[1].bone(2).origin
								var off=1. if game.camera.is_position_behind(him) else absf(game.camera.unproject_position(him).x/game.get_viewport().get_visible_rect().size.x-.5)*2.
								worst=maxf(worst,off)
							tap(way,false)
					print("%s, %s: he gets %.0f %% of the way to the edge" % [game.VIEWS[v],"turning by hand" if by_hand else "facing him",minf(worst,9.)*100.])
					if not by_hand: lost+=check(worst<.62,"going round him he stays well in the picture")
			print("%d FAILED" % lost if lost else "all passed")
		"holds":
			# His free hand at each of his wounds, as he stands, parries, strikes and walks, from his right and from in front: --qa holds FOLDER WEAPON
			alone=true
			plays=true
			game.setup.mine=int(args[3])
			for f in 6:
				var strip=[[],[]]
				for v in 2:
					view=10+v
					game.begin(false,3)
					Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.hud.visible=false
					words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
					game.ask("practice"); game.ask("place 4.2")
					game.men[1].visible=false
					game.swords[1].visible=false
					for j in 40: game.advance(1./60.)
					game.follow(1.)
					game.ask("bleed %d %.2f .09 1" % [f,[-.05,.06,0,0,.03,.02][f]])
					for k in 14:
						# Stands; wards; stands; cuts; walks.
						var act_=[0,0,0,4,4,4,0,0,1,1,1,0,0,0][k]
						words="%s 0 0 0 0 0 0 %d %d %d %d 0 0 0 0 0 0 0 0 0 0 0 0 0" % ["1" if k>11 else "0",act_,3 if act_ else 0,int(act_==4 or act_==1 and k<9),[0,0,0,1,1,1,1,1,2,2,2,2,2,2][k]]
						game.debt=0.
						for part_ in 4:
							game.state=game.ask("step 12 %s" % words)
							game.frame_state(.05)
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
				all.save_png("%s/hold_%d.png" % [folder,f])
		"bouts":
			# A match of the computer's to first blood: as blood is drawn, and as each bout begins: --qa bouts FOLDER [SEED]
			game.setup.terms=1
			game.begin(true,seed_value); game.hud.visible=true; game.hud.show_help=false; game.menu.close(); game.demo=false; plays=true
			game.demo=true
			view=0
			var shot_=0
			var was_=-1
			for k in 60*150:
				game.advance(1./60.)
				var h=int(game.state.halted)
				if h>=0 and was_<0: wait(30); await shot("%s/bout_%02d_a.png" % [folder,shot_])
				if h<0 and was_>=0: wait(35); await shot("%s/bout_%02d_b.png" % [folder,shot_]); shot_+=1
				was_=int(game.state.halted)
				if game.state.over>=0: break
			game.menu.open("over")
			await shot(folder+"/end.png")
			print("won ",game.state.won," winner ",game.state.winner)
		"hurts":
			# What the player sees when he is hurt, and as he strikes at a man who is: --qa hurts FOLDER [WEAPON]
			alone=true
			game.setup.mine=int(args[3]) if args.size()>3 else 0
			for v in [0,3,1]:
				view=v
				for k in 3:
					game.begin(false,3); game.hud.show_help=false; Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
					game.ask("practice"); game.ask("place 1.7"); wait(30)
					if k==0: game.ask("hurt 0 1 1"); game.ask("hurt 5 2 0"); game.ask("he 1 3 0"); wait(20)
					if k==1: game.ask("hurt 0 2 0"); game.ask("hurt 1 1 0"); game.ask("he 1 4 0"); wait(20)
					if k==2:
						point_at_side(6); button(MOUSE_BUTTON_LEFT,true); wait(45); button(MOUSE_BUTTON_LEFT,false); wait(70)
						point_at_side(4); button(MOUSE_BUTTON_LEFT,true); wait(45)
					await shot("%s/hurt_%d_%d.png" % [folder,v,k])
					button(MOUSE_BUTTON_LEFT,false)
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
			for k in 3: tap(KEY_F,true); tap(KEY_F,false); wait(70)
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
		"aim":
			# Keep the same sector and change only the distance from the mark.
			alone=true
			game.setup.mine=0
			game.setup.his=0
			game.setup.terms=0
			game.hud.show_help=false
			var failed=0
			for v in ([0,1] if args.size()<4 else [int(args[3])]):
				view=v
				for k in 7:
					var hits=[]
					var parries=[]
					for on in [true,false]:
						game.setup.warns=v==0
						fresh_duel(seed_value)
						game.ask("practice")
						game.ask("place 1.60")
						wait(25)
						var line=game.SIDES[k].parry
						game.ask("he %d %d 0" % [2 if k==0 else 1,line])
						wait(18)
						var away=game.SIDES[k].way*(1.05 if on else 1.74)
						if not on and k==0: away=Vector2(.43,0)
						for t in 45:
							var at=game.hud.foe+Vector2(away.x,-away.y)*game.hud.ring
							point_to(at-get_viewport().get_visible_rect().size*.5)
							if t==0: button(MOUSE_BUTTON_RIGHT,true)
							wait(1)
							if t==7 and k==2 and v==0: await shot("%s/aim_%s.png" % [folder,on])
							if game.state.m[0].open>0. or game.state.m[0].doing=="hurt": break
						parries.append(game.state.m[0].open>0.)
						hits.append(game.state.m[0].doing=="hurt")
						button(MOUSE_BUTTON_RIGHT,false)
					failed+=check(parries==[true,false] and not hits[0],"camera %d side %d, on and off target, parries %s, hits %s" % [v,k,parries,hits])
			# The hand set on the mark as he begins, and then kept still: it holds, and a click while he parries answers from there.
			for v in ([0,1] if args.size()<4 else [int(args[3])]):
				var held_=[]
				var back_=[]
				for k in 7:
					game.setup.warns=true
					view=v
					fresh_duel(seed_value)
					game.ask("practice"); game.ask("place 1.75"); wait(25)
					game.ask("he %d %d 0" % [2 if k==0 else 1,game.SIDES[k].parry]); wait(3)
					var away=game.SIDES[k].way*1.05 if k else Vector2.ZERO
					point_to(game.hud.foe+Vector2(away.x,-away.y)*game.hud.ring-get_viewport().get_visible_rect().size*.5)
					tap(KEY_SHIFT,true)
					var met_=false
					var told_=false
					var side_=-1
					for t in 120:
						wait(1)
						if not told_ and game.state.m[1].through>.75: button(MOUSE_BUTTON_LEFT,true); button(MOUSE_BUTTON_LEFT,false); told_=true
						met_=met_ or game.state.m[0].open>0.
						if side_<0 and met_ and game.state.m[0].doing=="raising": side_=game.drawn_side
						if game.state.m[0].doing=="hurt": break
					tap(KEY_SHIFT,false)
					if not met_: held_.append(k)
					# (With his cursor in the middle, for a thrust, the button strikes from the side he pointed to last.)
					if side_!=k and (k>0 or side_<1): back_.append([k,side_])
				failed+=check(held_.is_empty() and back_.is_empty(),"camera %d, a still hand on the mark: not parried %s, answered from another side %s" % [v,held_,back_])
			print("%d FAILED" % failed if failed else "all passed")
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
			# Q thrusts at once; E held gathers a lunge, by three marks; before the first nothing comes of it.
			var powers_=[]
			for n in [-1,10,30,62,100]:
				fresh_duel(seed_value)
				game.ask("place 2.3"); point_at_side(0); wait(6)
				if n<0: strike_with_point()
				else: lunge(n)
				var seen=doings(70)
				powers_.append([n,int(game.state.m[0].power),"lunging" if seen.has("lunging") else "striking" if seen.has("striking") else "nothing"])
			failed+=check(powers_[0][2]=="striking" and powers_[1][2]=="nothing" and powers_[2].slice(1)==[1,"lunging"] and powers_[3].slice(1)==[2,"lunging"] and powers_[4].slice(1)==[3,"lunging"],"Q thrusts, E lunges by three marks: %s" % [powers_])
			fresh_duel(seed_value); point_at_side(0); wait(6)
			var q_=0
			strike_with_point()
			while not game.state.m[0].doing=="striking" and q_<60: wait(1); q_+=1
			failed+=check(q_<=14,"from Q till the thrust is on its way: %d frames" % q_)
			# Any way round him, and not only six.
			var ways_=[]
			for a in [20.,65.,110.,135.,160.,205.,235.,250.,290.,335.]:
				fresh_duel(seed_value)
				game.ask("place 1.6"); wait(40)
				var d_=Vector2(sin(deg_to_rad(a)),cos(deg_to_rad(a)))*1.05
				point_to(game.foe+Vector2(d_.x,-d_.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5); wait(8)
				button(MOUSE_BUTTON_LEFT,true); wait(8); button(MOUSE_BUTTON_LEFT,false); wait(2)
				if int(game.state.m[0].act)!=1 or game.ways_apart(float(game.state.m[0].way),deg_to_rad(a))>.12 or not doings(70).has("striking"): ways_.append([a,rad_to_deg(float(game.state.m[0].way))])
			failed+=check(ways_.is_empty(),"a swing comes from just where he points %s" % [ways_])
			# On his body the cursor says where, not from which way: a hand that is not still does not make another swing of it.
			var anew_=[]
			for spot_ in [Vector2(0,0),Vector2(.05,-.35),Vector2(0,-.6),Vector2(-.2,-.1)]:
				fresh_duel(seed_value)
				point_at_side(2); wait(6)
				point_to(game.foe+Vector2(spot_.x,-spot_.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5); wait(4)
				var told_=game.press
				button(MOUSE_BUTTON_LEFT,true)
				for k in 50: move(Vector2(3.*sin(k*1.7),3.*cos(k*2.3))); wait(1)
				if game.press!=told_+1 or game.ways_apart(float(game.state.m[0].way),PI*.27)>.2 or game.state.m[0].doing!="raised": anew_.append([spot_,game.press-told_,rad_to_deg(float(game.state.m[0].way))])
				button(MOUSE_BUTTON_LEFT,false)
			failed+=check(anew_.is_empty(),"held with the cursor on his body, one swing stays one swing %s" % [anew_])
			fresh_duel(seed_value)
			button(MOUSE_BUTTON_LEFT,true); wait(6)
			failed+=check(game.ways_apart(float(game.state.m[0].way),PI*.25)<.05,"before the hand has moved a swing comes from the upper right, not from below")
			button(MOUSE_BUTTON_LEFT,false)
			# Held, it goes round with his hand, and is not told anew.
			fresh_duel(seed_value)
			point_at_side(1); wait(8); button(MOUSE_BUTTON_LEFT,true); wait(40)
			var told_=game.press
			for a in range(4,76,3):
				var d_=Vector2(sin(deg_to_rad(a)),cos(deg_to_rad(a)))*1.05
				point_to(game.foe+Vector2(d_.x,-d_.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5); wait(2)
			wait(12)
			failed+=check(game.press==told_ and game.ways_apart(float(game.state.m[0].way),deg_to_rad(73))<.15 and game.state.m[0].doing=="raised","held, the swing goes round with the hand")
			button(MOUSE_BUTTON_LEFT,false)
			# Whatever else he does out of it has more in it, too.
			fresh_duel(seed_value)
			point_at_side(3); wait(6)
			tap(KEY_E,true); wait(26); click_now(); tap(KEY_E,false); wait(3)
			failed+=check(int(game.state.m[0].strong)==1 and int(game.state.m[0].cut)==game.SIDES[3].cut,"E and then the left button: a cut with all he has")
			fresh_duel(seed_value)
			point_at_side(3); wait(6)
			tap(KEY_E,true); wait(26); button(MOUSE_BUTTON_RIGHT,true); wait(3)
			failed+=check(int(game.state.m[0].braced)==1 and game.state.m[0].doing=="parrying","E and then the parry: he is braced for it")
			button(MOUSE_BUTTON_RIGHT,false); tap(KEY_E,false)
			# Held for ever it comes to an end of itself, and he can do everything after it.
			fresh_duel(seed_value)
			var from_=game.men[0].bone(4).origin.distance_to(game.men[1].bone(4).origin)
			tap(KEY_E,true); wait(24)
			var back_=game.men[0].bone(4).origin.distance_to(game.men[1].bone(4).origin)-from_
			wait(260)
			var ends=game.state.m[0].coil<0. and game.state.m[0].doing=="on guard"
			tap(KEY_E,false)
			failed+=check(ends and back_>.10,"drawing back takes his head %.2f m out of reach, and does not last for ever" % back_)
			# With the cursor in his middle a cut goes where it usually does, and does not glance.
			fresh_duel(seed_value)
			game.ask("place 1.65"); point_at_side(3); wait(6); point_at_side(0); wait(4); game.hud.hits=[]; click(); wait(60)
			failed+=check(game.hud.hits.size()>0 and not str(game.hud.hits[0][2]).contains("Glancing"),"struck with the cursor in his middle: %s" % [game.hud.hits])
			# In his middle the button strikes from the side he pointed to last: it never thrusts.
			fresh_duel(seed_value)
			point_at_side(5); wait(4); point_at_side(0); wait(4); click()
			failed+=check(int(game.state.m[0].act)==1,"the left button always strikes from a side")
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
			for t in [[KEY_F,1,0,1.3],[KEY_F,4,1,1.3],[KEY_R,3,1,1.9],[KEY_F,2,4,1.3]]:
				fresh_duel(seed_value)
				game.ask("place %.2f" % t[3]); wait(10)
				if t[1]==4: point_to(game.camera.unproject_position(game.men[1].bone(4).origin)-game.get_viewport().get_visible_rect().size*.5)
				else: point_at_side(t[2])
				wait(4)
				tap(t[0],true); wait(26); tap(t[0],false)
				var m=game.state.m[1]
				var told={1:true,4:m.doing=="hurt",3:m.blind>0.,2:m.hobbled>0.}[t[1]]
				if int(game.state.m[0].fouled[t[1]])==1 and told: played.append(game.FOULS[t[1]])
			# Of itself his free hand goes to the worst wound, an artery before a scratch, and away for what else it has to do.
			fresh_duel(seed_value)
			game.ask("practice"); game.ask("place 3.5"); game.ask("bleed 4 0 .02 0"); wait(50)
			var there=int(game.state.m[0].on_it)==1
			var first_=int(game.state.m[0].presses)
			game.ask("bleed 0 0 .13 1"); wait(60)
			var worse_=int(game.state.m[0].presses)!=first_ and int(game.state.m[0].on_it)==1
			tap(KEY_R,true); tap(KEY_R,false); wait(8)
			var throws_=int(game.state.m[0].on_it)==0
			wait(80)
			failed+=check(there and worse_ and throws_ and int(game.state.m[0].on_it)==1,"his free hand goes to the worst of his wounds, away to throw dust, and back: %s" % [[there,worse_,throws_,int(game.state.m[0].on_it)]])
			# To first blood: whoever is hit, the bout is the other's, and they begin again bound and in their places.
			game.setup.terms=1; game.setup.level=0; alone=false
			game.begin(false,5); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			var bouts_=0
			var linen=0
			var kept_=true
			var ignored_=false
			for k in 60*150:
				if game.state.m[0].doing=="on guard" and int(game.state.halted)<0:
					if game.hud.coming>=0 and game.state.m[1].through>.5: point_at_side(game.hud.coming); button(MOUSE_BUTTON_RIGHT,true); wait(26); button(MOUSE_BUTTON_RIGHT,false)
					elif k%70==0: point_at_side([6,1,3][k/70%3]); button(MOUSE_BUTTON_LEFT,true); wait(4); button(MOUSE_BUTTON_LEFT,false)
				tap(KEY_W,game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>1.7)
				# (Between two bouts he keeps the parry down, and asks for what is not to be done then.)
				if game.state.halted>=0 and game.state.t-game.state.halted>300:
					if not ignored_:
						var before_=[game.press,game.skip,game.foul]
						button(MOUSE_BUTTON_LEFT,true)
						tap(KEY_SPACE,true); tap(KEY_SPACE,false)
						tap(KEY_F,true); tap(KEY_F,false)
						ignored_=true
						failed+=check(before_==[game.press,game.skip,game.foul] and not game.left_down and game.leaping==0.,"a click, skip and shove during the halt do not queue up")
						button(MOUSE_BUTTON_LEFT,false)
					tap(KEY_SHIFT,true)
				wait(1)
				if int(game.state.bout)-1>bouts_:
					wait(6)
					kept_=kept_ and game.state.m[0].doing=="parrying"
					tap(KEY_SHIFT,false)
					bouts_=int(game.state.bout)-1
					linen=maxi(linen,game.men[0].bands.size()+game.men[1].bands.size())
					if not (game.state.m[0].armed and game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>2.9): print("      not in their places")
				if game.state.over>=0: break
			tap(KEY_W,false); tap(KEY_SHIFT,false)
			var won_=int(game.state.won[0])+int(game.state.won[1])
			failed+=check(game.state.over>=0 and (won_==6 or maxi(int(game.state.won[0]),int(game.state.won[1]))==4 or game.state.m[0].dead or game.state.m[1].dead) and linen>0 and kept_,"a parry held through the pause is there; to first blood: %d bouts, %d to %d, and linen on them after it" % [won_,int(game.state.won[0]),int(game.state.won[1])])
			game.setup.terms=0; game.setup.level=1; alone=true
			# The switch for blood: with it off nothing of an open belly is seen, nor blood anywhere; with it on it is.
			var shows=[]
			for on in [false,true]:
				game.setup.gore=on
				fresh_duel(seed_value)
				game.ask("practice"); game.ask("place 3."); wait(5); game.ask("gape 0 .1 1"); wait(200)
				var him=game.men[1]
				shows.append([him.organs.inside[0].visible,him.organs.loop.visible,int(him.materials_of(1).get_shader_parameter("holes"))>0,game.blood.air_next>0 or game.blood.quiet<60])
			failed+=check(shows==[[false,false,false,false],[true,true,true,true]],"the switch for blood turns all of it off, and on again: %s" % [shows])
			# Drawn back, the place it goes for is named, and it is hurt when it lands.
			var named=[]
			var elsewhere=[]
			for k in range(1,7):
				fresh_duel(seed_value)
				game.ask("place 1.6"); wait(20)
				point_at_side(k); button(MOUSE_BUTTON_LEFT,true); wait(50)
				var place=int(game.hud.goes_for)
				button(MOUSE_BUTTON_LEFT,false); wait(60)
				if int(game.state.m[1].hurt[place])>0: named.append(k)
				elif game.state.m[1].hurt.any(func(x): return x>0): elsewhere.append(k); print("      from ",k," it was to be ",game.HIS_PLACES[place],": ",game.state.m[1].hurt)
			failed+=check(named.size()>=3 and elsewhere.size()<=1,"the place that is named is the one that is hurt, unless his sword or his arm is in the way: %s, another %s" % [named,elsewhere])
			# A parry kept down through a foul of his own is there again after it.
			var warded=[]
			for t in [KEY_F,-KEY_F,KEY_R]:
				fresh_duel(seed_value)
				game.ask("place 1.4"); point_at_side(3 if t>0 else 4); wait(10)
				button(MOUSE_BUTTON_RIGHT,true); wait(20)
				tap(abs(t),true); tap(abs(t),false)
				wait(240)
				if game.state.m[0].doing=="parrying": warded.append(t)
				button(MOUSE_BUTTON_RIGHT,false)
			failed+=check(warded.size()==3,"a parry kept down is there again after any foul: %s" % [warded])
			failed+=check(played.size()==4,"the four fouls, each on its key: %s" % [played])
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
			tap(KEY_F,true); tap(KEY_F,false); wait(3)
			var down=not game.state.m[0].doing in ["raising","raised"]
			var does_=doings(110)
			var up_again=does_.has("raised")
			failed+=check(down and up_again,"a foul puts his stroke down, and with the button held he draws back again %s" % [does_])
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
				strike_with_point()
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
			strike_with_point(); tap(KEY_W,false)
			var ran=false
			for k in 60:
				wait(1)
				ran=ran or game.state.m[0].doing=="lunging" and int(game.state.m[0].running)==1
			failed+=check(ran,"W and Space, then Q: a running lunge")
			fresh_duel(seed_value)
			point_at_side(0)
			button(MOUSE_BUTTON_LEFT,true); wait(40)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(4); button(MOUSE_BUTTON_LEFT,false); wait(60)
			failed+=check(game.state.m[0].doing=="on guard","a skip takes him out of what he is drawn back for")
			# What is pointed at the mark on him tells the most; beside it no more than that.
			var told=[]
			for beside in [0.,34.]:
				fresh_duel(seed_value)
				tap(KEY_W,true)
				while game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>1.75 and game.state.t<1500: wait(1)
				tap(KEY_W,false); wait(40)
				game.hud.hits=[]
				for k in 90:
					point_to(game.hud.opening+Vector2(0,beside)-game.get_viewport().get_visible_rect().size*.5)
					if k==20: strike_with_point()
					wait(1)
					if game.hud.hits.size(): break
				told.append([game.hud.hits[0][1],game.hud.hits[0][2]] if game.hud.hits.size() else [0.,"nothing"])
			failed+=check(told[0][1].begins_with("Opening") and told[0][0]>=told[1][0]-1.,"aimed at the mark %.0f (%s), beside it %.0f (%s)" % [told[0][0],told[0][1],told[1][0],told[1][1]])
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
					elif what_now=="thrust": point_at_side(0); strike_with_point()
					else:
						button(MOUSE_BUTTON_LEFT,true); wait(45); button(MOUSE_BUTTON_LEFT,false)
					var seen=doings(60)
					if not (seen.has("raising") or seen.has("lunging") or seen.has("striking")): gone_by.append([what_now,when])
			failed+=check(gone_by.is_empty(),"what is begun in a skip comes after it %s" % [gone_by])
			# Out of breath, Space takes nothing from him.
			fresh_duel(seed_value)
			for k in 12: tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(26)
			point_at_side(0); button(MOUSE_BUTTON_LEFT,true); wait(60)
			tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(5)
			var keeps=game.state.m[0].doing=="raised"
			button(MOUSE_BUTTON_LEFT,false); wait(3)
			failed+=check(keeps and game.state.m[0].doing=="striking","a skip he has no breath for does not take his stroke from him: %s, %s" % [keeps,game.state.m[0].doing])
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
		"gore":
			# A duel of the computer's with sabres in which a belly is opened, and how it lies when it is over: --qa gore FOLDER [SEED]
			game.setup.mine=0; game.setup.his=0; game.setup.level=1
			game.begin(true,int(args[3]) if args.size()>3 else 4)
			game.men[0].hide_head(false)
			view=12
			var shots=0
			var open_at=-1
			for k in 60*90:
				game.advance(1./60.)
				for m in 2:
					if open_at<0 and game.state.m[m].bowel.size(): open_at=k; close_up=m
				if open_at<0 and k>60*25: break
				if open_at>=0 and (k-open_at) in [3,40,120,300,600]:
					view=[12,13,3,0][shots%4]
					for j in 6: game.follow(.2)
					await shot("%s/gore_%d.png" % [folder,shots]); shots+=1
				if game.state.over>=0 and game.state.t-game.state.over>240*2.8: break
			for v in [12,3]:
				view=v
				for j in 20: game.follow(.2)
				await shot("%s/gore_end_%d.png" % [folder,v])
		"grip":
			# The sword in his hand from near by, through one attack: from his right, from before him and from his left above, and as the
			# player sees it: --qa grip FOLDER WEAPON WHICH (as for sheet) [DRESS]
			await grips(folder,int(args[3]),int(args[4]),int(args[5]) if args.size()>5 else 0)
		"blood":
			# The blood, by itself: a cut, a thrust through him, an artery, a death, and the blood in one's own eye, in strips of
			# moments; then the wounds from near by: --qa blood FOLDER [VIEW]
			alone=true
			game.setup.dress=int(args[4]) if args.size()>4 else 0
			game.setup.gore=not (args.size()>6 and args[6]=="off")
			var v_=int(args[3]) if args.size()>3 else 0
			for scene_ in (["cut","thrust","artery","leg","dead"] if args.size()<6 or args[5]=="all" else [args[5]] if args[5]!="eye" else []):
				var began_=Time.get_ticks_msec()
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.hud.visible=false
				view=v_
				game.ask("practice"); game.ask("place 1.55"); wait(30)
				var strip_=Image.create(640*3,400*2,false,Image.FORMAT_RGB8)
				match scene_:
					"cut": game.ask("slash 2 .55 .05 0")
					"thrust": game.ask("slash 1 .0 .24 1")
					"artery": game.ask("slash 4 .3 .05 0 1")
					"leg": game.ask("slash 3 .4 .06 0 1")
					"dead":
						game.ask("slash 4 .2 .07 0 1"); game.ask("slash 2 -.5 .06 0"); game.ask("kill")
				if v_ in [12,13]: game.men[0].hide_head(false)
				game.tip_hard[0]=Vector3(-7,-3,0)
				if scene_!="dead" or true:
					game.state=game.ask("state")
					var w=game.state.m[1].wounds[0]
					game.happen([1,0,1,0,int(w[0]),int(w[1]),w[2],0,0,w[7],w[8],w[9],3])
				var n_=0
				for k in 200:
					game.advance(1./60.)
					if k in [3,8,16,36,80,190]:
						await get_tree().process_frame
						await RenderingServer.frame_post_draw
						var im=get_viewport().get_texture().get_image()
						im.convert(Image.FORMAT_RGB8)
						if k in [16,190]: im.save_png("%s/blood_%s_%d.png" % [folder,scene_,k])
						im.resize(640,400,Image.INTERPOLATE_LANCZOS)
						strip_.blit_rect(im,Rect2i(0,0,640,400),Vector2i(640*(n_%3),400*(n_/3)))
						n_+=1
				strip_.save_png("%s/strip_%s.png" % [folder,scene_])
				view=14; close_up={"cut":2,"thrust":1,"artery":4,"leg":21,"dead":2}[scene_]
				game.follow(1.)
				await shot("%s/near_%s.png" % [folder,scene_])
				print(scene_," %d ms" % (Time.get_ticks_msec()-began_))
			for much_ in ([1,3] if args.size()<6 or args[5] in ["all","eye"] else []):
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				view=v_
				game.ask("practice"); game.ask("hurt 0 %d 1" % much_); wait(40)
				await shot("%s/eye_%d.png" % [folder,much_])
		"dance":
			# Four turns of an exchange between two masters, a picture every twentieth of a second: --qa dance FOLDER WEAPON
			game.setup.mine=int(args[3]); game.setup.his=int(args[3]); game.setup.level=2
			var from_=-1
			for pass_ in 2:
				game.begin(true,11+int(args[3])); game.menu.close(); game.hud.visible=false
				var strip_=[]
				view=0 if pass_==0 else 10
				var was_=0; var began_=0
				for k in 60*90:
					game.advance(1./60.)
					var turns_=int(game.state.exchange[4])
					if pass_==0:
						if turns_==1 and was_!=1: began_=k
						if turns_>=5: from_=began_; break
						was_=turns_
					elif k>=from_-24:
						game.follow(1./60.)
						if (k-from_)%3==0:
							await get_tree().process_frame
							await RenderingServer.frame_post_draw
							var im=get_viewport().get_texture().get_image()
							var h=im.get_height()
							im=im.get_region(Rect2i(int(im.get_width()*.5-h*.46),int(h*.16),int(h*.92),int(h*.78)))
							im.resize(236,200,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
							strip_.append(im)
						if strip_.size()>=56: break
				if pass_==1:
					var all_=Image.create(236*8,200*7,false,Image.FORMAT_RGB8)
					for i in strip_.size(): all_.blit_rect(strip_[i],Rect2i(0,0,236,200),Vector2i(236*(i%8),200*(i/8)))
					all_.save_png(folder+"/dance.png")
			print("from ",from_)
		"dress":
			# Both costumes in a duel of the computer's, and each man cut open: --qa dress FOLDER
			for d in game.DRESSES.size():
				game.setup.dress=d
				alone=false
				game.begin(true,5); game.menu.close(); game.hud.visible=false
				for v in [0,2]:
					view=v
					wait(190)
					await shot("%s/%s_%d.png" % [folder,game.DRESSES[d],v])
				view=0
				alone=true
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				game.ask("practice"); game.ask("place 1.5"); wait(20)
				for g in ["gape 0 .12 1","gape 2 1.2 0","gape 3 .5 0"]: game.ask(g)
				wait(60)
				await shot("%s/%s_open.png" % [folder,game.DRESSES[d]])
			game.setup.dress=0
		"turns":
			# He shows one side and goes over to another: how the new mark lights up: --qa turns FOLDER
			alone=true
			game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.hud.show_help=false
			game.ask("practice"); game.ask("place 1.7"); wait(20)
			game.ask("he 1 3 0"); wait(14); await shot(folder+"/turn_0.png")
			game.ask("he 1 1 0"); wait(4); await shot(folder+"/turn_1.png")
			print("lit for %.2f s" % game.hud.turned)
		"marks":
			# How evenly the marks on the screen move, at 120 pictures a second: of each, how far off the straight way it is from
			# one picture to the next, in pixels: --qa marks FOLDER [VIEW]
			view=int(args[3]) if args.size()>3 else 0
			alone=false
			game.setup.level=2
			var log_={}
			var jumps_=[]
			for seed_ in 3:
				game.begin(false,30+seed_); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.hud.show_help=false
				var last_={}
				var held_=false
				for k in 120*14:
					# (He parries what comes, walks, and answers.)
					if game.hud.coming>=0 and not held_: point_at_side(game.hud.coming); tap(KEY_SHIFT,true); held_=true
					if held_ and game.state.m[0].open>0.: button(MOUSE_BUTTON_LEFT,true); button(MOUSE_BUTTON_LEFT,false)
					if game.hud.coming<0 and held_: tap(KEY_SHIFT,false); held_=false
					tap(KEY_W,game.men[0].bone(0).origin.distance_to(game.men[1].bone(0).origin)>1.9)
					game.advance(1./120.*(1.+.12*sin(k*1.7)))
					var now_={"ring":game.hud.foe,"ring's size":Vector2(game.hud.ring,0),"bar over him":game.hud.over_him,"aim":game.hud.cursor,"his chest itself":game.camera.unproject_position(game.men[1].bone(2).origin),"point of the sword":game.hud.tip,"opening":game.hud.opening}
					for q in now_:
						var h=last_.get(q,[])
						h.append(now_[q])
						if h.size()>3: h.pop_front()
						last_[q]=h
						if h.size()==3 and h[0].x>-900. and h[1].x>-900. and h[2].x>-900.:
							var off=(h[2]-2.*h[1]+h[0]).length()
							if not log_.has(q): log_[q]=[]
							log_[q].append(off)
							if q=="ring" and off>6.: jumps_.append("%s/%s %.0f" % [game.state.m[1].doing,was_him_,off])
					was_him_=game.state.m[1].doing
			for q in log_:
				var l=log_[q]; l.sort()
				var many=0
				for x in l: many+=int(x>3.)
				print("%-20s middle %.2f  one in twenty %.1f  one in a hundred %.1f  most %.0f; over 3 pixels in %.1f of 100 pictures" % [q,l[l.size()/2],l[int(l.size()*.95)],l[int(l.size()*.99)],l.back(),100.*many/l.size()])
			print("the ring jumps: ",jumps_.slice(0,24))
			check(log_["ring"].back()<20. and log_["bar over him"].back()<20. and log_["opening"][int(log_["opening"].size()*.99)]<25.,"the marks on him go with him and do not jump")
		"shown":
			# How many pictures a second really come to the screen, the window on top of all others: --qa shown FOLDER [FULL]
			get_window().always_on_top=true
			if args.size()>3 and int(args[3])==1: get_window().mode=Window.MODE_FULLSCREEN
			game.setup.level=2
			print("window %s, on the screen %s, of a screen %s, scale %.2f" % [get_window().size,DisplayServer.window_get_size(),DisplayServer.screen_get_size(),DisplayServer.screen_get_scale()])
			for d in game.DRESSES.size():
				game.setup.dress=d
				game.begin(true,21); game.menu.close(); game.hud.visible=true
				for part_ in (3 if d else 6):
					if OS.has_environment("TRY") and d==0:
						for m in game.men:
							if part_==1: m.visible=false
							if part_==2: m.visible=true; m.bones.process_mode=Node.PROCESS_MODE_DISABLED
							for n in m.find_children("*","MeshInstance3D",true,false):
								if part_==2 and n.skin!=null: n.skeleton=NodePath(""); n.skin=null
					var times_=[]
					var t0_=Time.get_ticks_usec()
					var last_=t0_
					while Time.get_ticks_usec()-t0_<3000000:
						await RenderingServer.frame_post_draw
						var now_=Time.get_ticks_usec()
						times_.append((now_-last_)/1000.)
						last_=now_
						if times_.back()>25.: print("   a hitch of %.0f ms, %.1f s in, %s" % [times_.back(),(now_-t0_)/1000000.+part_*3,[game.state.m[0].doing,game.state.m[1].doing,"sparks" if game.sparks.light.visible else ""]])
						if game.state.over>=0: game.begin(true,22)
						game.advance(minf(times_.back()/1000.,.05))
					times_.sort()
					print("%-8s %d: %3d pictures a second, the middle one %.1f ms, one in twenty over %.1f, one in a hundred over %.1f; %d triangles; window %s, screen at %.0f Hz" % [game.DRESSES[d],part_,times_.size()/3,times_[times_.size()/2],times_[int(times_.size()*.95)],times_[int(times_.size()*.99)],RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME),get_viewport().get_texture().get_size(),DisplayServer.screen_get_refresh_rate()])
			game.setup.dress=0
		"fps":
			# What a frame costs, all told, in each costume, and with this and that left out: --qa fps FOLDER [VIEW]
			# (Drawn by force: a window that is covered by another is not drawn at all, and seems to be quick.)
			alone=true
			view=int(args[3]) if args.size()>3 else 0
			await get_tree().process_frame
			await get_tree().process_frame
			for d in game.DRESSES.size():
				game.setup.dress=d
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.hud.show_help=false
				game.ask("practice"); game.ask("place 1.7"); wait(60)
				for k in 5: await get_tree().process_frame
				var sun_=game.court.find_children("*","DirectionalLight3D",true,false)
				for without in ["warming up","nothing left out","no hud","no ink","no shadows","no men","no swords","no court","no blood","no msaa","half size"]:
					game.hud.visible=without!="no hud"
					for m in game.men:
						m.visible=without!="no men"
						for n in m.find_children("*","MeshInstance3D",true,false):
							if n.material_override is ShaderMaterial and n.material_override.shader.resource_path.ends_with("ink.gdshader"): n.visible=without!="no ink"
					for l in sun_: l.shadow_enabled=without!="no shadows"
					for w in game.swords: w.visible=without!="no swords"
					game.court.visible=without!="no court"
					game.blood.visible=without!="no blood"
					get_viewport().msaa_3d=Viewport.MSAA_DISABLED if without=="no msaa" else Viewport.MSAA_4X
					get_viewport().scaling_3d_scale=.5 if without=="half size" else 1.
					# (A whole turn of the engine each time, or what is drawn flat over it would not be drawn anew and seem to cost nothing.)
					RenderingServer.render_loop_enabled=false
					for k in 3: game.advance(1./60.); await get_tree().process_frame; RenderingServer.force_draw(false)
					get_viewport().get_texture().get_image()
					var t0_=Time.get_ticks_usec()
					for k in 40: game.advance(1./60.); await get_tree().process_frame; RenderingServer.force_draw(false)
					get_viewport().get_texture().get_image()
					var all_=(Time.get_ticks_usec()-t0_)/40000.
					t0_=Time.get_ticks_usec()
					for k in 40: game.advance(1./60.); await get_tree().process_frame
					RenderingServer.render_loop_enabled=true
					print("%-8s %-16s %5.2f ms a frame, of it %.2f the game's own; %d triangles, %d draws, at %s" % [game.DRESSES[d],without,all_,(Time.get_ticks_usec()-t0_)/40000.,RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_PRIMITIVES_IN_FRAME),RenderingServer.get_rendering_info(RenderingServer.RENDERING_INFO_TOTAL_DRAW_CALLS_IN_FRAME),get_viewport().get_texture().get_size()])
			game.setup.dress=0
		"moment":
			# What is seen as he draws back, at the right moment, after the thrust, and with an artery open: --qa moment FOLDER [VIEW]
			alone=true
			view=int(args[3]) if args.size()>3 else 0
			var n_=0
			for t in [[16,false],[60,false],[100,true],[10,true]]:
				fresh_duel(4)
				game.hud.show_help=n_==0
				game.ask("place 2.1"); wait(6); point_at_side(0); wait(2)
				if n_==3:
					game.ask("practice")
					for q in [[0,1,0],[1,2,0],[3,3,0],[5,2,0]]: game.ask("hurt %d %d %d" % q)
					game.ask("bleed 2 0 .10 1"); wait(90)
				tap(KEY_E,true); wait(t[0])
				if t[1]: tap(KEY_E,false); wait(24)
				await shot("%s/moment_%d.png" % [folder,n_])
				tap(KEY_E,false)
				n_+=1
		"girth":
			# How much stouter he is drawn than the simulation has him, for each part, mm: --qa girth FOLDER
			fresh_duel(4)
			var man_=game.men[1]
			var all_=JSON.parse_string(game.core.run("shapes")).bodies
			var far_={}
			for name_ in man_.pieces:
				if name_ in ["drape"]: continue
				var a_=man_.pieces[name_][0].mesh.surface_get_arrays(0)
				for i in a_[Mesh.ARRAY_VERTEX].size():
					var seg_=-1
					for k in 4: if a_[Mesh.ARRAY_CUSTOM1][i*4+k]>.75: seg_=int(a_[Mesh.ARRAY_CUSTOM0][i*4+k])
					if seg_<0 or seg_>=29: continue
					var at_=a_[Mesh.ARRAY_VERTEX][i]-man_.centres[seg_]
					var least_=9.
					for c in all_[man_.first+seg_].shapes:
						var q_=Geometry3D.get_closest_point_to_segment(at_,Vector3(c[0],c[1],c[2]),Vector3(c[3],c[4],c[5]))
						least_=minf(least_,at_.distance_to(q_)-float(c[6]))
					if not far_.has(seg_): far_[seg_]=[]
					far_[seg_].append(least_*1000.)
			for seg_ in range(29):
				if not far_.has(seg_): continue
				far_[seg_].sort()
				var l_=far_[seg_]
				print("part %2d  half %5.0f  nine tenths %5.0f  most %5.0f  (%d)" % [seg_,l_[l_.size()/2],l_[l_.size()*9/10],l_[-1],l_.size()])
		"down":
			# A man thrown to the floor, and how he gets up: a picture every tenth of a second: --qa down FOLDER [VIEW] [HIS] [lost]
			# (With a fourth word his sword is beside him, and he takes it up.)
			alone=true
			view=int(args[3]) if args.size()>3 else 2
			game.setup.his=int(args[4]) if args.size()>4 else 1
			fresh_duel(4); game.hud.visible=false
			game.ask("practice"); game.ask("place 1.7"); wait(20)
			var who_=0 if args.size()>5 else 1
			if who_==0: game.ask("lose"); wait(4)
			game.ask("fell %d" % who_)
			if who_==0: tap(KEY_G,true)
			var all=Image.create(6*330,5*290,false,Image.FORMAT_RGB8)
			for i in 30:
				wait(5)
				await get_tree().process_frame
				RenderingServer.force_draw(false)
				var im=get_viewport().get_texture().get_image()
				var mid=game.camera.unproject_position(game.men[who_].bone(1).origin)*im.get_width()/get_viewport().get_visible_rect().size.x
				var h=im.get_height()*(.62 if view==2 else .66)
				# (Through his own eyes: all that he sees.)
				if view==1: h=im.get_height(); mid=Vector2(im.get_width()*.5,h*.5)
				im=im.get_region(Rect2i(int(mid.x-h*.569),int(mid.y-h*.5),int(h*1.138),int(h))); im.resize(330,290,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
				all.blit_rect(im,Rect2i(0,0,330,290),Vector2i(330*(i%6),290*(i/6)))
			all.save_png("%s/down.png" % folder)
		"skin":
			# What they wear as it is bent, written out for a look without a window: --qa skin FOLDER [SEED] [STEPS between] (needs no window)
			game.begin(true,int(args[3]) if args.size()>3 else 4)
			for k in 12:
				wait(int(args[4]) if args.size()>4 else 90)
				var f=FileAccess.open("%s/skin%02d.txt" % [folder,k],FileAccess.WRITE)
				for m in game.men:
					for name in m.pieces:
						var mesh=m.pieces[name][0].mesh.surface_get_arrays(0)
						var out=PackedStringArray()
						for i in mesh[Mesh.ARRAY_INDEX]:
							var v=mesh[Mesh.ARRAY_VERTEX][i]
							var at=Vector3.ZERO
							for q in 4:
								var b=int(mesh[Mesh.ARRAY_CUSTOM0][i*4+q])*3
								var p=Vector4(v.x,v.y,v.z,1.)
								at+=Vector3(m.rows[b].dot(p),m.rows[b+1].dot(p),m.rows[b+2].dot(p))*mesh[Mesh.ARRAY_CUSTOM1][i*4+q]
							at+=m.bones.position
							out.append("%.4f %.4f %.4f %d" % [at.x,at.y,at.z,int(mesh[Mesh.ARRAY_COLOR][i].r*16.)])
						f.store_line("\n".join(out))
				f.close()
			print("all passed")
		"drops":
			# How much blood there is: what one blow throws, and what an open artery does in ten seconds: --qa drops FOLDER (needs no window)
			alone=true
			fresh_duel(4)
			var b=game.blood
			var count=func(): return b.air_next
			var from_=b.air_next
			b.burst(Vector3(0,1.3,0),Vector3(0,0,1),Vector3(3,0,2),.8,true,1)
			print("a blow: %d drops" % (b.air_next-from_))
			for artery in [true,false]:
				var all=0
				var ml_=0.
				for k in 600:
					var was_=b.air_next
					b.bleed(777,Vector3(0,1.3,0),Vector3(0,0,1),.02 if artery else .003,1./60.,artery,false,.35+1.5*exp(-20.*pow(fmod(k/60.*1.4,1.)-.2,2.)),k/60.,1)
					all+=posmod(b.air_next-was_,b.MOST)
				for when in b.lands: for d in b.lands[when]: ml_+=d[3]
				b.lands.clear()
				print("%s, 10 s: %d drops, %.0f ml on the floor" % ["an artery" if artery else "a cut",all,ml_])
		"fours":
			# On hands and knees he is turned half about, a limb of his hurt: --qa fours FOLDER [VIEW] [LIMB, 0 right arm 1 left arm 2 right leg 3 left leg] [0..3]
			alone=true
			view=int(args[3]) if args.size()>3 else 3
			var limb_=int(args[4]) if args.size()>4 else 0
			var much_=int(args[5]) if args.size()>5 else 0
			fresh_duel(4); game.hud.visible=false
			game.ask("practice"); game.ask("place 2.6"); wait(10)
			game.ask("limb 0 %d %d 0" % [limb_,much_])
			game.ask("fell 0")
			for k in 300:
				wait(1)
				if float(game.state.m[0].rise)>=3.02: break
			tap(KEY_C,true); wait(6)
			game.ask("place 2.6 150")
			var all=Image.create(6*330,5*290,false,Image.FORMAT_RGB8)
			var from_=float(game.state.m[0].yaw)
			var turned_=[]
			for i in 30:
				# (Another window that opens takes the key away.)
				tap(KEY_C,true); wait(4)
				turned_.append(absf(wrapf(float(game.state.m[0].yaw)-from_,-PI,PI)))
				await get_tree().process_frame
				RenderingServer.force_draw(false)
				var im=get_viewport().get_texture().get_image()
				var mid=game.camera.unproject_position(game.men[0].bone(1).origin)*im.get_width()/get_viewport().get_visible_rect().size.x
				var h=im.get_height()*(.55 if view>1 else .8)
				im=im.get_region(Rect2i(int(mid.x-h*.569),int(mid.y-h*.5),int(h*1.138),int(h))); im.resize(330,290,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
				all.blit_rect(im,Rect2i(0,0,330,290),Vector2i(330*(i%6),290*(i/6)))
			var took_=0
			while took_<29 and turned_[took_]<.9*turned_[-1]: took_+=1
			print("limb %d hurt %d: turned %.0f deg, most of it in %.2f s, stage %.2f" % [limb_,much_,rad_to_deg(turned_[-1]),(took_+1)*4/60.,float(game.state.m[0].rise)])
			all.save_png("%s/fours.png" % folder)
		"limps":
			# On his feet with a hurt limb, sent to and fro: a picture every sixth of a second: --qa limps FOLDER [VIEW] [LIMB] [0..3]
			alone=true
			view=int(args[3]) if args.size()>3 else 2
			fresh_duel(4)
			game.ask("practice"); game.ask("place 3"); wait(10)
			game.ask("limb 0 %d %d %d" % [int(args[4]) if args.size()>4 else 2,int(args[5]) if args.size()>5 else 2,int(args[6]) if args.size()>6 else 0])
			var all=Image.create(6*330,5*290,false,Image.FORMAT_RGB8)
			for i in 30:
				for k in [KEY_W,KEY_S,KEY_D,KEY_A]: tap(k,k==[KEY_D,KEY_S,KEY_A,KEY_W][(i/4)%4])
				if i==13: tap(KEY_SPACE,true); tap(KEY_SPACE,false)
				wait(10)
				await get_tree().process_frame
				RenderingServer.force_draw(false)
				var im=get_viewport().get_texture().get_image()
				var mid=game.camera.unproject_position(game.men[0].bone(1).origin)*im.get_width()/get_viewport().get_visible_rect().size.x
				var h=im.get_height()*.72
				im=im.get_region(Rect2i(int(mid.x-h*.569),int(mid.y-h*.5),int(h*1.138),int(h))); im.resize(330,290,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
				all.blit_rect(im,Rect2i(0,0,330,290),Vector2i(330*(i%6),290*(i/6)))
			print("words: %s; gave %d" % [game.hud.my_words.text,int(game.state.m[0].gave)])
			all.save_png("%s/limps.png" % folder)
		"arms":
			# His arms and his sword in each of the strokes, his free hand at a wound: --qa arms FOLDER [VIEW] [HIS] [WOUND, 0 head .. 3 thigh]
			# One row for each stroke, from before he draws back to after it.
			alone=true
			view=int(args[3]) if args.size()>3 else 0
			game.setup.his=int(args[4]) if args.size()>4 else 1
			var all=Image.create(8*250,7*280,false,Image.FORMAT_RGB8)
			for cut_ in 7:
				fresh_duel(4); game.hud.visible=false
				game.ask("practice"); game.ask("place 1.9")
				game.ask("slash %d .2 .05 0 0 0" % (int(args[5]) if args.size()>5 else 0))
				wait(50)
				game.ask("he %d %d 0" % [2 if cut_==6 else 1,cut_])
				for i in 8:
					wait(8)
					await get_tree().process_frame
					RenderingServer.force_draw(false)
					var im=get_viewport().get_texture().get_image()
					var mid=game.camera.unproject_position(game.men[1].bone(2).origin)*im.get_width()/get_viewport().get_visible_rect().size.x
					var h=im.get_height()*.62
					im=im.get_region(Rect2i(int(mid.x-h*.446),int(mid.y-h*.5),int(h*.893),int(h))); im.resize(250,280,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
					all.blit_rect(im,Rect2i(0,0,250,280),Vector2i(250*i,280*cut_))
			all.save_png("%s/arms.png" % folder)
		"thrust":
			# A thrust of his own into the other man, or a full lunge, and what becomes of both: a picture every thirtieth of a second:
			# --qa thrust FOLDER [VIEW] [MINE] [quick, lunge or cut] [PART, as the bones go: 0 hips, 2 chest, 4 head]
			alone=true
			view=int(args[3]) if args.size()>3 else 2
			game.setup.mine=int(args[4]) if args.size()>4 else 1
			var how_=args[5] if args.size()>5 else "quick"
			var part_=int(args[6]) if args.size()>6 else 2
			fresh_duel(4); game.hud.visible=false
			game.ask("place %.2f" % (2.15 if how_=="lunge" else 1.72))
			for k in 20:
				point_to(game.camera.unproject_position(game.men[1].bone(part_).origin)-game.get_viewport().get_visible_rect().size*.5); wait(1)
			if how_=="lunge":
				tap(KEY_E,true)
				for k in 62: point_to(game.camera.unproject_position(game.men[1].bone(part_).origin)-game.get_viewport().get_visible_rect().size*.5); wait(1)
				tap(KEY_E,false)
			else:
				tap(KEY_Q,true); wait(8); tap(KEY_Q,false)
			wait(2)
			var all=Image.create(6*330,5*290,false,Image.FORMAT_RGB8)
			for i in 30:
				wait(2)
				await get_tree().process_frame
				RenderingServer.force_draw(false)
				var im=get_viewport().get_texture().get_image()
				var h=im.get_height()*(.74 if view==2 else .8)
				var mid=(game.camera.unproject_position(game.men[0].bone(1).origin)+game.camera.unproject_position(game.men[1].bone(1).origin))*.5*im.get_width()/get_viewport().get_visible_rect().size.x
				if view==1: h=im.get_height(); mid=Vector2(im.get_width()*.5,h*.5)
				im=im.get_region(Rect2i(int(mid.x-h*.569),int(mid.y-h*.5),int(h*1.138),int(h))); im.resize(330,290,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
				all.blit_rect(im,Rect2i(0,0,330,290),Vector2i(330*(i%6),290*(i/6)))
			all.save_png("%s/thrust.png" % folder)
		"solid":
			# Two swords that meet, and what becomes of them in the half second after: --qa solid FOLDER [VIEW] [MINE HIS]
			alone=false
			view=int(args[3]) if args.size()>3 else 2
			if args.size()>5: game.setup.mine=int(args[4]); game.setup.his=int(args[5])
			game.begin(true,21); game.menu.close(); game.hud.visible=false
			for n_ in 5:
				var blows_=int(game.state.exchange[0])
				for k in 1500:
					wait(1)
					if int(game.state.exchange[0])>blows_ or game.state.over>=0: break
					blows_=int(game.state.exchange[0])
				var all=Image.create(6*330,3*290,false,Image.FORMAT_RGB8)
				for i in 18:
					await get_tree().process_frame
					RenderingServer.force_draw(false)
					var im=get_viewport().get_texture().get_image()
					var h=im.get_height()
					im=im.get_region(Rect2i(int(im.get_width()*.5-h*.42),int(h*.14),int(h*.84),int(h*.74))); im.resize(330,290,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
					all.blit_rect(im,Rect2i(0,0,330,290),Vector2i(330*(i%6),290*(i/6)))
					wait(2)
				all.save_png("%s/solid_%d.png" % [folder,n_])
				wait(60)
		"display":
			# All that the display can say, each once: --qa display FOLDER [VIEW] [WEAPON]
			alone=true
			view=int(args[3]) if args.size()>3 else 0
			game.setup.mine=int(args[4]) if args.size()>4 else 0
			for n_ in ([int(OS.get_environment("ONLY"))] if OS.has_environment("ONLY") else range(14)):
				if n_==12: game.setup.terms=1
				fresh_duel(4)
				game.setup.terms=0
				game.hud.show_help=n_==13
				game.ask("practice"); game.ask("place 1.75"); wait(40); point_at_side(0); wait(3)
				match n_:
					1: game.ask("he 1 3 0"); wait(14)
					2,3,4:
						game.ask("he %d %d 0" % [[1,1],[1,2],[2,6]][n_-2])
						for k in 60:
							wait(1)
							if game.hud.coming>=0: point_at_side(game.hud.coming)
							if n_>2 and game.state.m[1].through>.5 and game.act!=4: tap(KEY_SHIFT,true)
							if game.hud.coming_near>=(1. if n_==2 else .9): break
					5:
						game.ask("he 1 3 0")
						for k in 90:
							wait(1)
							if game.hud.coming>=0: point_at_side(game.hud.coming)
							if game.state.m[1].through>.5 and game.act!=4: tap(KEY_SHIFT,true)
							if OS.has_environment("SAY"): await shot("%s/met_%02d.png" % [folder,k])
							if float(game.state.m[0].open)>0.: break
						for k in 16:
							wait(1)
							if OS.has_environment("SAY"): await shot("%s/then_%02d.png" % [folder,k])
					6: point_at_side(2); wait(2); button(MOUSE_BUTTON_LEFT,true); wait(14)
					7: point_at_side(5); wait(2); button(MOUSE_BUTTON_LEFT,true); wait(50)
					8: game.ask("place 2.1"); tap(KEY_E,true); wait(66)
					9: button(MOUSE_BUTTON_LEFT,true); wait(40); button(MOUSE_BUTTON_LEFT,false); wait(34)
					10:
						for q in [[0,1,0],[0,0,0],[1,4,1]]: game.ask("hurt %d %d %d" % q)
						game.ask("bleed 2 0 .10 1"); game.ask("blood 1 .7"); wait(60)
					11: game.ask("lose"); wait(20)
				await shot("%s/display_%02d.png" % [folder,n_])
				for k in [KEY_SHIFT,KEY_E]: tap(k,false)
				button(MOUSE_BUTTON_LEFT,false)
		"stuck":
			# His blade in the other man, from the blow till it is out: at the head, the shoulder, the leg, and a lunge; the last
			# of each row the death of him: --qa stuck FOLDER WEAPON [VIEW]
			alone=true
			game.setup.mine=int(args[3])
			for q_ in 5:
				var strip=[]
				view=int(args[4]) if args.size()>4 else 2
				fresh_duel(5)
				game.hud.show_help=false
				game.ask("place %.2f" % [1.6,1.6,1.5,2.1,1.6][q_]); wait(6)
				if q_==4: game.ask("blood 1 .46")
				var d_=[Vector2(0,1),Vector2(.9,.5),Vector2(.1,-1),Vector2.ZERO,Vector2(-.8,.6)][q_]*1.05
				point_to(game.foe+Vector2(d_.x,-d_.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5); wait(3)
				if q_==3: tap(KEY_E,true); wait(60); tap(KEY_E,false)
				else: button(MOUSE_BUTTON_LEFT,true); wait(40); button(MOUSE_BUTTON_LEFT,false)
				var n_=0
				while float(game.state.m[0].lodged)<=0. and n_<90: wait(1); n_+=1
				for k in 6:
					await get_tree().process_frame
					await RenderingServer.frame_post_draw
					var im=get_viewport().get_texture().get_image()
					var h=im.get_height()
					im=im.get_region(Rect2i(int(im.get_width()*.5-h*.45),int(h*.08),int(h*.9),int(h*.75)))
					im.resize(360,300,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
					strip.append(im)
					wait([3,4,5,8,30,0][k])
				var all=Image.create(1080,600,false,Image.FORMAT_RGB8)
				for i in 6: all.blit_rect(strip[i],Rect2i(0,0,360,300),Vector2i(360*(i%3),300*(i/3)))
				all.save_png("%s/stuck_%d.png" % [folder,q_])
		"gashes":
			# Wounds from near by, on the other man, without his hand on them: a cut to the bone of the head and one through it, the
			# chest and the belly cut and laid open, an arm, a leg, the neck, and a thrust: --qa gashes FOLDER [DRESS]
			alone=true
			game.setup.dress=int(args[3]) if args.size()>3 else 0
			for q_ in 9:
				view=14
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.mode="duel"; game.hud.visible=false
				game.ask("practice"); game.ask("place 2.6"); wait(40)
				game.men[0].visible=false; game.swords[0].visible=false; game.swords[1].visible=false
				game.ask(["slash 0 .9 .0105 0","slash 0 .9 .05 0","slash 2 .5 .045 0","slash 2 .25 .06 0 0 1","slash 1 .2 .03 0","slash 1 .1 .06 0 0 1","slash 3 .4 .05 0 1","slash 4 .3 .02 0 1","slash 2 0 .1 1"][q_])
				close_up=[4,4,2,2,1,1,21,3,2][q_]
				for p in range(6,21): game.men[1].show_part(p,false)
				for k in 2:
					wait([30,200][k]); await shot("%s/gash_%d_%d.png" % [folder,q_,k])
				view=17; game.follow(1.); await shot("%s/gash_%d_near.png" % [folder,q_])
		"steel":
			# A stroke and its parry from the side and from in front, every 1/80 s about the moment they meet: --qa steel FOLDER MINE HIS [SIDE]
			alone=true
			game.setup.mine=int(args[3]); game.setup.his=int(args[4]); game.setup.dress=0
			for k in (range(0,7) if args.size()<6 else [int(args[5])]):
				var strip=[]
				for v in 2:
					view=[2,0][v]
					fresh_duel(5); game.hud.visible=false
					game.ask("practice"); game.ask("place 1.65"); wait(20)
					game.ask("he %d %d 0" % [2 if k==0 else 1,game.SIDES[k].parry])
					var n_=0
					while game.state.m[1].through<.55 and n_<200: wait(1); n_+=1
					var away=game.SIDES[k].way*1.05
					point_to(game.foe+Vector2(away.x,-away.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5)
					tap(KEY_SHIFT,true)
					n_=0
					var kept_=[]
					while n_<160:
						# (Somebody may move the real mouse meanwhile.)
						point_to(game.foe+Vector2(away.x,-away.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5)
						game.advance(1./80.); n_+=1
						if game.state.m[0].open>0. or game.state.m[0].doing=="hurt" or game.state.m[1].doing in ["striking","lunging"]:
							if OS.has_environment("SAY"): print(k," ",v," ",game.state.m[0].doing," covered ",game.state.m[0].covered," his ",game.state.m[1].doing," %.2f mine cut %d way %.2f his cut %d way %.2f ring %s" % [game.state.m[1].through,int(game.state.m[0].cut),float(game.state.m[0].way),int(game.state.m[1].cut),float(game.state.m[1].way),game.ring_aim])
						else: continue
						await get_tree().process_frame
						await RenderingServer.frame_post_draw
						var im=get_viewport().get_texture().get_image()
						var h=im.get_height()
						im=im.get_region(Rect2i(int(im.get_width()*.5-h*.40),int(h*.12),int(h*.8),int(h*.66))); im.resize(364,300,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
						kept_.append(im)
						if game.state.m[0].open>0. or game.state.m[0].doing=="hurt": break
					tap(KEY_SHIFT,false)
					print("side %d: %s" % [k,"parried" if game.state.m[0].open>0. else game.state.m[0].doing])
					strip.append(kept_.slice(-5))
				var all=Image.create(364*5,600,false,Image.FORMAT_RGB8)
				for v in 2: for i in strip[v].size(): all.blit_rect(strip[v][i],Rect2i(0,0,364,300),Vector2i(364*i,300*v))
				all.save_png("%s/steel_%d.png" % [folder,k])
		"above":
			# What is seen from above, in the sun and in the shade, as he stands, strikes and parries: --qa above FOLDER [VIEW]
			alone=true
			game.setup.mine=2; game.setup.his=1
			for k in 4:
				view=int(args[3]) if args.size()>3 else 3
				fresh_duel(5); game.ask("practice")
				# (Driven back or on across the court first, into its dark side or its light one.)
				if k%2: tap(KEY_W,true); wait(150); tap(KEY_W,false)
				game.ask("place %.2f" % [1.65,1.65,2.2,1.4][k]); wait(40)
				if k==0: point_at_side(2); button(MOUSE_BUTTON_LEFT,true); wait(40)
				if k==1 or k==3:
					game.ask("he 1 %d 0" % [3,2][k/2])
					for t in 200:
						var away=game.SIDES[[4,2][k/2]].way*1.05
						for q in game.SIDES.size(): if game.SIDES[q].parry==[3,2][k/2]: away=game.SIDES[q].way*1.05
						point_to(game.foe+Vector2(away.x,-away.y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5)
						if t==30: tap(KEY_SHIFT,true)
						wait(1)
						if game.state.m[0].open>0.: break
				wait(1); await shot("%s/above_%d.png" % [folder,k])
				if k==2:
					# (Along the walls: the eye has to find room.)
					for side_ in [KEY_D,KEY_A]:
						tap(side_,true); wait(420); tap(side_,false); wait(40)
						await shot("%s/above_wall_%d.png" % [folder,int(side_==KEY_A)])
				tap(KEY_SHIFT,false); button(MOUSE_BUTTON_LEFT,false)
		"chest":
			# The player is struck in the chest, as it happens in a duel; what he sees of it, and from near by:
			# --qa chest FOLDER HIS_WEAPON [DRESS] [bare: his left arm is not drawn]
			alone=true
			game.setup.his=int(args[3]); game.setup.mine=1
			game.setup.dress=int(args[4]) if args.size()>4 else 0
			for q_ in 6:
				view=2
				fresh_duel(5)
				game.hud.show_help=false
				game.ask("place %.2f" % [1.65,1.65,1.6,1.7,2.1,1.65][q_]); wait(20)
				game.ask("practice")
				game.ask("slash_me %s" % ["2 .6 .03 0","2 .1 .045 0","2 -.6 .05 0 0 1","2 0 .07 1","2 0 .23 1","2 1.3 .06 0 0 1"][q_])
				wait(40)
				if args.size()>5: for p in range(14,21): game.men[0].show_part(p,false)
				await shot("%s/chest_%d_far.png" % [folder,q_])
				for v_ in 2:
					view=15+v_; game.follow(1.)
					await shot("%s/chest_%d_%d.png" % [folder,q_,v_])
				wait(200); view=15; game.follow(1.)
				await shot("%s/chest_%d_late.png" % [folder,q_])
		"press":
			# The left button pressed and held against the computer, by a hand that is not quite still, its cursor here and there on
			# him and beside him: how long till he is drawn back, from where, and how often he begins anew: --qa press FOLDER WEAPON
			game.setup.mine=int(args[3]); game.setup.his=2
			var rng_=RandomNumberGenerator.new(); rng_.seed=5
			for v in 3:
				for spot_ in [["untouched",null],["his chest",Vector2(0,0)],["just below",Vector2(.05,-.35)],["his belly",Vector2(0,-.6)],["his shoulder",Vector2(.5,.35)],["on the ring",Vector2(.75,.75)],["far out",Vector2(1.9,.8)]]:
					var told_=[]; var ways_=[]; var times_=[]
					for r_ in 12:
						view=v
						game.begin(false,10+r_); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.mode="duel"
						wait(70)
						if spot_[1]!=null: point_to(game.foe+Vector2(spot_[1].x,-spot_[1].y)*game.foe_ring-game.get_viewport().get_visible_rect().size*.5)
						wait(2)
						var k=0
						while not game.state.m[0].doing=="on guard" and k<200: wait(1); k+=1
						var press_=game.press
						button(MOUSE_BUTTON_LEFT,true)
						var from_=-1.
						var up_=-1
						for f in 90:
							move(Vector2(rng_.randfn(0.,2.),rng_.randfn(0.,2.))); wait(1)
							var m=game.state.m[0]
							if m.doing in ["hurt","beaten"]: break
							if from_<0. and m.doing=="raising": from_=float(m.way)
							if m.doing=="raised" and up_<0: up_=f+1
						told_.append(game.press-press_); ways_.append(int(rad_to_deg(from_))); times_.append(up_)
						button(MOUSE_BUTTON_LEFT,false)
					print("%-18s %-13s told %s  frames till drawn back %s  from %s" % [game.VIEWS[v],spot_[0],told_,times_,ways_])
		"stances":
			# How he stands with each wound, whole, hurt, badly, and as bad as can be; from before him and from his side: --qa stances FOLDER [WEAPON]
			alone=true
			plays=true
			words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
			game.setup.mine=int(args[3]) if args.size()>3 else 0
			var sheet_=Image.create(210*8,250*7,false,Image.FORMAT_RGB8)
			for place_ in 7:
				for much_ in 4:
					for v in 2:
						view=11 if v==0 else 10
						game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE; game.hud.visible=false
						game.ask("practice"); game.ask("place 4.5"); game.men[1].visible=false; game.swords[1].visible=false
						if place_<6: game.ask("hurt %d %d 0" % [place_,much_])
						elif much_>0:
							for p in 6: game.ask("hurt %d %d 0" % [p,much_])
						for k in 90: game.advance(1./60.)
						game.follow(1.)
						await get_tree().process_frame
						await RenderingServer.frame_post_draw
						var im=get_viewport().get_texture().get_image()
						var h=im.get_height()
						im=im.get_region(Rect2i(int(im.get_width()*.5-h*.34),int(h*.12),int(h*.68),int(h*.81)))
						im.resize(210,250,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
						sheet_.blit_rect(im,Rect2i(0,0,210,250),Vector2i(210*(much_*2+v),250*place_))
			sheet_.save_png(folder+"/stances.png")
		"reels":
			# The player's cut is parried: the ring that says when he can parry again, before and after: --qa reels FOLDER
			alone=true
			game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
			view=0
			game.ask("practice"); game.ask("place 1.6"); game.ask("ward 1"); wait(20)
			point_at_side(2); button(MOUSE_BUTTON_LEFT,true); wait(40); button(MOUSE_BUTTON_LEFT,false)
			for k in 60:
				wait(1)
				if float(game.state.m[0].wards)>=0.: break
			wait(7); await shot(folder+"/reel_0.png")
			print("ring at %.2f" % float(game.state.m[0].wards))
			for k in 60:
				wait(1)
				if float(game.state.m[0].wards)>=1.: break
			wait(2); await shot(folder+"/reel_1.png")
			print("ring at %.2f" % float(game.state.m[0].wards))
		"draws":
			# How long the window takes to draw two men, whole, then both cut open and bleeding: --qa draws FOLDER
			alone=true
			view=0
			for hurt in [0,1,2]:
				game.begin(false,3); Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
				game.ask("practice"); game.ask("place 1.5"); wait(30)
				if hurt==2: for g in ["slash 4 .3 .05 0 1","slash 3 .4 .06 0 1","slash 1 0 .2 1 1"]: game.ask(g)
				if hurt==1:
					for k in 2: for g in ["gape 0 .12 1","gape 1 -.35 1","gape 2 1.2 0","gape 3 .5 0","gape 4 .9 0"]: game.ask(g)
				wait(240)
				await get_tree().process_frame
				var t=Time.get_ticks_usec()
				for k in 60:
					game.advance(1./60.)
					RenderingServer.force_draw(false)
				get_viewport().get_texture().get_image()
				print("%s: %.2f ms a frame, all told" % [["whole","cut open","three arteries open"][hurt],(Time.get_ticks_usec()-t)/60000.])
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
	game.quit_game()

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
			var round_=deg_to_rad(k-1000) if k>=1000 else 0.
			var near_=[0,1,2,5,4,3,0][int(round(rad_to_deg(round_)/60.))] if k>=1000 else k
			var far=game.shapes.far[weapon][near_]-(.1 if k>=1000 else 0.) if near_<8 else 2.6
			game.ask("place %.2f" % far)
			game.men[1].visible=v==0
			game.swords[1].visible=v==0
			for j in 30: game.advance(1./60.)
			game.follow(1.)
			var act=1 if k>=1000 else 0 if k==15 else 4 if k>7 else 3 if k==7 else 2 if k==6 else 1
			var at=game.men[1].bone(4 if k==0 else 0 if k==5 else 2).origin
			words="0 0 0 0 0 0 0 %d %d %d 1 0 0 0 1 %.3f %.3f %.3f 0 0 0 0 0 0" % [act,k if k<6 else 6 if k<8 else (k-8)%7,1 if k>7 else 0,at.x,at.y,at.z]
			if k>=1000:
				at=game.men[1].bone(2).origin+game.men[0].bone(2).basis.x*sin(round_)*.22+Vector3.UP*cos(round_)*.30
				if absf(cos(round_))>.9: at=game.men[1].bone(4 if cos(round_)>0. else 0).origin
				words="0 0 0 0 0 0 0 1 %d 0 1 0 0 0 1 %.3f %.3f %.3f 0 0 0 0 0 0 99 0 %.4f" % [near_,at.x,at.y,at.z,round_]
			# Fourteen pictures: on the way up, held ready, and then every 1/40 s through the stroke.
			var takes=0
			while takes<14 and game.state.t<2000:
				game.debt=0.
				game.state=game.ask("step %d %s" % [6 if game.state.m[0].doing in ["striking","lunging"] else 12 if float(game.state.m[0].lodged)>0. else 24,words])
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
		print("sheet_%d_%02d: %s; pictures: %s" % [weapon,k,game.called(0,k)[0] if k<8 else str(k-1000) if k>=1000 else "",", ".join(names)])

func grips(folder,weapon,k,dress):
	alone=true
	plays=true
	game.setup.mine=weapon; game.setup.his=0; game.setup.dress=dress
	game.begin(false,3)
	Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
	game.hud.visible=false
	game.men[0].hide_head(false)
	words="0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0"
	game.ask("practice"); game.ask("place 4.5")
	game.men[1].visible=false; game.swords[1].visible=false
	view=10
	for j in 30: game.advance(1./60.)
	var act=0 if k==15 else 4 if k>7 else 3 if k==7 else 2 if k==6 else 1
	var ahead=Vector3(-sin(game.state.m[0].faces),0,-cos(game.state.m[0].faces))
	var right=Vector3(-ahead.z,0,ahead.x)
	var at=game.men[0].bone(2).origin+ahead*2.+Vector3.UP*(.3 if k==0 else -.4 if k==5 else 0.)
	words="0 0 0 0 0 0 0 %d %d %d 1 0 0 0 1 %.3f %.3f %.3f 0 0 0 0 0 0" % [act,k if k<6 else 6 if k<8 else (k-8)%7,1 if k>7 else 0,at.x,at.y,at.z]
	var pictures=[]
	while pictures.size()<8*4 and game.state.t<2000:
		game.debt=0.
		var strikes=game.state.m[0].doing in ["striking","lunging"]
		game.state=game.ask("step %d %s" % [10 if strikes else 24 if pictures.size()<8 else 6,words])
		game.frame_state(.025)
		if pictures.size()>=8 and not strikes and game.state.m[0].doing in ["raising","raised"]: continue
		var hand=game.men[0].bone(8).origin
		for v in 4:
			var from=[hand+right*.62+Vector3.UP*.12,hand+ahead*.66+right*.10+Vector3.UP*.06,hand-right*.45-ahead*.25+Vector3.UP*.42,Vector3.ZERO][v]
			if v<3:
				game.camera.global_position=from
				game.camera.look_at(hand+ahead*.02,Vector3.UP)
				game.camera.fov=50.
			else:
				var body=game.men[0].bone(2).origin
				game.camera.global_position=body+right*1.9+ahead*1.5+Vector3.UP*.3
				game.camera.look_at(body+ahead*.25+Vector3.UP*.05,Vector3.UP)
				game.camera.fov=50.
			await get_tree().process_frame
			await RenderingServer.frame_post_draw
			var im=get_viewport().get_texture().get_image()
			var h=im.get_height()
			im=im.get_region(Rect2i((im.get_width()-h)/2,0,h,h))
			im.resize(300,300,Image.INTERPOLATE_LANCZOS); im.convert(Image.FORMAT_RGB8)
			pictures.append(im)
		if k==15: break
	var n=pictures.size()/4
	var all=Image.create(300*n,1200,false,Image.FORMAT_RGB8)
	for i in n:
		for v in 4: all.blit_rect(pictures[i*4+v],Rect2i(0,0,300,300),Vector2i(300*i,300*v))
	all.save_png("%s/grip_%d_%02d.png" % [folder,weapon,k])

func tells(folder,weapon):
	alone=true
	plays=true
	game.setup.his=weapon
	game.setup.mine=weapon
	words="0 0 0 0 0 0 0 0 0 0 0 0 0.1 -0.3 0 0 0 0 0 0 0 0 0 0"
	const WIDE=230
	const HIGH=300
	var all=Image.create(WIDE*8,HIGH*7,false,Image.FORMAT_RGB8)
	for k in 7:
		game.begin(false,3)
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
		game.mode="duel"
		game.ask("practice")
		view=0
		game.hud.visible=false
		game.ask("place %.2f" % (game.shapes.far[weapon][k]+.15))
		for j in 40: game.advance(1./60.)
		game.follow(1.)
		game.ask("he %d %d 0" % [1 if k<6 else 2,k])
		var taken=0
		# At so much of the raising, and then so much of the stroke.
		for at in [["raising",.02],["raising",.25],["raising",.45],["raising",.65],["raising",.95],["striking",.25],["striking",.45],["striking",.60]]:
			for j in 400:
				var m=game.state.m[1]
				if m.doing==at[0] and m.through>=at[1] or at[0]=="raising" and m.doing in ["raised","striking"]: break
				game.debt=0.
				game.state=game.ask("step 2 "+words)
				game.frame_state(2./240.)
				game.follow(2./240.)
			await get_tree().process_frame
			await RenderingServer.frame_post_draw
			var im=get_viewport().get_texture().get_image()
			var h=im.get_height()
			var on=game.camera.unproject_position(game.men[1].bone(2).origin)*h/get_viewport().get_visible_rect().size.y
			var tall=h*.66
			var wide=tall*WIDE/HIGH
			im=im.get_region(Rect2i(int(clampf(on.x-wide*.5,0,im.get_width()-wide)),int(clampf(on.y-tall*.45,0,h-tall)),int(wide),int(tall)))
			im.resize(WIDE,HIGH,Image.INTERPOLATE_LANCZOS)
			im.convert(Image.FORMAT_RGB8)
			all.blit_rect(im,Rect2i(0,0,WIDE,HIGH),Vector2i(WIDE*taken,HIGH*k))
			taken+=1
	all.save_png("%s/tells_%d.png" % [folder,weapon])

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
func strike_with_point():
	tap(KEY_Q,true); tap(KEY_Q,false)

# A lunge, gathered for so many frames.
func lunge(n):
	tap(KEY_E,true); wait(n); tap(KEY_E,false)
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
	# His answer told while he still parries goes off as the blades meet, and the parry stands.
	var answered_=[]
	for how in 4:
		fresh_duel(seed_value)
		game.ask("practice"); game.ask("place 1.6"); wait(20)
		game.ask("he 1 %d 0" % [3,1,4,2][how])
		for k in 200:
			wait(1)
			if game.hud.coming>=0 and game.state.m[1].through>.45: break
		if how==3: point_at_side(game.hud.coming); button(MOUSE_BUTTON_LEFT,true)
		point_at_side(game.hud.coming); tap(KEY_SHIFT,true); wait([3,10,14,3][how])
		if how<3: button(MOUSE_BUTTON_LEFT,true); wait(3); button(MOUSE_BUTTON_LEFT,false)
		var hurt_=false
		var struck_=false
		for k in 90:
			wait(1)
			hurt_=hurt_ or game.state.m[0].doing=="hurt"
			if how==3 and game.state.m[0].doing=="raised": button(MOUSE_BUTTON_LEFT,false)
			struck_=struck_ or game.state.m[0].doing in ["striking","lunging"]
		tap(KEY_SHIFT,false); button(MOUSE_BUTTON_LEFT,false); wait(20)
		answered_.append([not hurt_,struck_])
	failed+=check(answered_.all(func(q): return q[0] and q[1]),"told while he parries, his answer goes off as the blades meet %s" % [answered_])
	fresh_duel(seed_value)
	game.ask("practice"); game.ask("place 3.5"); game.ask("bleed 0 0 .08 0"); wait(50)
	var at_it=int(game.state.m[0].on_it)==1
	tap(KEY_SHIFT,true); wait(8)
	var goes_first=game.state.m[0].doing=="parrying"
	tap(KEY_SHIFT,false)
	failed+=check(at_it and goes_first,"a hand at a wound, Shift parries at once")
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
					point_at_side([3,1,4][l.step]); wait(4); button(MOUSE_BUTTON_LEFT,true); wait(8); button(MOUSE_BUTTON_LEFT,false); wait(60); n+=72
			2:
				if m.doing=="on guard":
					if l.step>0: wait(40); n+=40
					point_at_side(0); wait(4)
					if l.step==0: strike_with_point()
					else: lunge(27 if l.step==1 else 60); n+=60
					wait(70); n+=76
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
					point_at_side(0); strike_with_point(); wait(60); n+=70
			8:
				if m.doing=="on guard":
					point_at_side([6,1,3,4][(l.step+int(n>900))%4]); wait(4); button(MOUSE_BUTTON_LEFT,true); wait(8); button(MOUSE_BUTTON_LEFT,false); wait(60); n+=72
			9:
				var k=KEY_F
				if l.step==2: point_to(game.camera.unproject_position(game.men[1].bone(4).origin)-game.get_viewport().get_visible_rect().size*.5)
				else: point_at_side(4 if l.step==1 else 0)
				wait(2); tap(k,true); tap(k,false); wait(70); n+=72
			10:
				if l.step==0: tap(KEY_R,true); tap(KEY_R,false); wait(40); n+=40
				tap(KEY_B,l.step==1)
			11: tap(KEY_G,true)
		wait(1); n+=1
		if OS.has_environment("SAY") and n%30==0: print(n," step ",l.step," said ",l.said," clock %.1f parried %.1f " % [l.clock,l.parried],him.doing," ",m.doing," act ",game.act," far %.2f" % l.far()," coming ",game.hud.coming," foul ",m.foul," dust ",m.dust)
	for k in [KEY_W,KEY_E,KEY_B,KEY_G]: tap(k,false)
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
	lesson.call(2); point_at_side(0); strike_with_point(); wait(110); point_at_side(0); strike_with_point(); wait(80)
	bad+=check(l.step==1 and l.said.contains("Hold E"),"Q where the lunge is wanted: "+l.said)
	lesson.call(3); point_at_side(1); button(MOUSE_BUTTON_RIGHT,true); wait(300); button(MOUSE_BUTTON_RIGHT,false)
	bad+=check(l.step>0 or l.said!="","with the right button down from the start he is still struck at: "+l.said)
	lesson.call(5); point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(6); point_at_side(5); wait(6); button(MOUSE_BUTTON_LEFT,false); wait(70)
	bad+=check(l.step==0 and l.said.contains("Too quick"),"a feint too quick for him: "+l.said)
	lesson.call(5); point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(35); point_at_side(5); wait(12)
	var stays=game.hud.hint
	wait(20); stays=stays==5 and game.hud.hint==5
	button(MOUSE_BUTTON_LEFT,false)
	bad+=check(stays,"the mark stays on the second side")
	lesson.call(8); point_at_side(3); button(MOUSE_BUTTON_LEFT,true); wait(8); button(MOUSE_BUTTON_LEFT,false); wait(70)
	bad+=check(l.step==0 and l.said.contains("upper left"),"the wrong place wounded: "+l.said)
	var ran=0
	for held in [25,30,40]:
		lesson.call(7); point_at_side(0); tap(KEY_W,true); wait(held); tap(KEY_SPACE,true); tap(KEY_SPACE,false); wait(2); point_at_side(0); strike_with_point(); tap(KEY_W,false); wait(60)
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
