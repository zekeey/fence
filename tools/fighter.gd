extends SceneTree
# Give Blender the actual unposed shells, without the internal organs, linen or swords.
const Figure=preload("res://view/uniformed.gd")
const Model=preload("res://view/fighter_model.gd")
const DRESS=Model.DRESS[0]

func xyz(v):
	return [v.x,v.y,v.z]

func piece(node,slot):
	var mat=node.material_override
	var tint=mat.get_shader_parameter("tint")
	var data=node.mesh.surface_get_arrays(0)
	var vertices=[]
	for v in data[Mesh.ARRAY_VERTEX]:
		vertices.append(xyz(node.transform*v))
	var indices=data[Mesh.ARRAY_INDEX]
	var triangles=[]
	# Godot uses clockwise faces. Blender uses counterclockwise faces.
	for j in range(0,indices.size(),3):
		triangles.append([indices[j],indices[j+2],indices[j+1]])
	return {"material":"Misura_"+slot,"color":[tint.r,tint.g,tint.b],
		"roughness":mat.get_shader_parameter("rough"),"vertices":vertices,"triangles":triangles}

func _initialize():
	var args=OS.get_cmdline_user_args()
	if args.size()!=1 or not ClassDB.class_exists("MisuraCore"):
		printerr("Build tools/bridge.sh and pass the destination JSON path after --")
		quit(1)
		return
	var core=ClassDB.instantiate("MisuraCore")
	core.run("start 0 0 1 3 2 0")
	var figure=Figure.new()
	figure.build(JSON.parse_string(core.run("shapes")),0,DRESS)
	var objects={}
	for seg in Figure.SEGS:
		var part=Model.PART_NAMES[seg]
		for node in figure.parts[seg].get_children():
			if node in figure.organs.inside: continue
			var key=part
			var slot="eyes"
			if node.material_override in figure.extras.get(seg,[]):
				key=Model.EXTRAS[part]
				slot=key
			else:
				var color=node.material_override.get_shader_parameter("tint")
				for k in DRESS:
					if DRESS[k]==color: slot=k
			if not objects.has(key):
				objects[key]={"name":key,"origin":xyz(figure.centres[seg]),"pieces":[]}
			objects[key].pieces.append(piece(node,slot))
	figure.free()
	var file=FileAccess.open(args[0],FileAccess.WRITE)
	if not file or objects.size()!=Figure.SEGS+Model.EXTRAS.size():
		printerr("Could not export the complete fighter to ",args[0])
		quit(1)
		return
	file.store_string(JSON.stringify({"objects":objects.values()}))
	file.close()
	print("Exported ",objects.size()," objects to ",args[0])
	quit()
