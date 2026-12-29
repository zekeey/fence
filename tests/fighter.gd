extends SceneTree
# Round trip the complete Blender template and a subdivided, painted head.
const Figure=preload("res://view/uniformed.gd")
const Model=preload("res://view/fighter_model.gd")
var failed=0

func check(ok,label):
	print(("PASS  " if ok else "FAIL  ")+label)
	if not ok: failed+=1

func _initialize():
	run.call_deferred()

func run():
	var dir=OS.get_cmdline_user_args()[0]
	var whole=Model.read(dir.path_join("whole.glb"))
	var head=Model.read(dir.path_join("player.glb"))
	var dense=Model.read(dir.path_join("opponent.glb"))
	check(whole.size()==31 and dense.size()==31 and head.keys()==["head"],"31 named objects and a head-only export")
	if failed:
		quit(1)
		return
	var core=ClassDB.instantiate("MisuraCore")
	core.run("start 0 0 1 3 2 0")
	var shapes=JSON.parse_string(core.run("shapes"))
	var player=Figure.new()
	var opponent=Figure.new()
	root.add_child(player)
	root.add_child(opponent)
	player.model=head
	opponent.model=whole
	player.build(shapes,0,Model.DRESS[0])
	opponent.build(shapes,1,Model.DRESS[1])
	var loaded=0
	for i in Figure.SEGS:
		var part=Model.PART_NAMES[i]
		for child in opponent.parts[i].get_children():
			if child in opponent.organs.inside: continue
			if child.name==part or child.name==Model.EXTRAS.get(part,""):
				if child.mesh==whole[child.name].mesh and child.transform==Transform3D.IDENTITY:
					loaded+=1
			else: check(false,"unexpected original mesh on "+part)
	check(loaded==31,"every piece uses its Blender mesh on the original pivot")
	opponent.model=dense
	opponent.build(shapes,1,Model.DRESS[1])
	var detailed=0
	for part in opponent.parts:
		for node in part.get_children():
			if dense.has(node.name) and node.mesh==dense[node.name].mesh: detailed+=1
	check(detailed==31,"the complete high-density model fits the same pivots")
	var skull=player.parts[Figure.HEAD]
	check(skull.has_node("head") and skull.get_child_count()==2 and player.parts[Figure.FINGERS_R].get_child_count()==4,"head replaced, original hair and fingers kept")
	if failed:
		quit(1)
		return
	var imported=skull.get_node("head")
	var skin=imported.get_active_material(0)
	var eyes=imported.get_active_material(1)
	check(imported.mesh.surface_get_array_len(0)>whole.head.mesh.surface_get_array_len(0)*4,"subdivision applied")
	check(skin.get_shader_parameter("base_map") is Texture2D and eyes.get_shader_parameter("base_map")==null,"texture stays on the painted slot")
	check(opponent.materials_of(Figure.THORAX).get_shader_parameter("tint")==Model.DRESS[1].jacket,"unchanged jacket follows the opponent palette")
	core.run("practice")
	core.run("bleed 4 0 .08 0")
	core.run("gape 0 .1 1")
	var state=JSON.parse_string(core.run("step 24 1"+" 0".repeat(23)))
	player.place(state.b)
	opponent.place(state.b)
	var p=state.m[0]
	var q=state.m[1]
	player.wound(p.wounds,state.t,1.)
	for i in 2:
		var mat=imported.get_active_material(i)
		check(mat.get_shader_parameter("holes")==1 and mat.get_shader_parameter("bleeds")==1,"wounds and bleeding reach "+["skin","eyes"][i])
	check(player.extras[Figure.HEAD][0].get_shader_parameter("holes")==1,"original hair follows the head cut")
	check(opponent.materials_of(Figure.HEAD).get_shader_parameter("holes")==null,"each fighter owns its wound state")
	var opened=opponent.wound(q.wounds,state.t,1.)
	opponent.organs.update(opened,q,.1,1.)
	check(opened and opponent.organs.inside[0].visible and opponent.extras[Figure.PELVIS][0].get_shader_parameter("holes")==1,"open belly reveals organs and cuts the imported belt")
	player.dressed(p)
	player.bandages(p,1.)
	player.hide_head(true)
	check(player.bands.has(Figure.HEAD) and not imported.is_visible_in_tree() and not player.bands[Figure.HEAD][0].is_visible_in_tree(),"first person hides head and linen")
	player.hide_head(false)
	player.wound([],state.t,0.)
	check(imported.is_visible_in_tree() and skin.get_shader_parameter("holes")==0 and eyes.get_shader_parameter("bleeds")==0,"visibility and clear skin return")
	var moved=head.head.duplicate()
	moved.origin+=Vector3.UP*.1
	player.model={"head":moved,"belt":whole.belt}
	player.build(shapes,0,Model.DRESS[0])
	check(not player.parts[Figure.HEAD].has_node("head") and player.parts[Figure.PELVIS].has_node("belt"),"a misplaced head falls back without losing the belt")
	check(Model.read(dir.path_join("missing.glb")).is_empty() and not Model.embedded("bad file".to_utf8_buffer()),"absent or broken file leaves the fighter alone")
	quit(1 if failed else 0)
