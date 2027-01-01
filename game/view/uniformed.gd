extends Node3D
# The second costume, in uniform: a sculpted model (docs/FIGHTER.md), one rigid shell for each part
# of the simulated body, set where the simulation has that part. Wounds are
# holes cut in the shell and blood running from them (art/body.gdshader).
const SEGS=29
const Style=preload("res://art/style.gd")
const Model=preload("res://view/fighter_model.gd")
var model={}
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
var skins=[]             # Of these, his skin: it is that which goes pale.
var first=0
var hidden_head=false
var organs
var centres=[]
# How thick what he wears is, his skin, the fat under it, and all of it down to the hollow of the trunk, m.
const LAYERS={PELVIS:[.0022,.0028,.0110,.030],ABDOMEN:[.0016,.0028,.0120,.028],THORAX:[.0016,.0026,.0060,.022],HEAD:[0.,.0030,.0015,.5],NECK:[0.,.0026,.0030,.5]}
# The bone in the middle of a limb: its radius, and from where to where in the reference pose (the right side).
const BONES={UPPER_R:[.0125,[.185,1.44,0],[.185,1.13,0]],FORE_R:[.0135,[.185,1.13,0],[.185,.87,0]],THIGH_R:[.0165,[.085,.93,0],[.085,.50,0]],SHIN_R:[.0190,[.085,.50,-.004],[.085,.09,-.004]],CLAV_R:[.0090,[.05,1.470,-.02],[.18,1.468,0]],HAND_R:[.0070,[.182,.87,0],[.182,.78,0]]}

func material(color,rough=.8):
	return Style.made("body",{"tint":Color(color),"rough":rough,"metal":0.,"drained":Color(color).lerp(Color("8d8a86"),.6)})

# A shell of rings, each an ellipse, closed at its ends (first and last), but where they lie inside a neighbour.
func shell(rings,centre,x,ends=[true,true]):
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
		if not ends[0 if end==0 else 1]: continue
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
	Style.declare(self,"sculpted","uniformed")
	hidden_head=false
	for c in get_children():
		c.queue_free()
	parts=[]
	materials=[]
	skins=[]
	centres=[]
	bands={}
	bloodied=0.
	extras={}
	torn={}
	grasp=Grasp.new()
	stains.clear()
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
		centres.append(centre)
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
		materials.append([mat])
		if seg in SKIN: skins.append(mat)
		var of=LAYERS.get(seg,[.0014,.0024,.0050,.5])
		if seg in SKIN: of=[0.,of[1],of[2],of[3]]
		mat.set_shader_parameter("layers",Vector4(of[0],of[1],of[2],of[3]))
		mat.set_shader_parameter("under",colors.skin)
		var from=MIRROR.get(seg,seg)
		var x=centre.x if from in [UPPER_R,FORE_R,HAND_R,THIGH_R,SHIN_R] else 0.
		if RINGS.has(from):
			add(n,shell(RINGS[from],centre,x,{ABDOMEN:[false,false],THORAX:[true,false],PELVIS:[false,true]}.get(seg,[true,true])),mat)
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
				extras[HEAD]=[hair]
				hair.set_shader_parameter("layers",Vector4(.004,.003,.0015,.5))
				hair.set_shader_parameter("under",colors.skin)
				ball(n,mat,Vector3(0,1.675,-.103)-centre,Vector3(.020,.040,.030))
				for e in [-1.,1.]:
					ball(n,material("20242a",.3),Vector3(.030*e,1.702,-.091)-centre,Vector3(.020,.011,.010))
				ball(n,hair,Vector3(0,1.742,.016)-centre,Vector3(.172,.135,.196))
			PELVIS:
				var belt=material(colors.boot,.4)
				extras[PELVIS]=[belt]
				belt.set_shader_parameter("layers",Vector4(.0050,.0028,.0110,.034))
				belt.set_shader_parameter("under",colors.skin)
				add(n,shell([[1.045,.143,.106,.002],[1.040,.147,.110,.002],[1.008,.160,.118,.004],[1.002,.154,.112,.004]],centre,0.),belt)

		if not model.is_empty(): Model.apply(self,seg,model,colors)

	organs=preload("res://view/organs.gd").new()
	add_child(organs)
	organs.build(self,plan)

