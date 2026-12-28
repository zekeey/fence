extends Node3D
# What is inside a man: ribs, spine, lungs that breathe, a heart that beats, liver, stomach, bowel. They lie where
# the simulation reckons them (core/flesh.cpp), each fast to the part it belongs to, and are drawn only when he is
# laid open. The loop that hangs out of him is the simulation's own (core/bowel.cpp); here it gets its skin.
const PELVIS=0
const ABDOMEN=1
const THORAX=2
var shown=false
var inside=[]
var lungs=[]
var heart
var loop
var loop_mesh
var figure
var beat=0.

func flesh(tint,other,veins,grain,wet=1.):
	var m=ShaderMaterial.new()
	m.shader=preload("res://art/organ.gdshader")
	m.set_shader_parameter("tint",Color(tint))
	m.set_shader_parameter("other",Color(other))
	m.set_shader_parameter("veins",veins)
	m.set_shader_parameter("grain",grain)
	m.set_shader_parameter("wet",wet)
	return m

func put(part,mesh,mat,at=Vector3.ZERO,size=Vector3.ONE,turn=Vector3.ZERO):
	var n=MeshInstance3D.new()
	n.mesh=mesh
	n.material_override=mat
	n.position=at-centre[part]
	n.scale=size
	n.rotation=turn
	if size!=Vector3.ONE:
		n.material_override=mat.duplicate()
		n.material_override.set_shader_parameter("size",size)
	n.visible=false
	figure.parts[part].add_child(n)
	inside.append(n)
	return n

func lump(sides=20):
	var s=SphereMesh.new()
	s.radial_segments=sides
	s.rings=sides/2
	return s

# A tube through places, so thick at each; its ends closed.
static func tube(points,radii,sides=8):
	var v=PackedVector3Array()
	var n=PackedVector3Array()
	var ix=PackedInt32Array()
	var side=Vector3.RIGHT
	var many=points.size()
	for i in many:
		var way=(points[mini(i+1,many-1)]-points[maxi(i-1,0)])
		way=way.normalized() if way.length_squared()>1e-12 else Vector3.UP
		side=side-way*side.dot(way)
		if side.length_squared()<1e-6: side=way.cross(Vector3.UP if absf(way.y)<.9 else Vector3.RIGHT)
		side=side.normalized()
		var up=way.cross(side)
		var r=radii[i] if radii is PackedFloat32Array or radii is Array else radii
		if i==0 or i==many-1: r*=.25
		for k in sides:
			var a=TAU*k/sides
			var out=side*cos(a)+up*sin(a)
			v.append(points[i]+out*r)
			n.append(out)
	for i in many-1:
		for k in sides:
			var a=i*sides+k
			var b=i*sides+(k+1)%sides
			ix.append_array([a,a+sides,b,b,a+sides,b+sides])
	var arrays=[]
	arrays.resize(Mesh.ARRAY_MAX)
	arrays[Mesh.ARRAY_VERTEX]=v
	arrays[Mesh.ARRAY_NORMAL]=n
	arrays[Mesh.ARRAY_INDEX]=ix
	return arrays

func piece(points,radii,sides=8):
	var m=ArrayMesh.new()
	m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,tube(points,radii,sides))
	return m

# A smooth way through places.
static func smooth(points,between):
	var out=PackedVector3Array()
	for i in points.size()-1:
		var a=points[maxi(i-1,0)]
		var b=points[i]
		var c=points[i+1]
		var d=points[mini(i+2,points.size()-1)]
		for k in between: out.append(b.cubic_interpolate(c,a,d,float(k)/between))
	out.append(points[points.size()-1])
	return out

