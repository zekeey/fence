extends Node3D
const Style=preload("res://art/style.gd")
var g=preload("res://view/mesh.gd").new()
var stone={}
var rng=RandomNumberGenerator.new()
var sun
var env
var floor_mesh
var contacts=PackedVector4Array()
var buildings

# Where the fighters stand on the floor, for the soft shadow under them.
func update_contacts(points):
	for i in mini(points.size(),12):
		contacts[i]=points[i]
	floor_mesh.material_override.set_shader_parameter("contacts",contacts)

func surface(color):
	if not stone.has(color):
		stone[color]=Style.made("stone",{"tint":Color(color)})
	return stone[color]

func block(n,x,y,z,w,h,d,c):
	return g.box(n,Vector3(x,y,z),Vector3(w,h,d),surface(c))

func build_arch(n,x):
	var radius=1.205
	var height=2.56
	var slices=17
	for i in slices:
		var points=PackedVector2Array()
		var a=i*PI/slices+.001
		var b=(i+1)*PI/slices-.001
		for j in [a,b]:
			points.append(Vector2(cos(j),sin(j))*radius)
		var outer=radius+(.205 if i!=8 else .247)
		for j in [b,a]:
			points.append(Vector2(cos(j),sin(j))*outer)
		var stone_color=["8b826f","807968","978a75","8d826e"][rng.randi_range(0,3)]
		prism(n,Vector3(x,height,.03),points,.48,surface(stone_color))
		var pts=PackedVector2Array([points[3],points[2],Vector2(points[2].x,1.74),Vector2(points[3].x,1.74)])
		prism(n,Vector3(x,height,0),pts,.38,surface("cbbc9e"))
	for k in [-1,1]:
		for j in 2:
			block(n,x+k*(.535+j*.06),5.74,-.02,.065,1.56,.32,"685c49")
		block(n,x+k*.295,5.74,-.22,.56,1.44,.1,"3c4237")
		for r in 6:
			block(n,x+k*(.07+r*.09),5.74,-.158,.08,1.4,.02,"4e5040" if r%3 else "454a3e")
		for h in [5.25,6.17]:
			block(n,x+k*.295,h,-.135,.53,.064,.05,"34382c")
	block(n,x,6.61,.02,1.58,.15,.48,"736854")
	block(n,x,4.93,.06,1.53,.13,.55,"8b7b64")
	block(n,x,5.72,-.30,1.25,1.6,.10,"2b281e")

func prism(n,p,poly,depth,material):
	var m=SurfaceTool.new()
	m.begin(Mesh.PRIMITIVE_TRIANGLES)
	var points=[]
	for z in [depth/2,-depth/2]:
		for v in poly:
			points.append(Vector3(v.x,v.y,z))
	for k in [0,1,2,0,2,3,6,5,4,7,6,4,0,4,5,0,5,1,1,5,6,1,6,2,2,6,7,2,7,3,3,7,4,3,4,0]:
		m.add_vertex(points[k])
	m.generate_normals()
	g.mesh(n,m.commit(),p,Vector3.ONE,material)

func column(n,x):
	var m=surface("948b79")
	g.rod(n,Vector3(x,.25,0),Vector3(x,2.37,0),.149,m,14)
	for row in [[.09,.18,.52],[.205,.06,.44],[2.405,.08,.40],[2.50,.115,.54],[2.58,.06,.59]]:
		block(n,x,row[0],0,row[2],row[1],row[2],"877c67")
	for row in [[.28,.08,.217],[.34,.06,.18],[2.30,.045,.184],[2.355,.065,.212]]:
		g.rod(n,Vector3(x,row[0]-row[1]*.5,0),Vector3(x,row[0]+row[1]*.5,0),row[2],m,14)
	for k in 4:
		var angle=k*PI*.5+.7854
		g.oval(n,Vector3(x+.19*sin(angle),2.39,.19*cos(angle)),Vector3(.12,.14,.12),m,6)

