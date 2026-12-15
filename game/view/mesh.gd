extends RefCounted
# Local axes. Profiles grow along Y. Features facing forward point down -Z.
var mats = {}
var cache = {}

func mat(color, rough = .85, metal = 0.0):
	if color is Material:
		return color
	var key = str(color, rough, metal)
	if mats.has(key):
		return mats[key]
	var m = StandardMaterial3D.new()
	m.albedo_color = Color(color)
	m.roughness = rough
	m.metallic = metal
	mats[key] = m
	return m

func node(parent, p = Vector3.ZERO):
	var n = Node3D.new()
	parent.add_child(n)
	n.position = p
	return n

func mesh(parent, model, p, size, color):
	var n = MeshInstance3D.new()
	n.mesh = model
	n.material_override = mat(color)
	parent.add_child(n)
	n.position = p
	n.scale = size
	return n

func box(parent, p, size, color):
	if not cache.has("box"):
		cache.box = BoxMesh.new()
	return mesh(parent,cache.box,p,size,color)

func oval(parent, p, size, color, sides=16):
	if not cache.has(sides):
		var m = SphereMesh.new()
		m.radial_segments = sides
		m.rings = int(sides / 2.0)
		cache[sides] = m
	return mesh(parent,cache[sides],p,size,color)

func align(n, a, b):
	var axis = (b-a).normalized()
	if axis.length_squared() < .5:
		return
	var side = axis.cross(Vector3.FORWARD if abs(axis.z) < .95 else Vector3.RIGHT).normalized()
	n.transform = Transform3D(Basis(side,axis,side.cross(axis)).scaled_local(Vector3(1,a.distance_to(b),1)),(a+b)*.5)

func rod(parent, a, b, radius, color, sides=12):
	var key = str("rod",radius,"_",sides)
	if not cache.has(key):
		var m = CylinderMesh.new()
		m.top_radius = radius
		m.bottom_radius = radius
		m.radial_segments = sides
		m.height = 1
		cache[key] = m
	var n = mesh(parent,cache[key],a,Vector3.ONE,color)
	align(n,a,b)
	return n

func capsule(parent,a,b,r,color):
	var m = CapsuleMesh.new()
	m.radius = r
	m.height = (b-a).length()+2*r
	m.radial_segments = 12
	m.rings = 3
	var n = mesh(parent,m,(a+b)*.5,Vector3.ONE,color)
	var up = (b-a).normalized()
	var side = up.cross(Vector3.UP if abs(up.y)<.95 else Vector3.RIGHT).normalized()
	n.basis = Basis(side,up,side.cross(up))
	return n

func sword(parent):
	var n = node(parent)
	var steel = mat("d4dce0",.23,.38)
	var hilt = mat("ae8851",.38,.6)
	capsule(n,Vector3(0,0,-.104),Vector3(0,0,-1.13),.014,steel)
	capsule(n,Vector3(-.143,0,-.104),Vector3(.143,0,-.104),.015,hilt)
	capsule(n,Vector3(0,0,.112),Vector3(0,0,-.095),.021,"3a241c")
	capsule(n,Vector3(0,0,.115),Vector3(0,0,.135),.034,hilt)
	return n

func place_sword(n,p):
	n.transform=Transform3D(Basis(Vector3.UP,-p.yaw)*Basis(Vector3.RIGHT,p.pitch),vec(p.hand))

static func vec(a):
	return Vector3(a[0],a[1],a[2])