var centre={}
func build(fig,plan):
	figure=fig
	for part in [PELVIS,ABDOMEN,THORAX]: centre[part]=Vector3(plan[part][0],plan[part][1],plan[part][2])
	inside=[]
	lungs=[]
	shown=false
	var bone=flesh("b39a76","7d4a38",0.,60.,.6)
	var pink=flesh("b9655a","94433f",.75,34.)
	var gut=flesh("c07f6c","a35a50",.85,46.)
	# The spine, bead by bead, and the ribs from it round to the breastbone, falling as they come forward.
	for part in [THORAX,ABDOMEN]:
		var from=1.24 if part==THORAX else 1.05
		var to=1.47 if part==THORAX else 1.23
		var y=from
		while y<to:
			put(part,lump(10),bone,Vector3(0,y,.074),Vector3(.040,.026,.036))
			y+=.030
	for k in 8:
		var top=1.462-k*.030
		var wide=[.090,.118,.134,.143,.147,.146,.141,.133][k]
		var deep=[.068,.080,.090,.097,.100,.099,.096,.092][k]
		for s in [-1.,1.]:
			var way=[]
			var ends=2.75 if k<6 else 2.1
			for i in 13:
				var a=ends*i/12.
				way.append(Vector3(sin(a)*wide*s,top-.050*sin(a*.5)*sin(a*.5)-.014*a,cos(a)*deep*.92+.004)-centre[THORAX])
			put(THORAX,piece(way,.0062,6),bone).position=Vector3.ZERO
	put(THORAX,lump(12),bone,Vector3(0,1.375,-.094),Vector3(.034,.150,.016))
	for s in [-1.,1.]:
		var l=put(THORAX,lump(),flesh("c08a84","8d5a5c",.5,52.),Vector3(.068*s,1.352,.004),Vector3(.112,.215,.150),Vector3(0,0,.10*s))
		lungs.append(l)
	heart=put(THORAX,lump(),flesh("7a1d1a","9a5a3a",.7,60.),Vector3(-.026,1.338,-.050),Vector3(.082,.112,.078),Vector3(.2,0,.55))
	# Under them the midriff; then liver and stomach, spleen and kidneys.
	put(ABDOMEN,lump(),flesh("6a2019","7f3024",.2,40.),Vector3(0,1.236,.0),Vector3(.262,.050,.190))
	put(ABDOMEN,lump(),flesh("5c1c15","701f18",.1,30.),Vector3(.052,1.190,-.016),Vector3(.165,.080,.132),Vector3(0,0,-.20))
	put(ABDOMEN,lump(),pink,Vector3(-.058,1.168,-.024),Vector3(.108,.086,.090),Vector3(0,0,.5))
	put(ABDOMEN,lump(12),flesh("55161c","6b2025",.1,40.),Vector3(-.104,1.185,.032),Vector3(.044,.086,.056))
	for s in [-1.,1.]: put(ABDOMEN,lump(12),flesh("6d2420","57201c",.1,40.),Vector3(.066*s,1.140,.050),Vector3(.050,.094,.042))
	# The bowel, wound to and fro in two layers, down into the pelvis; and the thicker gut that frames it.
	for part in [ABDOMEN,PELVIS]:
		var from=1.128 if part==ABDOMEN else 1.030
		var rows=5 if part==ABDOMEN else 4
		for layer in 2:
			var way=[]
			for j in rows:
				for i in 7:
					var t=i/6. if j%2==0 else 1.-i/6.
					var x=lerpf(-.088,.088,t)*(1.-.10*layer)*(1. if part==ABDOMEN else 1.-.10*j)
					way.append(Vector3(x+.006*sin(j*2.1+i*1.7),from-j*.026+.009*sin(i*2.3+j*1.3+layer),-.058+.030*layer+.34*x*x/.09+.010*sin(i*1.9+j*2.7))-centre[part])
			put(part,piece(smooth(way,3),.0150,8),gut).position=Vector3.ZERO
	var big=[]
	for p in [Vector3(.104,1.045,-.020),Vector3(.108,1.10,-.022),Vector3(.100,1.150,-.030),Vector3(.05,1.146,-.066),Vector3(-.02,1.138,-.074),Vector3(-.075,1.150,-.056),Vector3(-.108,1.12,-.020),Vector3(-.106,1.05,-.012)]: big.append(p-centre[ABDOMEN])
	put(ABDOMEN,piece(smooth(big,4),.0215,9),flesh("a8705c","8a4a44",.6,40.)).position=Vector3.ZERO
	loop_mesh=ArrayMesh.new()
	if loop==null:
		loop=MeshInstance3D.new()
		add_child(loop)
	loop.mesh=loop_mesh
	loop.material_override=flesh("bd7a68","9c5148",.85,46.)
	loop.visible=false

# Every frame: whether he is open, how he breathes and how his heart goes, and the loop outside him.
func update(open,m,dt,gore):
	var see=open and gore>0.
	if see!=shown:
		shown=see
		for n in inside: n.visible=see
	var loses=1.-clampf((m.blood-.45)/.55,0.,1.)
	# (It goes the quicker the less there is to drive, and stops with him.)
	var rate=0. if m.dead else 1.5+1.3*loses+.8*(1.-clampf(m.wind,0.,1.))
	beat=fmod(beat+rate*dt,1000.)
	if see:
		var c=fmod(beat,1.)
		heart.material_override.set_shader_parameter("swell",.035*(exp(-40.*(c-.12)*(c-.12))+.6*exp(-60.*(c-.38)*(c-.38))-.3))
		var air=sin(beat*TAU*.22)*(.5+.5*(1.-m.wind))
		for l in lungs: l.material_override.set_shader_parameter("swell",0. if m.dead else .040*air)
	var line=m.bowel
	# (It is seen going back in, though the wound is shut.)
	loop.visible=gore>0. and line.size()>=9
	if not loop.visible: return
	var points=PackedVector3Array()
	var long=0.
	for i in line.size()/3:
		points.append(Vector3(line[i*3],line[i*3+1],line[i*3+2]))
		if i: long+=points[i].distance_to(points[i-1])
	if long<.10:
		loop.visible=false
		return
	points=smooth(points,3)
	var radii=PackedFloat32Array()
	var full=clampf(long*5.,.5,1.)
	for i in points.size(): radii.append(.0150*full*(1.+.10*sin(i*.9)+.06*sin(i*2.3)))
	loop_mesh.clear_surfaces()
	loop_mesh.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,tube(points,radii,8))

# How strongly the blood is driven just now, about 1.
func pulse():
	var c=fmod(beat,1.)
	return .35+1.9*exp(-24.*(c-.16)*(c-.16))