func wing(parent,i):
	var n=g.node(parent)
	n.rotation.y=PI*.5*i
	n.position=n.basis*Vector3(0,0,-6.04)
	block(n,0,2.3,-2.12,16.6,4.6,.40,"908168")
	# An iron grille closes the arches: the fight stays in the court (Duel::yard).
	var iron=g.mat("2b2826",.55,.7)
	for h in [.16,1.12,2.08]:
		g.rod(n,Vector3(-5.8,h,.24),Vector3(5.8,h,.24),.016,iron,6)
	for j in range(-38,39):
		g.rod(n,Vector3(j*.152,.0,.24),Vector3(j*.152,2.2,.24),.009,iron,4)
	block(n,0,4.20,-1.06,14,.23,2.08,"786d58")
	for j in range(-2,3):
		var x=2.416*j
		column(n,x-1.208)
		build_arch(n,x)
		if j%2==0:
			block(n,x,1.10,-1.87,1.21,2.2,.14,"372b20")
			for r in 8:
				block(n,x-.5+r*.143,1.09,-1.788,.138,2.18,.037,"4c3b2b" if r%2 else "47392a")
			for h in [.34,1.75]:
				block(n,x,h,-1.75,1.15,.073,.04,"292620")
			for sign_x in [-1,1]:
				block(n,x+sign_x*.67,1.17,-1.78,.18,2.34,.31,"746650")
			block(n,x,2.34,-1.76,1.66,.2,.34,"756750")
		else:
			block(n,x,.38,-1.51,1.64,.13,.48,"78715e")
			for k in [-1,1]:
				block(n,x+k*.55,.17,-1.51,.11,.35,.40,"82725f")
		for k in [-1,1]:
			var w=x+k*.945
			block(n,w,5.81,-.06,.61,2.25,.36,"cbbc9e")
	block(n,0,4.51,-.06,12.45,.72,.36,"cbbc9e")
	block(n,0,6.84,-.06,12.45,.58,.36,"cbbb9c")
	for band in [[4.19,.09,.56],[4.34,.06,.5],[4.68,.16,.65],[4.78,.06,.53],[7.06,.17,.54],[7.28,.17,.86]]:
		block(n,0,band[0],0,12.55,band[1],band[2],"8e8169")
	for j in range(-19,20):
		block(n,j*.316,7.17,.23,.122,.24,.54,"5e4934")
	block(n,0,7.5,-.31,12.63,.21,1.90,"884c36").rotation.x=.23
	for j in 40:
		var x=rng.randf_range(-5.9,5.9)
		var y=rng.randf_range(4.39,4.48)
		block(n,x,y,.121,rng.randf_range(.04,.21),rng.randf_range(.03,.14),.004,"ad9a79")

func cypress(parent,x,z):
	var pos=Vector3(x,0,z)
	g.rod(parent,pos,pos+Vector3.UP*.48,.228,surface("975539"))
	g.rod(parent,pos+Vector3.UP*.41,pos+Vector3.UP*.51,.26,surface("a86749"))
	g.rod(parent,pos,pos+Vector3.UP*2,.049,"493420")
	for k in 34:
		var h=rng.randf_range(.61,2.45)
		var width=.29-.066*h
		var off=Vector3(rng.randf_range(-width,width),h,rng.randf_range(-width,width))
		var leaf=g.oval(parent,pos+off,Vector3(width*1.9,.87,width*1.9),surface(["343c28","454a2d","555c38","394327"][k%4]),8)
		leaf.rotation.z=-off.x*.9

# Merge static architecture by material. Keep source geometry editable above.
func batch(parent):
	var groups={}
	var owners={}
	for obj in parent.find_children("*","MeshInstance3D",true,false):
		var material=obj.material_override
		if not groups.has(material):
			groups[material]=SurfaceTool.new()
			owners[material]=[]
		owners[material].append(obj)
		groups[material].append_from(obj.mesh,0,obj.global_transform)
	for material in groups:
		var merged=groups[material].commit()
		if merged:
			g.mesh(parent,merged,Vector3.ZERO,Vector3.ONE,material)
			for old in owners[material]:
				old.free()

func _ready():
	Style.declare(self,"place","court")
	contacts.resize(12)
	rng.seed=433
	env=WorldEnvironment.new()
	env.environment=Environment.new()
	var e=env.environment
	e.background_mode=Environment.BG_COLOR
	e.background_color=Color("ceddeb")
	e.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	e.ambient_light_color=Color("e4ebf3")
	e.ambient_light_energy=.60
	e.tonemap_mode=Environment.TONE_MAPPER_FILMIC
	e.tonemap_exposure=1.05
	e.tonemap_white=3.
	add_child(env)
	sun=DirectionalLight3D.new()
	add_child(sun)
	sun.rotation_degrees=Vector3(-50,-53,0)
	sun.shadow_enabled=true
	# (In the shade of the court one has to see a blade, too.)
	sun.shadow_opacity=.62
	sun.shadow_bias=.027
	sun.shadow_normal_bias=1.0
	sun.directional_shadow_max_distance=24.
	sun.light_color=Color("fff0d5")
	sun.light_energy=.78
	var bounce=DirectionalLight3D.new()
	bounce.rotation_degrees=Vector3(-38,130,0)
	bounce.light_color=Color("cbdff1")
	bounce.light_energy=.21
	add_child(bounce)
	floor_mesh=g.box(self,Vector3(0,-.06,0),Vector3(25,.12,25),Style.made("paving"))
	buildings=g.node(self)
	for i in 4:
		wing(buildings,i)
	# (Behind the grille, where nobody walks into them.)
	for x in [-6.9,6.9]:
		for z in [-6.9,6.9]:
			cypress(buildings,x,z)
	batch(buildings)
