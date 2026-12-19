extends Node3D
# Blood that has left the bodies: drops in flight, the floor, and what is on
# the swords. The native core works it all out for the displayed tick. Here it
# is only drawn. The floor arrives as the tiles that changed, so every reply
# from the core passes through receive(), even one that is never shown.
const SIDE=384
const TILE=16
var floor_image=Image.create_empty(SIDE,SIDE,false,Image.FORMAT_RGBAH)
var floor_texture
var drops
var marks
var mark_data=PackedFloat32Array()
var mark_material
var shown=true

func _ready():
	floor_texture=ImageTexture.create_from_image(floor_image)
	var sphere=SphereMesh.new()
	sphere.radius=1.
	sphere.height=2.
	sphere.radial_segments=12
	sphere.rings=6
	var m=StandardMaterial3D.new()
	m.albedo_color=Color("5c0705")
	m.roughness=.12
	m.metallic_specular=.7
	sphere.material=m
	var multi=MultiMesh.new()
	multi.transform_format=MultiMesh.TRANSFORM_3D
	multi.mesh=sphere
	drops=MultiMeshInstance3D.new()
	drops.multimesh=multi
	drops.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(drops)
	# The marks drops leave on the stone, as flat quads just above it.
	var plane=PlaneMesh.new()
	plane.size=Vector2(2,2)
	mark_material=ShaderMaterial.new()
	mark_material.shader=preload("res://art/splat.gdshader")
	plane.material=mark_material
	var many=MultiMesh.new()
	many.transform_format=MultiMesh.TRANSFORM_3D
	many.use_custom_data=true
	many.mesh=plane
	marks=MultiMeshInstance3D.new()
	marks.multimesh=many
	marks.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(marks)

func receive(b):
	if b.has("clear"):
		floor_image.fill(Color(0,0,0,0))
		mark_data=PackedFloat32Array()
	# Only new marks come, unless the list starts again from the first.
	var from=int(b.get("splat_from",-1))
	if from>=0:
		var fresh=Marshalls.base64_to_raw(b.splats).to_float32_array()
		if from==0:
			mark_data=fresh
		elif from*16==mark_data.size():
			mark_data.append_array(fresh)
		if from==0 or fresh.size()>0:
			var many=marks.multimesh
			many.instance_count=0
			many.instance_count=mark_data.size()/16
			if mark_data.size()>0:
				many.buffer=mark_data
	var tiles=b.get("tiles",[])
	for t in tiles:
		var raw=Marshalls.base64_to_raw(t[2])
		var tile=Image.create_from_data(TILE,TILE,false,Image.FORMAT_RGBAH,raw)
		floor_image.blit_rect(tile,Rect2i(0,0,TILE,TILE),Vector2i(int(t[0]),int(t[1])))
	if b.has("clear") or tiles.size()>0:
		floor_texture.update(floor_image)

func show_state(s,court,fighters,level):
	shown=level!=2
	var m=court.floor_mesh.material_override
	m.set_shader_parameter("spill",floor_texture)
	m.set_shader_parameter("now",s.t/240.)
	m.set_shader_parameter("gore",1. if shown else 0.)
	mark_material.set_shader_parameter("now",s.t/240.)
	mark_material.set_shader_parameter("gore",1. if shown else 0.)
	var b=s.get("blood",null)
	var count=int(b.n) if b and shown else 0
	var multi=drops.multimesh
	if multi.instance_count!=count:
		multi.instance_count=count
	if count>0:
		multi.buffer=Marshalls.base64_to_raw(b.drops).to_float32_array()
	for i in 2:
		var row=b.blades[i] if b else [0.,0.,99.]
		fighters[i].blood_on_blade(float(row[0]) if shown else 0.,float(row[1]),float(row[2]))
