extends Node3D
# One fighter as he is drawn: a plain dressed figure, one shell for each part
# of the simulated body, set where the simulation has that part. Wounds are
# holes cut in the shell and blood running from them (art/body.gdshader).
const SEGS=29
enum {PELVIS,ABDOMEN,THORAX,NECK,HEAD,CLAV_R,UPPER_R,FORE_R,HAND_R,FINGERS_R,TIPS_R,THUMB_R,THUMBTIP_R,CLAV_L,UPPER_L,FORE_L,HAND_L,FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L,THIGH_R,SHIN_R,FOOT_R,TOES_R,THIGH_L,SHIN_L,FOOT_L,TOES_L}
# Rings down each part in the reference pose, metres: height, half width
# across, half depth, and how far forward its middle lies.
const RINGS={
	PELVIS:[[1.075,.118,.090,0],[1.05,.136,.100,0],[1.0,.156,.112,.004],[.94,.166,.118,.010],[.89,.150,.112,.012],[.86,.100,.090,.010]],
	ABDOMEN:[[1.27,.135,.095,0],[1.24,.150,.106,0],[1.17,.143,.101,0],[1.09,.138,.099,0],[1.03,.142,.104,.002],[1.0,.120,.090,.002]],
	THORAX:[[1.525,.055,.050,.006],[1.505,.100,.072,.006],[1.475,.150,.092,.004],[1.43,.176,.108,0],[1.36,.179,.119,0],[1.28,.163,.113,0],[1.22,.148,.104,0],[1.20,.120,.085,0]],
	NECK:[[1.63,.046,.050,0],[1.60,.052,.056,.002],[1.53,.056,.058,.006],[1.48,.064,.062,.008]],
	HEAD:[[1.802,.018,.022,.004],[1.795,.045,.055,.004],[1.77,.068,.084,.002],[1.73,.079,.097,0],[1.69,.079,.096,-.004],[1.655,.073,.088,-.010],[1.62,.060,.072,-.020],[1.59,.042,.050,-.032],[1.578,.020,.024,-.038]],
	UPPER_R:[[1.475,.030,.034,0],[1.455,.050,.054,0],[1.40,.058,.062,0],[1.30,.051,.055,0],[1.20,.044,.047,0],[1.13,.042,.044,0],[1.105,.028,.030,0]],
	FORE_R:[[1.165,.028,.030,0],[1.145,.040,.042,0],[1.07,.045,.045,0],[.98,.037,.038,0],[.90,.029,.032,0],[.865,.027,.031,0]],
	HAND_R:[[.880,.022,.028,0],[.855,.019,.036,-.002],[.815,.017,.042,-.002],[.785,.015,.040,-.002],[.775,.010,.032,-.002]],
	THIGH_R:[[.93,.050,.060,.004],[.90,.080,.088,.004],[.82,.090,.094,.002],[.70,.077,.083,0],[.58,.061,.066,0],[.51,.055,.060,0],[.48,.036,.040,0]],
	SHIN_R:[[.545,.034,.040,0],[.515,.052,.057,0],[.44,.055,.061,.010],[.33,.051,.057,.012],[.20,.039,.044,.006],[.10,.038,.045,.004],[.07,.030,.036,.004]],
}
const MIRROR={UPPER_L:UPPER_R,FORE_L:FORE_R,HAND_L:HAND_R,THIGH_L:THIGH_R,SHIN_L:SHIN_R}
# How the part is dressed.
const CLOTH=[PELVIS,THIGH_R,THIGH_L,SHIN_R,SHIN_L]
const SKIN=[NECK,HEAD,HAND_R,FINGERS_R,TIPS_R,THUMB_R,THUMBTIP_R,HAND_L,FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L]
var parts=[]
var materials=[]
var first=0
var hidden_head=false

func material(color,rough=.8):
	var m=ShaderMaterial.new()
	m.shader=preload("res://art/body.gdshader")
	m.set_shader_parameter("tint",Color(color))
	m.set_shader_parameter("rough",rough)
	m.set_shader_parameter("metal",0.)
	m.set_shader_parameter("drained",Color(color).lerp(Color("8d8a86"),.6))
	return m

# A shell of rings, each an ellipse, closed at both ends.
func shell(rings,centre,x):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(0)
	var sides=18
	var at=func(row,k):
		var a=TAU*k/sides
		return Vector3(x+row[1]*sin(a),row[0],row[3]-row[2]*cos(a))-centre
	for i in rings.size()-1:
		for k in sides:
			var a=at.call(rings[i],k)
			var b=at.call(rings[i],k+1)
			var c=at.call(rings[i+1],k+1)
			var d=at.call(rings[i+1],k)
			for v in [a,c,b,a,d,c]:
				st.add_vertex(v)
	for end in [0,rings.size()-1]:
		var row=rings[end]
		var mid=Vector3(x,row[0]+(.006 if end==0 else -.006),row[3])-centre
		for k in sides:
			var a=at.call(row,k)
			var b=at.call(row,k+1)
			for v in ([mid,a,b] if end==0 else [mid,b,a]):
				st.add_vertex(v)
	st.index()
	st.generate_normals()
	return st.commit()

