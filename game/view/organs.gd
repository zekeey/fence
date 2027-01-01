extends Node3D
const Style=preload("res://art/style.gd")
# What is inside a man: spine, lungs that breathe, a heart that beats, liver, stomach, bowel. They lie where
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
	return Style.made("organ",{"tint":Color(tint),"other":Color(other),"veins":veins,"grain":grain,"wet":wet})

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
	Style.declare(n,"innards","organs",self)
	# (A line round each, as round everything else in the game: else one lies in the other and none is to be told.)
	n.add_child(Style.ink(n,.7*3./(size.x+size.y+size.z)))
	figure.parts[part].add_child(n)
	inside.append(n)
	return n

func lump(sides=16):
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
	Style.declare(self,"innards","organs")
	figure=fig
	for part in [PELVIS,ABDOMEN,THORAX]: centre[part]=Vector3(plan[part][0],plan[part][1],plan[part][2])
	inside=[]
	lungs=[]
	shown=false
	var bone=flesh("b39a76","7d4a38",0.,60.,.6)
	var pink=flesh("d98a72","b8604e",.55,60.)
	var gut=flesh("dc957c","cc8068",.22,110.)
	# The spine, behind it all.
	put(THORAX,piece([Vector3(0,1.47,.074)-centre[THORAX],Vector3(0,1.36,.078)-centre[THORAX],Vector3(0,1.24,.074)-centre[THORAX]],.019,7),bone).position=Vector3.ZERO
	put(ABDOMEN,piece([Vector3(0,1.24,.074)-centre[ABDOMEN],Vector3(0,1.14,.070)-centre[ABDOMEN],Vector3(0,1.04,.074)-centre[ABDOMEN]],.019,7),bone).position=Vector3.ZERO
	# (The ribs and the breastbone are in the wall of his chest: where that is cut, art/body.gdshader draws them.)
	for s in [-1.,1.]:
		var l=put(THORAX,lump(),flesh("dc9a90","bb6f6c",.5,70.),Vector3(.068*s,1.352,-.006),Vector3(.118,.215,.168),Vector3(0,0,.10*s))
		lungs.append(l)
	heart=put(THORAX,lump(),flesh("8a2a24","b08a62",.7,60.),Vector3(-.026,1.338,-.050),Vector3(.082,.112,.078),Vector3(.2,0,.55))
	# Under them the midriff; then liver and stomach.
	put(ABDOMEN,lump(),flesh("8c2e22","a04030",.2,40.),Vector3(0,1.236,.0),Vector3(.262,.050,.190))
	put(ABDOMEN,lump(),flesh("7e2618","84342a",.1,30.),Vector3(.050,1.212,-.020),Vector3(.165,.080,.132),Vector3(0,0,-.20))
	put(ABDOMEN,lump(),pink,Vector3(-.056,1.200,-.026),Vector3(.108,.086,.090),Vector3(0,0,.5))
	# The bowel, wound to and fro in two layers, down into the pelvis; and the thicker gut that frames it.
	for part in [ABDOMEN,PELVIS]:
		var from=1.160 if part==ABDOMEN else 1.020
		var rows=10 if part==ABDOMEN else 5
		for layer in (2 if part==ABDOMEN else 1):
			var way=[]
			for j in rows:
				for i in 7:
					var t=i/6. if j%2==0 else 1.-i/6.
					var x=lerpf(-.092,.092,t)*(1.-.10*layer)*(1. if part==ABDOMEN else 1.-.10*j)
					way.append(Vector3(x,from-j*.0138+.0042*sin(i*2.3+j*1.3+layer),-.077+.022*layer+.30*x*x/.09+.007*sin(i*1.9+j*2.7))-centre[part])
			put(part,piece(smooth(way,2),.0076,6),gut).position=Vector3.ZERO
	var big=[]
	for p in [Vector3(.108,1.045,-.020),Vector3(.112,1.10,-.022),Vector3(.108,1.160,-.030),Vector3(.05,1.176,-.060),Vector3(-.02,1.172,-.066),Vector3(-.080,1.176,-.050),Vector3(-.112,1.13,-.020),Vector3(-.110,1.05,-.012)]: big.append(p-centre[ABDOMEN])
	put(ABDOMEN,piece(smooth(big,3),.0180,7),flesh("a8705c","8a4a44",.6,40.)).position=Vector3.ZERO
	loop_mesh=ArrayMesh.new()
	if loop==null:
		loop=MeshInstance3D.new()
		add_child(loop)
	loop.mesh=loop_mesh
	loop.material_override=flesh("bd7a68","9c5148",.85,46.)
	for c in loop.get_children(): c.free()
	loop.add_child(Style.ink(loop,.7))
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
