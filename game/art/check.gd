extends RefCounted
# Looks over all there is in the game: whether each thing keeps to its budget, and whether it is in the style
# (art/style.gd; in words docs/ART_STYLE.md). Run by tools/art.sh. Whatever breaks a rule is named, with the rule.
const Style=preload("res://art/style.gd")
const COLOURS=["tint","other","steel","under","drained","dyes"]
var bad=[]
var things={}            # What there is: by the thing and its kind, [kind, name, triangles, meshes drawn, inked, not inked].
var met={}               # The scripts whose things have been seen.

func wrong(line):
	if not line in bad: bad.append(line)

func run(game):
	files()
	var worst={}
	for w in game.SWORDS.size():
		game.setup.mine=w
		game.setup.his=w
		game.begin(false,3)
		Input.mouse_mode=Input.MOUSE_MODE_VISIBLE
		# (What was there before goes at the end of the frame.)
		await game.get_tree().process_frame
		await game.get_tree().process_frame
		things={}
		look(game)
		for k in things: note(worst,things[k])
		scene()
	# At their most: linen on all of him, and everything that flies.
	var m=game.men[0]
	for seg in [m.HEAD,m.NECK,m.THORAX,m.ABDOMEN,m.UPPER_R,m.FORE_R,m.UPPER_L,m.THIGH_R,m.THIGH_L,m.SHIN_R]: m.wind(seg,m.centres[seg].y)
	for k in 8: game.sparks.burst(Vector3(0,1.3,0),Vector3.UP,3.)
	game.sparks.draw()
	game.dust.throw_at(Vector3(0,1.3,0),Vector3(0,1.6,-1.5))
	for k in 20: game.dust.scuff(Vector3.ZERO,Vector3.FORWARD,1.)
	game.dust.draw()
	things={}
	look(game)
	for k in things: note(worst,things[k])
	# The other costume. (It has a budget of its own, and no part in that of a whole duel.)
	game.setup.dress=1
	game.begin(false,3)
	await game.get_tree().process_frame
	await game.get_tree().process_frame
	things={}
	look(game)
	for k in things: note(worst,things[k])
	game.setup.dress=0
	print("%-10s %-10s %10s %10s %8s %8s" % ["kind","","triangles","of","draws","of"])
	for k in worst:
		var t=worst[k]
		var most=Style.KINDS[t[0]]
		print("%-10s %-10s %10d %10d %8d %8d" % [t[0],t[1],t[2],most.tris,t[3],most.draws])
		if t[2]>most.tris: wrong("%s: %d triangles, and a %s may have %d" % [t[1],t[2],t[0],most.tris])
		if t[3]>most.draws: wrong("%s: drawn in %d pieces, and a %s may have %d" % [t[1],t[3],t[0],most.draws])
	print("%-10s %-10s %10d %10d %8d %8d" % ["all","a duel",whole[0],Style.SCENE_TRIS,whole[1],Style.SCENE_DRAWS])
	if whole[0]>Style.SCENE_TRIS: wrong("a whole duel: %d triangles, and it may have %d" % [whole[0],Style.SCENE_TRIS])
	if whole[1]>Style.SCENE_DRAWS: wrong("a whole duel: %d meshes drawn, and it may have %d" % [whole[1],Style.SCENE_DRAWS])
	for path in declares:
		if not met.has(path): wrong("%s: makes something that this check never saw; show it in art/check.gd, run()" % path)
	for line in bad: print("FAIL  ",line)
	print("%d FAILED" % bad.size() if bad.size() else "all in style and within budget")
	return 1 if bad.size() else 0

func note(worst,t):
	var k=t[0]+"/"+t[1]
	if not worst.has(k) or worst[k][2]<t[2]: worst[k]=t

# ---- What is in the scene. ----
var whole=[0,0]
func scene():
	var tris=0
	var draws=0
	for k in things:
		if things[k][0] in ["innards","dressing","effect"]: continue
		tris+=things[k][2]
		draws+=things[k][3]
	whole=[maxi(whole[0],tris),maxi(whole[1],draws)]

func look(node,thing=null):
	if node.has_meta("kind"):
		thing=[node.get_meta("kind"),node.get_meta("called"),node.get_meta("of")]
		if node.get_script()!=null: met[node.get_script().resource_path]=true
	if node is GeometryInstance3D: count(node,thing)
	for c in node.get_children(): look(c,thing)

