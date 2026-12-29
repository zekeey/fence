extends MeshInstance3D
const Style=preload("res://art/style.gd")
# Dust: a handful of it thrown in a man's face, which hangs there about his head a while and settles; and what is
# knocked out of his coat, or scraped up by his feet, when he is struck or sent staggering.
const MOST=190
const BROWN=Color(.50,.43,.34)
const HOLDS=6.5          # How hard the air holds it back, 1/s: thrown so fast, it comes to rest after 1/6.5 of that.
var puffs=[]             # [where, how fast, how long it still has, how long it had, how big, how much it falls, how thick, its shade]
var next=0
var cloud=ImmediateMesh.new()
var rng=RandomNumberGenerator.new()

func _ready():
	Style.declare(self,"effect","dust")
	rng.seed=9
	for i in MOST: puffs.append([Vector3.ZERO,Vector3.ZERO,0.,1.,0.,0.,0.,BROWN])
	mesh=cloud
	cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	material_override=Style.made("air")

func clear():
	for p in puffs: p[2]=0.
	cloud.clear_surfaces()

func puff(at:Vector3,v:Vector3,lasts:float,big:float,falls:float,thick:float):
	puffs[next]=[at,v,lasts,lasts,big,falls,thick,BROWN.darkened(rng.randf_range(0.,.34)) if falls<1. else BROWN.darkened(.5)]
	next=(next+1)%MOST

func any(): return Vector3(rng.randfn(),rng.randfn(),rng.randfn())

# From the hand it leaves to the face it is meant for.
func throw_at(from:Vector3,face:Vector3):
	var way=(face-from).normalized()
	# The cloud of it: most goes all the way and stays about his head; the rest is left on the way.
	for i in 84:
		var rest=from.lerp(face,1. if i%4 else rng.randf_range(.35,.95))+any()*.11-way*rng.randf_range(-.06,.20)
		puff(from+any()*.03,(rest-from)*HOLDS,rng.randf_range(.9,2.3),rng.randf_range(.018,.062),.9,.56)
	# And the grit in it, that flies through and drops.
	for i in 40:
		puff(from+any()*.03,(face-from)*rng.randf_range(4.5,9.)+any()*.7+Vector3.UP*.5,rng.randf_range(.45,.85),rng.randf_range(.006,.012),9.,.95)

# Knocked out of the cloth where he is struck.
func beat_out(at:Vector3,way:Vector3,much:float):
	for i in int(16*much):
		puff(at+any()*.05,any()*.9-way*rng.randf_range(.2,1.4),rng.randf_range(.4,.9),rng.randf_range(.018,.04),.4,.34)

# Scraped up by a foot that slides.
func scuff(at:Vector3,way:Vector3,much:float):
	for i in int(9*much):
		var a=any()
		puff(Vector3(at.x,.03,at.z)+Vector3(a.x,0,a.z)*.05,way*rng.randf_range(.2,2.2)+Vector3(a.x*.6,absf(a.y)*.7+.2,a.z*.6),rng.randf_range(.5,1.1),rng.randf_range(.018,.045),.3,.36)

func advance(dt):
	if dt<=0.: return
	for p in puffs:
		if p[2]<=0.: continue
		p[2]-=dt
		# (The air holds it back at once; then it sinks.
		# What hangs in it is never quite still: it rolls slowly, each part of it its own way.)
		var roll=Vector3.ZERO if p[5]>=1. else Vector3(sin(p[0].y*9.+p[3]*40.),sin(p[0].x*8.+p[3]*70.)*.5,cos(p[0].y*7.+p[3]*55.))*.9
		p[1]=p[1]*exp(-dt*(HOLDS if p[5]<1. else 1.2))+(Vector3.DOWN*p[5]+roll)*dt
		p[0]+=p[1]*dt
		p[0].y=maxf(p[0].y,.015)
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
		var grit=p[5]>=1.
		# (It spreads quickly at first, and then more and more slowly.)
		var big=p[4]*(1. if grit else 1.+3.4*sqrt(1.-left))
		var heart=Color(p[7],p[6]*smoothstep(0.,.65,left))
		var rim=heart if grit else Color(p[7],0.)
		var sides=4 if grit else 7
		for k in sides:
			var a=TAU*k/sides
			var b=TAU*(k+1)/sides
			for v in [[Vector3.ZERO,heart],[(x*cos(a)+y*sin(a))*big,rim],[(x*cos(b)+y*sin(b))*big,rim]]:
				cloud.surface_set_color(v[1])
				cloud.surface_add_vertex(p[0]+v[0])
	cloud.surface_end()