# ---- Linen, that was wound round his wounds between two bouts: a few turns on each part that has one, drawn tight. ----
var bands={}
var extras={}            # What is worn over a part and is cut with it: his belt, his hair.
var stains=preload("res://view/stains.gd").new()
var torn={}              # Of each wound, where it is in the parts beside the one it was made in: there it stays.
var bloodied=0.          # How long his free hand has been at a wound.
const SAME={UPPER_L:UPPER_R,FORE_L:FORE_R,HAND_L:HAND_R,THIGH_L:THIGH_R,SHIN_L:SHIN_R}

func dressed(m):
	for k in bands: bands[k][0].queue_free()
	bands={}
	bloodied=0.
	var worst={}
	for w in m.wounds:
		var seg=int(w[0])
		var y=(parts[seg].global_transform.affine_inverse()*vec(w,7)).y+centres[seg].y
		# (Where no linen would hold it goes to the next part: the shoulder, the fingers, the foot.)
		if seg in [CLAV_R,CLAV_L]: seg=seg+1; y=1.36
		elif seg in [FINGERS_R,TIPS_R,THUMB_R,THUMBTIP_R]: seg=HAND_R; y=.82
		elif seg in [FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L]: seg=HAND_L; y=.82
		elif seg in [FOOT_R,TOES_R]: seg=SHIN_R; y=.13
		elif seg in [FOOT_L,TOES_L]: seg=SHIN_L; y=.13
		if not worst.has(seg) or w[2]>worst[seg][0]: worst[seg]=[w[2],y]
	for seg in worst: wind(seg,worst[seg][1])

# How stout the part is at that height, as its rings have it.
func ring_at(seg,y):
	var rows=RINGS[SAME.get(seg,seg)]
	for i in rows.size()-1:
		if y<=rows[i][0] and y>=rows[i+1][0]:
			var t=(rows[i][0]-y)/maxf(rows[i][0]-rows[i+1][0],1e-6)
			return [y,lerpf(rows[i][1],rows[i+1][1],t),lerpf(rows[i][2],rows[i+1][2],t),lerpf(rows[i][3],rows[i+1][3],t)]
	return rows[0] if y>rows[0][0] else rows[rows.size()-1]

func wind(seg,height):
	var rows=RINGS[SAME.get(seg,seg)]
	var half={HEAD:.022,HAND_R:.030,NECK:.030,FORE_R:.042,UPPER_R:.052,SHIN_R:.055}.get(SAME.get(seg,seg),.060)
	# (Not over the end of the part, where it would stand off.)
	var y=clampf(height,rows[rows.size()-2][0]+half,rows[1][0]-half) if seg!=HEAD else clampf(height,1.728,1.752)
	var x=centres[seg].x if SAME.get(seg,seg) in [UPPER_R,FORE_R,HAND_R,THIGH_R,SHIN_R] else 0.
	var n=Node3D.new()
	var turns=[]
	for k in 6:
		var r=ring_at(seg,y+half*(1.-k*.4))
		var tight=.0045 if k in [0,5] else .0065
		turns.append([r[0],r[1]+tight,r[2]+tight,r[3]])
	var mat=material("a89c84",.95)
	add(n,shell(turns,centres[seg],x),mat)
	# The end of it, tucked under.
	if not seg in [HAND_R,HAND_L]:
		var top=ring_at(seg,y+half*.55)
		add(n,shell([[0.,.012,.003,0],[-half*.8,.010,.003,0]],Vector3.ZERO,0.),mat,Vector3(x+top[1]*.62,top[0],-(top[2]+.0085)*.78+top[3])-centres[seg]).rotation.z=.16
	Style.declare(n,"dressing","linen",self)
	parts[seg].add_child(n)
	bands[seg]=[n,mat]

func bandages(m,gore):
	for seg in bands:
		var b=bands[seg]
		# (Laid open anew, it is cut through with the rest.)
		var cut=false
		for w in m.wounds: cut=cut or int(w[16])==1 and int(w[0])==seg
		b[0].visible=not cut and not (seg in [HEAD,NECK] and hidden_head)
		# What bleeds under it comes through.
		var from=materials_of(seg)
		b[1].set_shader_parameter("gore",gore)
		for q in ["bleeds","bleed_at","bleed_out","bleed_way"]:
			var v=from.get_shader_parameter(q)
			if v!=null: b[1].set_shader_parameter(q,v)

