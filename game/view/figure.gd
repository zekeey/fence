extends Node3D
# One fighter as he is drawn: the parts of the simulated body, set where the simulation has them, and what he wears
# (view/duellist.gd) held by them as by bones. Wounds are holes cut in it and blood running from them
# (art/body.gdshader).
const Style=preload("res://art/style.gd")
const SEGS=29
enum {PELVIS,ABDOMEN,THORAX,NECK,HEAD,CLAV_R,UPPER_R,FORE_R,HAND_R,FINGERS_R,TIPS_R,THUMB_R,THUMBTIP_R,CLAV_L,UPPER_L,FORE_L,HAND_L,FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L,THIGH_R,SHIN_R,FOOT_R,TOES_R,THIGH_L,SHIN_L,FOOT_L,TOES_L}
var model=preload("res://view/duellist.gd")
var parts=[]             # Where each part of the body is.
var pieces={}            # What is drawn of him, by name: [mesh, ink, material, the parts whose wounds are seen in it].
var piece_of=[]          # The piece each part belongs to.
var bones                # What they hang under, at his hips; and where each bone rests (turned about), and is.
var rests=[]
var rows=PackedVector4Array()
var cape
var first=0
var hidden_head=false
var organs
var centres=[]
# How thick what he wears is, his skin, the fat under it, and all of it down to the hollow of the trunk, m.
const Gash=preload("res://view/gash.gd")
const LAYERS={PELVIS:[.0022,.0028,.0090,.019],ABDOMEN:[.0016,.0028,.0090,.017],THORAX:[.0016,.0026,.0060,.022],HEAD:[0.,.0030,.0015,.5]}
const BARE=[HEAD,HAND_L]  # Where there is no cloth over the skin.
# The bone in the middle of a limb: its radius, and from where to where in the reference pose (the right side).
const BONES={UPPER_R:[.0125,[.185,1.44,0],[.185,1.13,0]],FORE_R:[.0135,[.185,1.13,0],[.185,.87,0]],THIGH_R:[.0165,[.085,.93,0],[.085,.50,0]],SHIN_R:[.0190,[.085,.50,-.004],[.085,.09,-.004]],CLAV_R:[.0090,[.05,1.470,-.02],[.18,1.468,0]],HAND_R:[.0070,[.182,.87,0],[.182,.78,0]]}

func vec(a,k=0):
	return Vector3(a[k],a[k+1],a[k+2])

# Cloth of one colour: linen.
func material(color,rough=.8):
	return Style.made("body",{"tint":Color(color),"rough":rough,"metal":0.,"drained":Color(color)})

# What he wears, in his own dyes.
func dyed(colors):
	var dyes=PackedColorArray()
	var roughs=PackedFloat32Array()
	for k in 16:
		dyes.append(Color(colors[model.DYES[k]]) if k<model.DYES.size() else Color.BLACK)
		roughs.append(model.ROUGH[k] if k<model.ROUGH.size() else .8)
	return Style.made("body",{"dyed":true,"dyes":dyes,"roughs":roughs,"marks":load(model.PICTURE),"metal":0.,"drained":Color(colors.skin).lerp(Color("8d8a86"),.6),"under":Color(colors.skin)})

