extends MeshInstance3D
# A handful of dust, thrown: soft brown puffs that fly, spread and settle.
const MOST=70
var puffs=[]             # [where, how fast, how long it still has, how long it had, how big]
var next=0
var cloud=ImmediateMesh.new()
var rng=RandomNumberGenerator.new()

func _ready():
	rng.seed=9
	for i in MOST: puffs.append([Vector3.ZERO,Vector3.ZERO,0.,1.,0.])
	mesh=cloud
	cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var m=StandardMaterial3D.new()
	m.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
	m.vertex_color_use_as_albedo=true
	m.cull_mode=BaseMaterial3D.CULL_DISABLED
	material_override=m

func clear():
	for p in puffs: p[2]=0.
	cloud.clear_surfaces()

func throw_at(from:Vector3,way:Vector3):
	for i in 58:
		var p=puffs[next]
		next=(next+1)%MOST
		var loose=Vector3(rng.randfn(),rng.randfn(),rng.randfn())
		p[0]=from+loose*.03
		p[1]=way*rng.randf_range(2.5,7.5)+loose*.45+Vector3.UP*.4
		p[3]=rng.randf_range(.45,1.1)
		p[2]=p[3]
		p[4]=rng.randf_range(.012,.05)

func advance(dt):
	if dt<=0.: return
	for p in puffs:
		if p[2]<=0.: continue
		p[2]-=dt
		# (The air holds it back at once; then it sinks.)
		p[1]=p[1]*exp(-dt*4.2)+Vector3.DOWN*1.1*dt
		p[0]+=p[1]*dt
	draw()

func draw():
	cloud.clear_surfaces()
	var eye=get_viewport().get_camera_3d()
	var alive=puffs.filter(func(p): return p[2]>0.)
	if eye==null or alive.is_empty(): return
	var x=eye.global_basis.x
	var y=eye.global_basis.y
	cloud.surface_begin(Mesh.PRIMITIVE_TRIANGLES)
	for p in alive:
		var left=p[2]/p[3]
		var big=p[4]*(1.+3.2*(1.-left))
		var heart=Color(.47,.38,.27,.55*smoothstep(0.,.6,left))
		var rim=Color(.47,.38,.27,0.)
		for k in 7:
			var a=TAU*k/7.
			var b=TAU*(k+1)/7.
			for v in [[Vector3.ZERO,heart],[(x*cos(a)+y*sin(a))*big,rim],[(x*cos(b)+y*sin(b))*big,rim]]:
				cloud.surface_set_color(v[1])
				cloud.surface_add_vertex(p[0]+v[0])
	cloud.surface_end()