func add(parent,mesh,mat,at=Vector3.ZERO,size=Vector3.ONE):
	var n=MeshInstance3D.new()
	n.mesh=mesh
	n.material_override=mat
	n.position=at
	n.scale=size
	parent.add_child(n)
	return n

func ball(parent,mat,at,size):
	var m=SphereMesh.new()
	m.radial_segments=16
	m.rings=8
	return add(parent,m,mat,at,size)

func rod(parent,mat,a,b,r):
	var m=CapsuleMesh.new()
	m.radius=r
	m.height=a.distance_to(b)+2*r
	m.radial_segments=10
	m.rings=3
	var n=add(parent,m,mat,(a+b)*.5)
	var up=(b-a).normalized()
	var side=up.cross(Vector3.FORWARD if absf(up.z)<.9 else Vector3.RIGHT).normalized()
	n.basis=Basis(side,up,side.cross(up))
	return n

func vec(a,k=0):
	return Vector3(a[k],a[k+1],a[k+2])

func build(shapes,owner_id,colors):
	hidden_head=false
	for c in get_children():
		c.queue_free()
	parts=[]
	materials=[]
	first=-1
	for i in shapes.bodies.size():
		if int(shapes.bodies[i].owner)==owner_id and first<0:
			first=i
	var plan=shapes.plan
	for seg in SEGS:
		var n=Node3D.new()
		add_child(n)
		parts.append(n)
		var centre=vec(plan[seg],0)
		var color=colors.jacket
		if seg in CLOTH:
			color=colors.hose
		if seg in SKIN:
			color=colors.skin
		if seg in [FOOT_R,FOOT_L,TOES_R,TOES_L]:
			color=colors.boot
		if seg in [SHIN_R,SHIN_L]:
			color=colors.boot
		var mat=material(color,.62 if seg in SKIN else (.45 if color==colors.boot else .88))
		materials.append(mat)
		var from=MIRROR.get(seg,seg)
		var x=centre.x if from in [UPPER_R,FORE_R,HAND_R,THIGH_R,SHIN_R] else 0.
		if RINGS.has(from):
			add(n,shell(RINGS[from],centre,x),mat)
		var s=-1. if (seg>=CLAV_L and seg<=THUMBTIP_L) or seg>=THIGH_L else 1.
		match seg:
			CLAV_R,CLAV_L:
				ball(n,mat,Vector3(.175*s,1.452,.0)-centre,Vector3(.128,.118,.128))
				rod(n,mat,Vector3(.06*s,1.468,0)-centre,Vector3(.16*s,1.462,0)-centre,.040)
			FINGERS_R,FINGERS_L,TIPS_R,TIPS_L:
				var tips=seg in [TIPS_R,TIPS_L]
				for k in 4:
					var z=-.030+.019*k
					var top=.732 if tips else .782
					var long=[.036,.042,.040,.030][k] if tips else .048
					rod(n,mat,Vector3(.185*s,top,z)-centre,Vector3(.185*s,top-long,z)-centre,.0085 if tips else .0095)
			THUMB_R,THUMB_L:
				rod(n,mat,Vector3(.180*s,.855,-.032)-centre,Vector3(.175*s,.815,-.057)-centre,.0125)
			THUMBTIP_R,THUMBTIP_L:
				rod(n,mat,Vector3(.175*s,.815,-.057)-centre,Vector3(.172*s,.790,-.068)-centre,.0110)
			FOOT_R,FOOT_L:
				ball(n,mat,Vector3(.09*s,.045,-.035)-centre,Vector3(.088,.088,.250))
				ball(n,mat,Vector3(.09*s,.038,.035)-centre,Vector3(.076,.076,.085))
			TOES_R,TOES_L:
				ball(n,mat,Vector3(.09*s,.027,-.165)-centre,Vector3(.092,.054,.120))
			HEAD:
				# A face, so that one sees which way he looks; and his hair.
				var hair=material(colors.hair,.9)
				materials.append(hair)
				ball(n,mat,Vector3(0,1.675,-.103)-centre,Vector3(.020,.040,.030))
				for e in [-1.,1.]:
					ball(n,material("20242a",.3),Vector3(.030*e,1.702,-.091)-centre,Vector3(.020,.011,.010))
				ball(n,hair,Vector3(0,1.742,.016)-centre,Vector3(.172,.135,.196))
			PELVIS:
				var belt=material(colors.boot,.4)
				materials.append(belt)
				add(n,shell([[1.045,.143,.106,.002],[1.040,.147,.110,.002],[1.008,.160,.118,.004],[1.002,.154,.112,.004]],centre,0.),belt)