func build(shapes,owner_id,colors):
	Style.declare(self,"fighter","duellist")
	hidden_head=false
	for c in get_children():
		c.queue_free()
	parts=[]
	pieces={}
	piece_of=[]
	centres=[]
	bands={}
	bloodied=0.
	torn={}
	stains.clear()
	first=-1
	for i in shapes.bodies.size():
		if int(shapes.bodies[i].owner)==owner_id and first<0:
			first=i
	var plan=shapes.plan
	bones=Node3D.new()
	add_child(bones)
	rests=[]
	rows=PackedVector4Array()
	for seg in SEGS:
		var n=Node3D.new()
		add_child(n)
		parts.append(n)
		piece_of.append("")
		centres.append(vec(plan[seg],0))
		n.position=centres[seg]
		rests.append(Transform3D(Basis.IDENTITY,-centres[seg]))
	var knots=model.Cape.rests()
	for j in model.Cape.CORDS:
		for i in model.Cape.KNOTS:
			rests.append(model.Cape.lie(knots,j,i).affine_inverse())
	first_finger=rests.size()
	for p in Grasp.rests(): rests.append(Transform3D(Basis.IDENTITY,-p))
	rests.resize(rests.size()+model.SPARE)
	for k in range(model.BETWEEN,rests.size()): rests[k]=Transform3D()
	grasp=Grasp.new()
	rows.resize(rests.size()*3)
	cape=model.Cape.new()
	var meshes=model.build()
	for name in meshes:
		var mat=dyed(colors)
		var covers=model.COVERS[name]
		var n=MeshInstance3D.new()
		n.mesh=meshes[name]
		n.material_override=mat
		var line=Style.ink(n)
		for m in [n,line]:
			bones.add_child(m)
			m.material_override.set_shader_parameter("carried",true)
			# (Left to itself the engine loses him from the picture now and then: it takes the box round the mesh, not round him.)
			m.custom_aabb=AABB(Vector3(-1.5,-1.3,-1.5),Vector3(3.,2.8,3.))
		pieces[name]=[n,line,mat,covers]
		for seg in covers:
			if piece_of[seg]=="": piece_of[seg]=name
		var of=LAYERS.get(covers[0] if covers.size() else -1,[.0014,.0024,.0050,.5])
		if name=="drape": of=[.0060,of[1],of[2],.034]
		elif covers.size() and covers[0] in BARE: of=[0.,of[1],of[2],of[3]]
		mat.set_shader_parameter("layers",Vector4(of[0],of[1],of[2],of[3]))

	organs=preload("res://view/organs.gd").new()
	add_child(organs)
	organs.build(self,plan)

# ---- Linen, that was wound round his wounds between two bouts: a few turns on each part that has one, drawn tight. ----
var bands={}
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
	var rows=model.rows_of(seg)
	for i in rows.size()-1:
		if y<=rows[i][0] and y>=rows[i+1][0]:
			var t=(rows[i][0]-y)/maxf(rows[i][0]-rows[i+1][0],1e-6)
			return [y,lerpf(rows[i][1],rows[i+1][1],t),lerpf(rows[i][2],rows[i+1][2],t),lerpf(rows[i][3],rows[i+1][3],t)]
	return rows[0] if y>rows[0][0] else rows[rows.size()-1]

# A band of rings, each an ellipse, closed at its ends.
func shell(rings,centre,x):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(0)
	var sides=14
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

func add(parent,mesh,mat,at=Vector3.ZERO):
	var n=MeshInstance3D.new()
	n.mesh=mesh
	n.material_override=mat
	n.position=at
	parent.add_child(n)
	return n

func wind(seg,height):
	var rows=model.rows_of(seg)
	var half={HEAD:.022,HAND_R:.030,NECK:.030,FORE_R:.042,UPPER_R:.052,SHIN_R:.055}.get(SAME.get(seg,seg),.060)
	# (Not over the end of the part, where it would stand off.)
	var y=clampf(height,rows[rows.size()-2][0]+half,rows[1][0]-half) if seg!=HEAD else clampf(height,1.728,1.752)
	var x=centres[seg].x if SAME.get(seg,seg) in [UPPER_R,FORE_R,HAND_R,THIGH_R,SHIN_R] else 0.
	var n=Node3D.new()
	var turns=[]
	for k in 6:
		var r=ring_at(seg,y+half*(1.-k*.4))
		# (His breeches are full about the hips: over them, not in them.)
		var tight=(.0045 if k in [0,5] else .0065)+{PELVIS:.016,THIGH_R:.006}.get(SAME.get(seg,seg),0.)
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
	materials_of(HAND_L).set_shader_parameter("drenched",gore*clampf(bloodied*.5,0.,1.))

# As the simulation has him; and his cape goes on hanging for so long.
# What he has in his right hand: a place on the handle where his fist is, the way to the point, and how thick it is, or null.
const Grasp=preload("res://view/grasp.gd")
var grasp
var handle=null
var first_finger=0

