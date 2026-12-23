extends MeshInstance3D
# The air a blade has just gone through: a faint band behind a stroke, so that
# the eye can follow it.
var points=[]            # [near the hand, the point, how fresh]
var band=ImmediateMesh.new()
const LASTS=.13

func _ready():
	mesh=band
	cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var m=StandardMaterial3D.new()
	m.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
	m.vertex_color_use_as_albedo=true
	m.cull_mode=BaseMaterial3D.CULL_DISABLED
	m.no_depth_test=false
	material_override=m

func clear():
	points=[]
	band.clear_surfaces()

func follow(low,high,striking,dt):
	for p in points:
		p[2]-=dt/LASTS
	points=points.filter(func(p): return p[2]>0.)
	if striking and dt>0.:
		points.append([low,high,1.])
	band.clear_surfaces()
	if points.size()<2:
		return
	band.surface_begin(Mesh.PRIMITIVE_TRIANGLE_STRIP)
	for p in points:
		band.surface_set_color(Color(1,.97,.9,0.))
		band.surface_add_vertex(p[0])
		band.surface_set_color(Color(1,.97,.9,.34*p[2]*p[2]))
		band.surface_add_vertex(p[1])
	band.surface_end()