# His free hand has been at a wound for so much longer.
func bloody_hand(dt,gore):
	bloodied=minf(bloodied+dt,6.)
	for seg in [HAND_L,FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L]:
		for mat in materials[seg]: mat.set_shader_parameter("drenched",gore*clampf(bloodied*.5,0.,1.)*(1. if seg!=HAND_L else .85))

# (As in view/figure.gd. His four fingers are one piece, and go as the simulation has them; the thumb is laid along the handle.)
const Grasp=preload("res://view/grasp.gd")
var grasp=Grasp.new()
var handle=null
func lay_thumb(dt):
	var placed=grasp.lie([parts[HAND_R],parts[FINGERS_R],parts[TIPS_R],parts[THUMB_R],parts[THUMBTIP_R]],centres[HAND_R],handle,dt)
	if grasp.has<=0.: return
	for k in 2:
		var f=placed[13+k]
		parts[[THUMB_R,THUMBTIP_R][k]].global_transform=Transform3D(f.basis,f.origin+f.basis*(centres[[THUMB_R,THUMBTIP_R][k]]-Grasp.THUMB[1+k]))

func place(b,_dt=0.):
	for seg in SEGS:
		var k=(first+seg)*7
		parts[seg].transform=Transform3D(Basis(Quaternion(b[k+3],b[k+4],b[k+5],b[k+6]).normalized()),Vector3(b[k],b[k+1],b[k+2]))
	lay_thumb(_dt)

func bone(seg):
	return parts[seg].global_transform

var wounds_had=0
# His wounds as the simulation has them, for the shells they are in.
func wound(list,now,gore,pressed=-1):
	var holes={}
	var bleeds={}
	var open=false
	if list.size()<wounds_had:
		torn={}
		stains.ways={}
		# (Made whole, as in a lesson, he is clean again too.)
		if list.is_empty(): stains.clear()
	wounds_had=list.size()
	var speckled=stains.told(self)
	for q in list.size():
		var w=list[q]
		var seg=int(w[0])
		if int(w[1])==0 and w[2]<.001:
			continue
		var at=vec(w,7)
		var inward=vec(w,10)
		var along=vec(w,13)
		var age=(now-w[6])/240.
		var runs=stains.way(q,parts[seg].global_transform,clampf(w[4]*60.,.2,1.5))
		# Neighbours share the skin over a joint.
		for part in near(seg):
			if int(w[1])>0 and gore>0. and (part==seg or int(w[16])==1 or w[3]>.12 and int(w[1])==1):
				if not holes.has(part):
					holes[part]=[]
				if holes[part].size()<16:
					# A cut gapes, the more the deeper it is; a trunk laid open does so over a moment, and less with a hand on it.
					# (Wider than it would: it is to be seen from where he who made it stands.)
					var half=(.5*w[3]+.014) if int(w[1])==1 else .0185
					var gape=clampf(.0095+w[2]*.30,.0100,.0260) if int(w[1])==1 else .0120
					gape*=smoothstep(-.02,.12,age)
					var opened=int(w[16])==1
					if opened:
						# (In the chest one sees flesh and ribs, in the belly what lies within.)
						open=open or seg!=THORAX
						var t=clampf(age/.9,0.,1.)
						gape=lerpf(gape,.034 if seg!=THORAX else .026,t*t*(3.-2.*t))*(.45 if pressed==q else 1.)
					var a=at
					var b=inward
					var c=along
					if part!=seg:
						# (The cloth that was cut is the cloth that is open, however the two are bent since.)
						if not torn.has(q): torn[q]={}
						var f=parts[part].global_transform
						if not torn[q].has(part):
							var back=f.affine_inverse()
							torn[q][part]=[back*at,back.basis*inward,back.basis*along]
						var t=torn[q][part]
						a=f*t[0]; b=f.basis*t[1]; c=f.basis*t[2]
					holes[part].append([a-b*.03,a+b*clampf(w[2],.006,.4),c,half,gape,1. if opened else 0.,age,1. if seg==THORAX else 0.])
			if not bleeds.has(part):
				bleeds[part]=[]
			if bleeds[part].size()<12 and w[4]>.00003:
				var run=clampf(age*(.05+w[4]*14.),0.,.10+clampf(w[4]*38.,0.,.46))
				bleeds[part].append([at,run,-inward,clampf(1.2-age*.01,.35,1.),runs])
	for seg in SEGS:
		var shells=materials[seg]
		if extras.has(seg): shells=shells+extras[seg]
		var h=holes.get(seg,[])
		var back_=Transform3D(Basis.IDENTITY,centres[seg])*parts[seg].global_transform.affine_inverse()
		for m in shells:
			m.set_shader_parameter("holes",h.size())
			m.set_shader_parameter("parted",true)
			m.set_shader_parameter("unplace",back_)
		if h.size():
			var from=PackedVector4Array()
			var to=PackedVector4Array()
			var edge=PackedVector4Array()
			var more=PackedVector4Array()
			for x in h:
				from.append(Vector4(x[0].x,x[0].y,x[0].z,x[4]))
				to.append(Vector4(x[1].x,x[1].y,x[1].z,1.))
				edge.append(Vector4(x[2].x,x[2].y,x[2].z,x[3]))
				more.append(Vector4(x[5],x[7],x[6],0.))
			while from.size()<16:
				from.append(Vector4(0,-99,0,.001)); to.append(Vector4(0,-98,0,0)); edge.append(Vector4(1,0,0,.001)); more.append(Vector4(0,0,0,0))
			for m in shells:
				m.set_shader_parameter("hole_from",from)
				m.set_shader_parameter("hole_to",to)
				m.set_shader_parameter("hole_edge",edge)
				m.set_shader_parameter("hole_more",more)
				set_bone(seg,m)
		var r=bleeds.get(seg,[])
		for m in materials[seg]:
			m.set_shader_parameter("bleeds",r.size())
			m.set_shader_parameter("gore",gore)
			stains.send(m,speckled)
		if r.size():
			var at=PackedVector4Array()
			var out=PackedVector4Array()
			var way=PackedVector3Array()
			for x in r:
				at.append(Vector4(x[0].x,x[0].y,x[0].z,x[1]))
				out.append(Vector4(x[2].x,x[2].y,x[2].z,x[3]))
				way.append(x[4])
			while at.size()<12:
				at.append(Vector4(0,-99,0,0)); out.append(Vector4(0,1,0,0)); way.append(Vector3.DOWN)
			for m in materials[seg]:
				m.set_shader_parameter("bleed_at",at)
				m.set_shader_parameter("bleed_out",out)
				m.set_shader_parameter("bleed_way",way)

	return open

