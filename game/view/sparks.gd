extends Node3D
# What flies when steel meets steel: a few short sparks, and a blink of light.
const MOST=96
var sparks=[]            # [where, how fast, how long it still has, how long it had, how thick]
var next=0
var lines=ImmediateMesh.new()
var light
var glow=0.              # The light, 1 as they meet,
var power=0.             # how strong it was,
var middle=Vector3.ZERO  # and where.
var rng=RandomNumberGenerator.new()

func _ready():
	rng.seed=52
	for i in MOST:
		sparks.append([Vector3.ZERO,Vector3.ZERO,0.,1.,0.])
	var n=MeshInstance3D.new()
	n.mesh=lines
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var m=StandardMaterial3D.new()
	m.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
	m.blend_mode=BaseMaterial3D.BLEND_MODE_ADD
	m.vertex_color_use_as_albedo=true
	m.cull_mode=BaseMaterial3D.CULL_DISABLED
	n.material_override=m
	add_child(n)
	# (Always there, if dark: a light that came and went would halt the picture the first time.)
	light=OmniLight3D.new()
	light.light_color=Color(1.,.86,.62)
	light.omni_range=1.7
	light.omni_attenuation=1.6
	light.light_energy=0.
	light.shadow_enabled=false
	light.position=Vector3(0,1.3,0)
	add_child(light)

func clear():
	for s in sparks: s[2]=0.
	glow=0.
	light.light_energy=0.
	lines.clear_surfaces()

# at: where the blades met; way: the way the sparks are thrown; strength: 1.4 blocked .. 2.6 a perfect parry.
func burst(at:Vector3,way:Vector3,strength:float):
	strength=clampf(strength,.2,3.)
	var out=way.normalized() if way.length_squared()>1e-6 else Vector3.UP
	for i in roundi(9.*strength+2.6*strength*strength):
		var s=sparks[next]
		next=(next+1)%MOST
		var loose=Vector3(rng.randfn(),rng.randfn(),rng.randfn())*.55
		# Most are small and slow; a few go far.
		var quick=(.8+2.6*pow(rng.randf(),2.2))*(.7+.55*strength)
		s[0]=at+loose*.008
		s[1]=(out+loose+Vector3.UP*.22)*quick
		s[3]=rng.randf_range(.06,.15)*(.75+.4*strength)
		s[2]=s[3]
		s[4]=rng.randf_range(.0017,.0034)*(.85+.15*strength)
	glow=1.
	power=strength
	middle=at
	light.position=at+out*.05

func advance(dt):
	if dt<=0.: return
	for s in sparks:
		if s[2]<=0.: continue
		s[2]-=dt
		s[1]+=(Vector3.DOWN*9.8-s[1]*3.5)*dt
		s[0]+=s[1]*dt
		if s[0].y<.004 and s[1].y<0.:
			s[0].y=.004
			s[1]=Vector3(s[1].x*.6,-s[1].y*.35,s[1].z*.6)
	glow=maxf(glow-dt/.085,0.)
	light.light_energy=1.15*power*glow*glow
	draw()

func draw():
	lines.clear_surfaces()
	var eye=get_viewport().get_camera_3d()
	var alive=sparks.filter(func(s): return s[2]>0.)
	if eye==null or (alive.is_empty() and glow<=0.): return
	lines.surface_begin(Mesh.PRIMITIVE_TRIANGLES)
	for s in alive:
		var left=s[2]/s[3]
		# White hot, then orange, then out; drawn out along its way.
		var c=Color(1.,.55,.18).lerp(Color(1.,.94,.78),smoothstep(.35,.9,left))
		var tail=s[0]-s[1]*minf(.022,s[3]-s[2]+.004)
		var side=s[1].cross(eye.global_position-s[0]).normalized()*s[4]
		var end=Color(c.r,c.g*.7,c.b*.5,0.)
		c.a=minf(1.,left*1.8)
		for v in [[s[0]+side,c],[s[0]-side,c],[tail,end]]:
			lines.surface_set_color(v[1])
			lines.surface_add_vertex(v[0])
	if glow>0.:
		# The blink itself: a small soft star turned to the eye.
		var x=eye.global_basis.x
		var y=eye.global_basis.y
		var big=(.036+.024*power)*(.55+.45*glow)
		var heart=Color(1.,.95,.84,minf(1.,.55*power)*glow*glow)
		var rim=Color(1.,.72,.36,0.)
		for k in 16:
			var a=TAU*k/16.
			var b=TAU*(k+1)/16.
			var far=big*(1.9 if k%4==0 else .8)
			var near=big*(1.9 if (k+1)%4==0 else .8)
			for v in [[Vector3.ZERO,heart],[(x*cos(a)+y*sin(a))*far,rim],[(x*cos(b)+y*sin(b))*near,rim]]:
				lines.surface_set_color(v[1])
				lines.surface_add_vertex(middle+v[0])
	lines.surface_end()