func place(b,dt=0.):
	var root=Vector3(b[first*7],b[first*7+1],b[first*7+2])
	bones.position=root
	for seg in SEGS:
		var k=(first+seg)*7
		var turn=Quaternion(b[k+3],b[k+4],b[k+5],b[k+6]).normalized()
		var at=Vector3(b[k],b[k+1],b[k+2])
		parts[seg].transform=Transform3D(Basis(turn),at)
		carry(seg,Transform3D(Basis(turn),at-root))
	cape.advance(parts,centres,dt)
	for j in cape.CORDS:
		for i in cape.KNOTS:
			var f=cape.lie(cape.at,j,i)
			carry(SEGS+j*cape.KNOTS+i,Transform3D(f.basis,f.origin-root))
	var held=grasp.lie([parts[HAND_R],parts[FINGERS_R],parts[TIPS_R],parts[THUMB_R],parts[THUMBTIP_R]],centres[HAND_R],handle,dt)
	for k in held.size(): carry(first_finger+k,Transform3D(held[k].basis,held[k].origin-root))
	between(root)
	for name in pieces:
		for m in pieces[name].slice(0,2): m.material_override.set_shader_parameter("bone",rows)

# The parts that stand between, for the cloth (duellist.gd). A part lies to the one before it as it is swung there, after it was
# turned about its own length: each is taken apart, so that the cloth may have some of the one without the other.
const SHOULDER=Vector3(.185,1.44,0)
const ELBOW=Vector3(.185,1.13,0)
const KNEE_AT=Vector3(.090,.490,0)
func between(root):
	for s in 2:
		var left=s*(CLAV_L-CLAV_R)
		var from=model.BETWEEN+s*model.EACH
		var side=Vector3(-1. if s else 1.,1,1)
		var x=parted(parts[CLAV_R+left],parts[UPPER_R+left])
		hang(from,x[0]*Quaternion().slerp(x[1],.5),SHOULDER*side,UPPER_R+left,root)
		for k in 3: hang(from+1+k,x[0]*x[1]*Quaternion(Vector3.UP,x[2]*k/3.),SHOULDER*side,UPPER_R+left,root)
		x=parted(parts[UPPER_R+left],parts[FORE_R+left])
		hang(from+4,x[0]*Quaternion().slerp(x[1],.5),ELBOW*side,FORE_R+left,root)
		for k in 3: hang(from+5+k,x[0]*x[1]*Quaternion(Vector3.UP,x[2]*k/3.),ELBOW*side,FORE_R+left,root)
		left=s*(THIGH_L-THIGH_R)
		x=parted(parts[THIGH_R+left],parts[SHIN_R+left])
		hang(model.KNEE+s,x[0]*Quaternion().slerp(x[1],.5),KNEE_AT*side,SHIN_R+left,root)

# How the one before lies, how the next is swung from it, and how far it is turned.
func parted(a,b):
	var q=a.basis.get_rotation_quaternion()
	var r=q.inverse()*b.basis.get_rotation_quaternion()
	if r.w<0.: r=-r
	var much=2.*atan2(r.y,r.w)
	return [q,r*Quaternion(Vector3.UP,-much),much]

# It turns about the joint, and that is where the part after it has it.
func hang(k,turn,joint,seg,root):
	rests[k]=Transform3D(Basis.IDENTITY,-joint)
	carry(k,Transform3D(Basis(turn),parts[seg].transform*(joint-centres[seg])-root))