func place(b):
	for seg in SEGS:
		var k=(first+seg)*7
		parts[seg].transform=Transform3D(Basis(Quaternion(b[k+3],b[k+4],b[k+5],b[k+6]).normalized()),Vector3(b[k],b[k+1],b[k+2]))

func bone(seg):
	return parts[seg].global_transform

# His wounds as the simulation has them, for the shells they are in.
func wound(list,now,gore):
	var holes={}
	var bleeds={}
	for w in list:
		var seg=int(w[0])
		if int(w[1])==0 and w[2]<.001:
			continue
		var at=vec(w,7)
		var inward=vec(w,10)
		var along=vec(w,13)
		var age=(now-w[6])/240.
		# Neighbours share the skin over a joint.
		for part in near(seg):
			if int(w[1])>0 and part==seg:
				if not holes.has(part):
					holes[part]=[]
				if holes[part].size()<16:
					var half=(.5*w[3]) if int(w[1])==1 else maxf(.010,w[3]*.5)
					var gape=clampf(.0016+w[2]*.09,.002,.009) if int(w[1])==1 else .0035
					holes[part].append([at-inward*.03,at+inward*clampf(w[2],.006,.4),along,half,gape])
			if not bleeds.has(part):
				bleeds[part]=[]
			if bleeds[part].size()<12 and w[4]>.00003:
				var run=clampf(age*.05,0.,.05+clampf(w[4]*25.,0.,.38))
				bleeds[part].append([at,run,-inward,clampf(1.2-age*.01,.35,1.)])
	for seg in SEGS:
		var m=materials_of(seg)
		var h=holes.get(seg,[])
		m.set_shader_parameter("holes",h.size())
		if h.size():
			var from=PackedVector4Array()
			var to=PackedVector4Array()
			var edge=PackedVector4Array()
			for x in h:
				from.append(Vector4(x[0].x,x[0].y,x[0].z,x[4]))
				to.append(Vector4(x[1].x,x[1].y,x[1].z,1.))
				edge.append(Vector4(x[2].x,x[2].y,x[2].z,x[3]))
			while from.size()<16:
				from.append(Vector4(0,-99,0,.001)); to.append(Vector4(0,-98,0,0)); edge.append(Vector4(1,0,0,.001))
			m.set_shader_parameter("hole_from",from)
			m.set_shader_parameter("hole_to",to)
			m.set_shader_parameter("hole_edge",edge)
		var r=bleeds.get(seg,[])
		m.set_shader_parameter("bleeds",r.size())
		m.set_shader_parameter("gore",gore)
		if r.size():
			var at=PackedVector4Array()
			var out=PackedVector4Array()
			var way=PackedVector3Array()
			for x in r:
				at.append(Vector4(x[0].x,x[0].y,x[0].z,x[1]))
				out.append(Vector4(x[2].x,x[2].y,x[2].z,x[3]))
				way.append(Vector3.DOWN)
			while at.size()<12:
				at.append(Vector4(0,-99,0,0)); out.append(Vector4(0,1,0,0)); way.append(Vector3.DOWN)
			m.set_shader_parameter("bleed_at",at)
			m.set_shader_parameter("bleed_out",out)
			m.set_shader_parameter("bleed_way",way)

func near(seg):
	match seg:
		PELVIS: return [PELVIS,ABDOMEN,THIGH_R,THIGH_L]
		ABDOMEN: return [ABDOMEN,PELVIS,THORAX]
		THORAX: return [THORAX,ABDOMEN,NECK,CLAV_R,CLAV_L]
		NECK: return [NECK,THORAX,HEAD]
		HEAD: return [HEAD,NECK]
	if seg in [CLAV_R,CLAV_L]:
		return [seg,seg+1,THORAX]
	if seg in [UPPER_R,UPPER_L,FORE_R,FORE_L,THIGH_R,THIGH_L,SHIN_R,SHIN_L]:
		return [seg,seg+1]
	return [seg]

func materials_of(seg):
	return parts[seg].get_child(0).material_override

# Colour goes out of him with his blood.
func pale(blood):
	for m in materials:
		m.set_shader_parameter("drain",clampf((.9-blood)*2.,0.,1.))

func hide_head(yes):
	if yes==hidden_head:
		return
	hidden_head=yes
	for seg in [HEAD,NECK]:
		parts[seg].visible=not yes