# The bone in it, where it is now.
func set_bone(seg,m):
	if seg==HEAD:
		var at=parts[HEAD].global_transform*(Vector3(0,1.708,.002)-centres[HEAD])
		m.set_shader_parameter("bone_from",Vector4(at.x,at.y,at.z,.080))
		m.set_shader_parameter("bone_to",Vector4(at.x,at.y,at.z,2.))
		return
	if seg==THORAX:
		# (The ribs: from where, so far apart, and which way is up.)
		var f=parts[seg].global_transform
		m.set_shader_parameter("bone_from",Vector4(f.origin.x,f.origin.y,f.origin.z,.034))
		m.set_shader_parameter("bone_to",Vector4(f.basis.y.x,f.basis.y.y,f.basis.y.z,3.))
		return
	var from={UPPER_L:UPPER_R,FORE_L:FORE_R,THIGH_L:THIGH_R,SHIN_L:SHIN_R,CLAV_L:CLAV_R,HAND_L:HAND_R}.get(seg,seg)
	if not BONES.has(from): return
	var s=-1. if from!=seg else 1.
	var b=BONES[from]
	var f=parts[seg].global_transform*(Vector3(b[1][0]*s,b[1][1],b[1][2])-centres[seg])
	var t=parts[seg].global_transform*(Vector3(b[2][0]*s,b[2][1],b[2][2])-centres[seg])
	m.set_shader_parameter("bone_from",Vector4(f.x,f.y,f.z,b[0]))
	m.set_shader_parameter("bone_to",Vector4(t.x,t.y,t.z,1.))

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
	return materials[seg][0]

# Colour goes out of him with his blood.
func pale(blood):
	for m in skins:
		m.set_shader_parameter("drain",clampf((.9-blood)*2.,0.,1.))

# Whether what belongs to that part is drawn.
func show_part(seg,yes):
	parts[seg].visible=yes

func hide_head(yes):
	if yes==hidden_head:
		return
	hidden_head=yes
	for seg in [HEAD,NECK]:
		parts[seg].visible=not yes