# From where it rests to where it is: three rows of it, for the shader.
func carry(k,to):
	var t=to*rests[k]
	var b=t.basis
	rows[k*3]=Vector4(b.x.x,b.y.x,b.z.x,t.origin.x)
	rows[k*3+1]=Vector4(b.x.y,b.y.y,b.z.y,t.origin.y)
	rows[k*3+2]=Vector4(b.x.z,b.y.z,b.z.z,t.origin.z)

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
		var big=Gash.size(w,age,pressed==q)
		var runs=stains.way(q,parts[seg].global_transform,clampf(w[4]*60.,.2,1.5))
		# Neighbours share the skin over a joint, and a piece may be worn over several parts: once in each.
		var next=near(seg)
		for name in pieces:
			var part=-1
			for p in next:
				if part<0 and p in pieces[name][3]: part=p
			if part<0: continue
			var here=seg in pieces[name][3]
			if int(w[1])>0 and gore>0. and (here or int(w[16])==1 or w[3]>.12 and int(w[1])==1):
				if not holes.has(name):
					holes[name]=[]
				if holes[name].size()<16:
					var opened=int(w[16])==1
					open=open or opened
					var half=big[0]
					var gape=big[1]
					var a=at
					var b=inward
					var c=along
					if not here:
						# (The cloth that was cut is the cloth that is open, however the two are bent since.)
						if not torn.has(q): torn[q]={}
						var f=parts[part].global_transform
						if not torn[q].has(part):
							var back=f.affine_inverse()
							torn[q][part]=[back*at,back.basis*inward,back.basis*along]
						var t=torn[q][part]
						a=f*t[0]; b=f.basis*t[1]; c=f.basis*t[2]
					holes[name].append([a-b*.03,a+b*clampf(w[2],.006,.4),c,half,gape,1. if opened else 0.,age,1. if seg==THORAX else 0.])
			if not bleeds.has(name):
				bleeds[name]=[]
			if bleeds[name].size()<12 and w[4]>.00003:
				var run=clampf(age*(.05+w[4]*14.),0.,.10+clampf(w[4]*38.,0.,.46))
				bleeds[name].append([at,run,-inward,clampf(1.2-age*.01,.35,1.),runs,along,big[0]])
	for name in pieces:
		if pieces[name][3].is_empty(): continue
		var m=pieces[name][2]
		var h=holes.get(name,[])
		m.set_shader_parameter("holes",h.size())
		var line=pieces[name][1].material_override
		line.set_shader_parameter("holes",h.size())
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
			m.set_shader_parameter("hole_from",from)
			m.set_shader_parameter("hole_to",to)
			m.set_shader_parameter("hole_edge",edge)
			m.set_shader_parameter("hole_more",more)
			line.set_shader_parameter("hole_from",from)
			line.set_shader_parameter("hole_to",to)
			line.set_shader_parameter("hole_edge",edge)
			set_bone(pieces[name][3][0],m)
		var r=bleeds.get(name,[])
		m.set_shader_parameter("bleeds",r.size())
		m.set_shader_parameter("gore",gore)
		stains.send(m,speckled)
		if r.size():
			var at=PackedVector4Array()
			var out=PackedVector4Array()
			var way=PackedVector3Array()
			var lies=PackedVector4Array()
			for x in r:
				at.append(Vector4(x[0].x,x[0].y,x[0].z,x[1]))
				out.append(Vector4(x[2].x,x[2].y,x[2].z,x[3]))
				way.append(x[4])
				lies.append(Vector4(x[5].x,x[5].y,x[5].z,x[6]))
			while at.size()<12:
				at.append(Vector4(0,-99,0,0)); out.append(Vector4(0,1,0,0)); way.append(Vector3.DOWN); lies.append(Vector4(1,0,0,0))
			m.set_shader_parameter("bleed_at",at)
			m.set_shader_parameter("bleed_out",out)
			m.set_shader_parameter("bleed_way",way)
			m.set_shader_parameter("bleed_edge",lies)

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
	return pieces[piece_of[seg]][2]

# Colour goes out of him with his blood.
func pale(blood):
	for name in pieces:
		pieces[name][2].set_shader_parameter("drain",clampf((.9-blood)*2.,0.,1.))

# Whether what belongs to that part is drawn.
func show_part(seg,yes):
	for m in pieces[piece_of[seg]].slice(0,2): m.visible=yes
	parts[seg].visible=yes

func hide_head(yes):
	if yes==hidden_head:
		return
	hidden_head=yes
	for seg in [HEAD,NECK]: show_part(seg,not yes)
