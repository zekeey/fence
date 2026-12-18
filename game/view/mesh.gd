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

# Rows of [z, half width, half thickness] joined into a blade with a ridge, or
# with a flat middle when `flat` gives the share of the width it takes.
func forged(rows,flat=0.):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(-1)
	for k in rows.size()-1:
		var rings=[]
		for row in [rows[k],rows[k+1]]:
			var z=row[0]
			var w=row[1]
			var t=row[2]
			if flat>0.:
				rings.append([Vector3(w,0,z),Vector3(w*flat,t,z),Vector3(-w*flat,t,z),Vector3(-w,0,z),Vector3(-w*flat,-t,z),Vector3(w*flat,-t,z)])
			else:
				rings.append([Vector3(w,0,z),Vector3(0,t,z),Vector3(-w,0,z),Vector3(0,-t,z)])
		var count=rings[0].size()
		for n in count:
			var m=(n+1)%count
			for v in [rings[0][n],rings[1][n],rings[1][m],rings[0][n],rings[1][m],rings[0][m]]:
				st.add_vertex(v)
	st.generate_normals()
	return st.commit()

# Slim and springy. The blade has its own material, which bends it.
func rapier(parent):
	var n=node(parent)
	var rows=[]
	for k in 25:
		var u=k/24.
		rows.append([lerpf(-.070,-.9826,u),lerpf(.0105,.0048,pow(u,.8))*(1. if k<24 else 0.),lerpf(.0048,.0022,u)*(1. if k<24 else 0.)])
	var steel=ShaderMaterial.new()
	steel.shader=preload("res://art/spring.gdshader")
	var blade=mesh(n,forged(rows),Vector3.ZERO,Vector3.ONE,steel)
	blade.extra_cull_margin=.6
	var dark=mat("3f464c",.30,.7)
	var bright=mat("aab2b8",.25,.65)
	capsule(n,Vector3(0,0,.085),Vector3(0,0,-.058),.0125,"2a2320")
	oval(n,Vector3(0,0,.108),Vector3(.036,.036,.044),bright,18)
	capsule(n,Vector3(-.095,0,-.0904),Vector3(.095,0,-.0904),.0052,bright)
	# A shallow cup and one bow over the knuckles.
	var cup=SphereMesh.new()
	cup.radius=.055
	cup.height=.042
	cup.is_hemisphere=true
	cup.radial_segments=28
	cup.rings=8
	var shell=mesh(n,cup,Vector3(0,0,-.070),Vector3.ONE,dark.duplicate())
	shell.material_override.cull_mode=BaseMaterial3D.CULL_DISABLED
	shell.basis=Basis(Vector3.RIGHT,-PI*.5)
	var last=Vector3(0.,0.,.100)
	for k in range(1,9):
		var a=k/8.
		var p=Vector3(-.062*sin(a*PI*.82),0,lerpf(.100,-.0904,a))
		capsule(n,last,p,.0034,bright)
		last=p
	n.set_meta("spring",steel)
	return n

# Broad and heavy, with a blunt stretch above the guard and a wide groove.
func greatsword(parent):
	var n=node(parent)
	var steel=mat("9aa3aa",.30,.6).duplicate()
	steel.cull_mode=BaseMaterial3D.CULL_DISABLED
	var rows=[[-.119,.026,.0085],[-.200,.026,.0085],[-.235,.046,.0078],[-.60,.0435,.0070],[-1.00,.0400,.0060],[-1.12,.0380,.0054],[-1.23,.0235,.0040],[-1.2953,0.,0.]]
	mesh(n,forged(rows,.62),Vector3.ZERO,Vector3.ONE,steel)
	var groove=mat("5d666e",.38,.6).duplicate()
	groove.cull_mode=BaseMaterial3D.CULL_DISABLED
	mesh(n,forged([[-.25,.010,.0086],[-.60,.0095,.0078],[-.86,.0070,.0068],[-.90,0.,.0062]],.8),Vector3.ZERO,Vector3.ONE,groove)
	var iron=mat("4a4f55",.42,.65)
	box(n,Vector3(0,0,-.119),Vector3(.34,.026,.030),iron)
	for side in [-1.,1.]:
		oval(n,Vector3(.168*side,0,-.122),Vector3(.034,.036,.046),iron,14)
	box(n,Vector3(0,0,-.165),Vector3(.056,.024,.062),"33241b")
	capsule(n,Vector3(0,0,.125),Vector3(0,0,-.104),.0168,"33241b")
	oval(n,Vector3(0,0,.152),Vector3(.066,.044,.052),iron,18)
	return n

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
