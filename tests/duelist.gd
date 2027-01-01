extends SceneTree
# Exercise the shipped GLB without picking up an artist's local overrides.
const Model=preload("res://view/fighter_model.gd")
const Figure=preload("res://view/uniformed.gd")
var failed=false

func check(ok,label):
	print(("PASS  " if ok else "FAIL  ")+label)
	if not ok: failed=true

func _initialize():
	run.call_deferred()

func run():
	var args=OS.get_cmdline_user_args()
	var path=args[0] if args.size() and args[0].ends_with(".glb") else Model.DEFAULT_FILE
	var models=Model.load_fighters("res://art/fighters",path)
	if "--classic-fighters" in OS.get_cmdline_user_args():
		check(models==[{},{}],"classic mode uses the procedural fighters")
		quit(int(failed))
		return
	check(models.size()==2 and models[0].size()==31 and models[1].size()==31,"both fighters load all 31 bundled objects")
	if failed:
		quit(1)
		return
	if path!=Model.DEFAULT_FILE:
		var custom=Model.load_fighters(path.get_base_dir(),path)
		check(custom[0].head.mesh.surface_get_material(0).albedo_texture is Texture2D and custom[0].chest.mesh.get_surface_count()>1,"a player head export leaves the detailed jacket in place")
		check(custom[1].chest.mesh.get_surface_count()==1,"an opponent export is independent of the player")
	var core=ClassDB.instantiate("MisuraCore")
	core.run("start 0 0 1 3 2 0")
	var shapes=JSON.parse_string(core.run("shapes"))
	core.run("practice")
	core.run("bleed 4 0 .08 0")
	core.run("gape 0 .1 1")
	var state=JSON.parse_string(core.run("step 24 1"+" 0".repeat(23)))
	var actors=[]
	for i in 2:
		var f=Figure.new()
		root.add_child(f)
		f.model=models[i]
		f.build(shapes,i,Model.DRESS[i])
		f.place(state.b)
		f.wound(state.m[i].wounds,state.t,1.)
		actors.append(f)

	# A rejected mesh leaves a procedural shell in its place. Check the
	# actual meshes and active shader slots after posing and wounding both.
	for i in 2:
		var jacket=actors[i].materials_of(Figure.THORAX)
		var beard=actors[i].parts[Figure.HEAD].get_node_or_null("head")
		check(jacket.get_shader_parameter("tint")==Model.DRESS[i].jacket,"jacket follows the palette for fighter %d" % i)
		var hair=false
		if beard:
			for slot in beard.mesh.get_surface_count():
				if beard.mesh.surface_get_material(slot).resource_name=="Misura_hair":
					hair=beard.get_active_material(slot).get_shader_parameter("tint")==Model.DRESS[i].hair
		check(hair,"beard uses hair colour on fighter %d" % i)
	var shared=0
	var slots=0
	for seg in Figure.SEGS:
		var part=Model.PART_NAMES[seg]
		var keys=[part]
		if Model.EXTRAS.has(part): keys.append(Model.EXTRAS[part])
		for key in keys:
			var a=actors[0].parts[seg].get_node_or_null(key)
			var b=actors[1].parts[seg].get_node_or_null(key)
			if not a or not b or a.mesh!=b.mesh or a.mesh!=models[0][key].mesh:
				check(false,"shared mesh for "+key)
				continue
			if a.transform!=Transform3D.IDENTITY or b.transform!=Transform3D.IDENTITY:
				check(false,"unchanged pivot for "+key)
			shared+=1
			for index in a.mesh.get_surface_count():
				var left=a.get_active_material(index)
				var right=b.get_active_material(index)
				if not left is ShaderMaterial or not right is ShaderMaterial or left==right:
					check(false,"individual wound shaders on %s slot %d" % [key,index])
					continue
				slots+=1
				if key in ["head","hair","belly","belt"]:
					var hit=int(key in ["head","hair"])
					if left.get_shader_parameter("holes")!=hit or right.get_shader_parameter("holes")!=1-hit:
						check(false,"independent cuts on %s slot %d" % [key,index])
	check(shared==31 and slots>=31 and not failed,"%d shared meshes and %d independent material pairs, including hair and belt" % [shared,slots])
	quit(int(failed))
