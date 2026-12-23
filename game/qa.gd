extends Node
# A scripted run for checks: plays or watches a duel at its own pace and saves
# pictures. godot --path game -- --qa WHAT FOLDER [SEED]
var game
var plays=false
var view=-1
var words="0 0 0 0 0 0 0 0 0 0 0 0"
func order(): return words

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
				if game.state.over>=0: break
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
