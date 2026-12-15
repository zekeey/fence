extends Node3D
var core
var input=preload("res://input.gd").new()
var scene=preload("res://view/plain.gd").new()
var elapsed=0.
var hud=Label.new()
var state
var capture=0

func _ready():
	core=ClassDB.instantiate("MisuraCore")
	add_child(scene)
	add_child(hud)
	hud.position=Vector2(25,18)
	Input.use_accumulated_input=false
	reset()

func reset():
	Input.mouse_mode=Input.MOUSE_MODE_CAPTURED
	state=JSON.parse_string(core.call("run","N 0 5 3.9 3 0 42 0 0 0"))
	input.flush()

func _input(e):
	match input.ingest(e):
		10: reset()
		15: get_tree().quit()

func _process(delta):
	elapsed+=minf(delta,.15)*240
	var n=int(elapsed)
	elapsed-=n
	if "--shot" in OS.get_cmdline_user_args():
		n=24
		capture+=1
		if capture==1:
			input.send(1)
		if capture==13:
			input.send(1,0)
	if n>0:
		state=JSON.parse_string(core.call("run",input.pack(n)))
		scene.show_frame(state)
		hud.text="MISURA    /    01     •     W A S D    Move      Mouse    Steer      LMB    Fine      E / Q    Extend / Draw      RMB    Lunge      R    Reset      Esc    Quit\n\n%d   /   %d          Contact   %.3f s        Events   %d" % [state.p[0].win,state.p[1].win,state.bind/240.,state.cues]
	if capture==15:
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png(OS.get_environment("SHOT"))
		get_tree().quit()
