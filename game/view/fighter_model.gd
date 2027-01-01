extends RefCounted
const DRESS=[
	{"jacket":Color("243c5e"),"hose":Color("3a3c42"),"boot":Color("2b2320"),"skin":Color("a87a5c"),"hair":Color("3a2a1e")},
	{"jacket":Color("5e211c"),"hose":Color("38322b"),"boot":Color("241e1c"),"skin":Color("9c6d50"),"hair":Color("1f1a18")},
]

# Blender object names in the same order as the simulation's BodyPlan.
const PART_NAMES=[
	"pelvis","belly","chest","neck","head",
	"shoulder_r","upper_arm_r","forearm_r","hand_r","fingers_r","fingertips_r","thumb_r","thumb_tip_r",
	"shoulder_l","upper_arm_l","forearm_l","hand_l","fingers_l","fingertips_l","thumb_l","thumb_tip_l",
	"thigh_r","shin_r","foot_r","toes_r","thigh_l","shin_l","foot_l","toes_l"
]
const EXTRAS={"pelvis":"belt","head":"hair"}

const DEFAULT_FILE="res://art/fighters/duelist.glb"

# Share the immutable mesh data. Each figure keeps its own materials, and
# overriding a single object affects only that fighter.
static func load_fighters(folder="",default_file=DEFAULT_FILE):
	if "--classic-fighters" in OS.get_cmdline_user_args():
		return [{},{}]
	if folder.is_empty():
		var project=ProjectSettings.globalize_path("res://").simplify_path().trim_suffix("/")
		# Models live outside the signed Mac bundle, or beside game/ in source.
		if project.ends_with("/Contents/Resources/game"):
			project=project.path_join("../../..").simplify_path()
		folder=project.get_base_dir().path_join("Models")
	var base=read(default_file)
	var fighters=[]
	for file in ["player.glb","opponent.glb"]:
		var model=base.duplicate()
		model.merge(read(folder.path_join(file)),true)
		fighters.append(model)
	return fighters

# Only self-contained binary glTF. Keep meshes, never instantiate an imported
# scene, animation, camera or skeleton in the game.
static func read(path):
	if not FileAccess.file_exists(path): return {}
	var data=FileAccess.get_file_as_bytes(path)
	if not embedded(data):
		push_warning("Expected a self-contained GLB, keeping the original fighter: "+path)
		return {}
	var state=GLTFState.new()
	state.handle_binary_image=GLTFState.HANDLE_BINARY_EMBED_AS_UNCOMPRESSED
	var err=GLTFDocument.new().append_from_buffer(data,"",state)
	if err!=OK:
		push_warning("Could not read "+path+": "+error_string(err))
		return {}
	var objects={}
	var seen={}
	var meshes=state.get_meshes()
	for node in state.get_nodes():
		if node.mesh<0 or node.mesh>=meshes.size(): continue
		var key=node.original_name
		if not (key in PART_NAMES or key in EXTRAS.values()):
			push_warning("Ignoring unknown fighter object: "+key)
			continue
		if seen.has(key):
			objects.erase(key)
			push_warning("Duplicate fighter object, keeping original: "+key)
			continue
		seen[key]=true
		if node.parent!=-1 or node.skin!=-1 or not node.xform.basis.is_equal_approx(Basis.IDENTITY):
			push_warning("Keep the unparented rest pose, rotation and scale for "+key)
			continue
		var mesh=meshes[node.mesh].mesh
		if mesh==null or mesh.get_surface_count()==0 or mesh.get_blend_shape_count()>0: continue
		var valid=true
		for i in mesh.get_surface_count():
			if mesh.get_surface_primitive_type(i)!=Mesh.PRIMITIVE_TRIANGLES: valid=false
		if valid:
			var rendered=mesh.get_mesh()
			if rendered: objects[key]={"mesh":rendered,"origin":node.xform.origin}
	return objects

static func embedded(data):
	if data.size()<20 or data.decode_u32(0)!=0x46546c67 or data.decode_u32(4)!=2: return false
	var end=20+data.decode_u32(12)
	if data.decode_u32(8)!=data.size() or data.decode_u32(16)!=0x4e4f534a or end>data.size(): return false
	var doc=JSON.parse_string(data.slice(20,end).get_string_from_utf8())
	if not doc is Dictionary: return false
	for group in ["buffers","images"]:
		var entries=doc.get(group,[])
		if not entries is Array: return false
		for entry in entries:
			if not entry is Dictionary or entry.has("uri"): return false
	return true

# Compare in segment space. This catches a moved origin, a wrong scale or
# the wrong limb. Silhouette and joint clearance still need a visual check.
static func fits(object,centre,originals):
	if not object.origin.is_finite() or object.origin.distance_to(centre)>.0005: return false
	var box=originals[0].transform*originals[0].mesh.get_aabb()
	for n in originals:
		box=box.merge(n.transform*n.mesh.get_aabb())
	var edited=object.mesh.get_aabb()
	return edited.is_finite() and edited.has_volume() and box.grow(.0101).encloses(edited) and edited.grow(.0101).encloses(box)

# Keep the game's wound shader on every material slot. The template palette
# follows the fighter. A custom slot or image supplies its own base colour.
static func paint(mat,source,colors):
	if not source is BaseMaterial3D: return
	var image=source.albedo_texture
	var slot=source.resource_name.trim_prefix("Misura_")
	if slot=="belt": slot="boot"
	var original=DRESS[0].get(slot)
	var tint=source.albedo_color
	# One object may mix several palette colours, e.g. skin and beard.
	if not image and original!=null and original.to_rgba32()==tint.to_rgba32():
		tint=colors[slot]
	# (Within the colours of the game: art/style.gd.)
	if tint.v>.89: tint.v=.89
	if tint.s*tint.v>.45: tint.s=.44/tint.v
	mat.set_shader_parameter("tint",tint)
	mat.set_shader_parameter("drained",tint.lerp(Color("8d8a86"),.6) if slot=="skin" else tint)
	mat.set_shader_parameter("base_map",image)
	mat.set_shader_parameter("rough",source.roughness)
	mat.set_shader_parameter("metal",source.metallic)

static func apply(figure,seg,model,colors):
	var part=PART_NAMES[seg]
	var parent=figure.parts[seg]
	var groups={part:[]}
	if EXTRAS.has(part): groups[EXTRAS[part]]=[]
	for n in parent.get_children():
		var extra=n.material_override in figure.extras.get(seg,[])
		groups[EXTRAS[part] if extra else part].append(n)
	for key in groups:
		if not model.has(key): continue
		var object=model[key]
		if groups[key].is_empty() or not fits(object,figure.centres[seg],groups[key]):
			push_warning("Check the pivot and dimensions of "+key+". Keeping its original mesh.")
			continue
		var slots=figure.materials[seg] if key==part else figure.extras[seg]
		var mesh=object.mesh
		var instance=MeshInstance3D.new()
		instance.name=key
		instance.mesh=mesh
		# Duplicate the original before painting slot zero, so the other
		# slots inherit no texture or tint from their neighbour.
		for i in range(1,mesh.get_surface_count()):
			slots.append(slots[0].duplicate())
			if slots[0] in figure.skins: figure.skins.append(slots[i])
		for i in mesh.get_surface_count():
			paint(slots[i],mesh.surface_get_material(i),colors)
			instance.set_surface_override_material(i,slots[i])
		for old in groups[key]: old.free()
		parent.add_child(instance)