func count(n,thing):
	var mesh=n.multimesh.mesh if n is MultiMeshInstance3D and n.multimesh!=null else n.mesh if n is MeshInstance3D else null
	if thing==null:
		wrong("%s: nobody has said what kind of thing it is; call Style.declare() where it is made" % n.get_path())
		return
	if mesh==null: return
	var key=str(thing)
	if not things.has(key): things[key]=[thing[0],thing[1],0,0,0,0]
	var t=things[key]
	var tris=0
	for i in mesh.get_surface_count():
		tris+=triangles(mesh,i)
		t[3]+=1
		var m=n.material_override if n.material_override!=null else n.get_active_material(i) if n is MeshInstance3D else mesh.surface_get_material(i)
		var inked=m is ShaderMaterial and m.shader!=null and m.shader.resource_path=="res://art/ink.gdshader"
		t[4 if inked else 5]+=1
		material(m,thing[1])
	t[2]+=tris*(n.multimesh.instance_count if n is MultiMeshInstance3D else 1)
	if t[4]>0 and not Style.KINDS[thing[0]].inked: wrong("%s: has the ink line, which a %s has not" % [thing[1],thing[0]])
	if n is MeshInstance3D and Style.KINDS[thing[0]].inked and not n.material_override is ShaderMaterial: return
	if Style.KINDS[thing[0]].inked and not has_line(n): wrong("%s: a part of it (%s) has no ink line round it; Style.ink() makes one" % [thing[1],n.name])

# A mesh that is not ink has, beside it, the same mesh in ink.
func has_line(n):
	if n.material_override.shader.resource_path=="res://art/ink.gdshader": return true
	for c in n.get_parent().get_children()+n.get_children():
		if c is MeshInstance3D and c!=n and c.mesh==n.mesh and c.material_override is ShaderMaterial and c.material_override.shader.resource_path=="res://art/ink.gdshader": return true
	return false

func triangles(mesh,i):
	var a=mesh.surface_get_arrays(i)
	var corners=a[Mesh.ARRAY_INDEX].size() if a[Mesh.ARRAY_INDEX]!=null and a[Mesh.ARRAY_INDEX].size() else a[Mesh.ARRAY_VERTEX].size()
	return corners/3

func material(m,name):
	if not m is ShaderMaterial or m.shader==null:
		wrong("%s: is not made of a material of art/style.gd" % name)
		return
	var kind=m.shader.resource_path.get_file().get_basename()
	if m.shader.resource_path!="res://art/%s.gdshader" % kind or not kind in Style.SHADERS: wrong("%s: its shader (%s) is not one of the game's" % [name,m.shader.resource_path])
	for q in COLOURS:
		var v=m.get_shader_parameter(q)
		if v is Color: v=[v]
		elif not v is PackedColorArray: continue
		for c in v:
			# (Black is a dye that is not used.)
			if c!=Color.BLACK and not Style.fits(c): wrong("%s: the colour %s is too %s" % [name,c.to_html(false),"bright" if c.v>Style.BRIGHTEST else "dark" if c.v<Style.DARKEST else "strong"])

# ---- What is in the files. ----
var declares=[]
func files(folder="res://"):
	for d in DirAccess.get_directories_at(folder):
		if not d.begins_with("."): files(folder.path_join(d))
	for f in DirAccess.get_files_at(folder):
		var path=folder.path_join(f)
		match f.get_extension():
			"gd":
				if path in ["res://art/style.gd","res://art/check.gd"]: continue
				var text=FileAccess.get_file_as_string(path)
				if text.contains("Style.declare("): declares.append(path)
				for word in ["StandardMaterial3D","ORMMaterial3D","ShaderMaterial.new","Shader.new"]:
					if text.contains(word): wrong("%s: makes a material of its own (%s); they come from art/style.gd" % [path,word])
			"gdshader":
				var name=f.get_basename()
				var text=FileAccess.get_file_as_string(path)
				if path!="res://art/%s.gdshader" % name or not name in Style.SHADERS: wrong("%s: is not in the list of shaders in art/style.gd" % path)
				if name in Style.UNLIT:
					if not text.contains("unshaded"): wrong("%s: is said to take no light, and does" % path)
				elif not text.contains("#include \"res://art/style.gdshaderinc\"") or text.contains("void light("): wrong("%s: does not take the light as the rest do (art/style.gdshaderinc)" % path)
			"png","jpg","jpeg","webp","svg","exr","hdr","tga","bmp":
				if not path in Style.PICTURES: wrong("%s: is not in the list of pictures in art/style.gd" % path)
				var picture=load(path)
				if picture is Texture2D and maxi(picture.get_width(),picture.get_height())>Style.PICTURE: wrong("%s: is %d x %d, and a picture may have %d" % [path,picture.get_width(),picture.get_height(),Style.PICTURE])
