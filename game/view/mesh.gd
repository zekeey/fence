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

# A flat blade with a ridge down each side. It narrows from the guard and
# runs out to a sharp point. The edges line up with the guard.
func blade_mesh():
	var rows=[[-.100,.0165,.0036],[-.45,.0145,.0032],[-.80,.0120,.0027],[-1.00,.0092,.0023],[-1.08,.0058,.0018],[-1.137,0.,0.]]
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(-1)
	for k in rows.size()-1:
		var rings=[]
		for row in [rows[k],rows[k+1]]:
			var z=row[0]
			rings.append([Vector3(row[1],0,z),Vector3(0,row[2],z),Vector3(-row[1],0,z),Vector3(0,-row[2],z)])
		for n in 4:
			var m=(n+1)%4
			for v in [rings[0][n],rings[1][n],rings[1][m],rings[0][n],rings[1][m],rings[0][m]]:
				st.add_vertex(v)
	st.generate_normals()
	return st.commit()

func sword(parent):
	var n = node(parent)
	var steel = mat("d4dce0",.20,.55).duplicate()
	steel.cull_mode = BaseMaterial3D.CULL_DISABLED
	# Too thin to shadow itself without stripes.
	steel.disable_receive_shadows = true
	var hilt = mat("ae8851",.38,.6)
	mesh(n,blade_mesh(),Vector3.ZERO,Vector3.ONE,steel)
	capsule(n,Vector3(-.135,0,-.104),Vector3(.135,0,-.104),.0085,hilt)
	capsule(n,Vector3(0,0,.112),Vector3(0,0,-.095),.0145,"3a241c")
	oval(n,Vector3(0,0,.133),Vector3(.052,.034,.046),hilt,20)
	return n

func place_sword(n,p):
	n.transform=Transform3D(Basis(Vector3.UP,-p.yaw)*Basis(Vector3.RIGHT,p.pitch),vec(p.hand))

static func vec(a):
	return Vector3(a[0],a[1],a[2])
