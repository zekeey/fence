extends Node3D
var stage=preload("res://view/stage.gd").new()
func _ready():
	add_child(stage)
	var core=ClassDB.instantiate("MisuraCore")
	var s=JSON.parse_string(core.call("run","N 0 0 2.68 3 0 999 0 0 0"))
	s=JSON.parse_string(core.call("run","A 50 2 0 0 1 1 1 0 0 0 1 2 1 1 0 0"))
	for i in [4,5]:
		stage.view(s,i,0)
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png(OS.get_environment("SHOT")+"/cam%d.png" % i)
	get_tree().quit()
