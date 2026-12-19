extends Node3D
# One uncostumed articulated figure. Every link is drawn between the same
# physical points used by contacts. There is no result-specific pose.
var g=preload("res://view/mesh.gd").new()
var who=0
var root
var chest
var head
var blade
var blades=[]
var arms=[]
var legs=[]
var links=[]
var sockets=[]
var close_parts=[]
# Every figure owns its materials. The wounds cut into them are its own, and
# each limb loses colour separately as it loses strength.
var skins=[]
var torso_skins=[]
var limb_skins=[]
var parted=preload("res://view/parted.gd").new()
var steels=[]
# What an opened trunk shows: organs placed in the trunk's own frame, which
# breathe and beat, and the bowel that has come out, as a tube.
var inner={}
var gut_links=[]
var gut_balls=[]
const ORGANS={
	# Centre and half sizes in metres, across to the right, up from the
	# pelvis and forward, as native/combat/organs.hpp has them.
	"lung_r":[Vector3(.070,.375,-.006),Vector3(.054,.122,.100),"b8605c"],
	"lung_l":[Vector3(-.077,.375,-.010),Vector3(.047,.122,.096),"b8605c"],
	"heart":[Vector3(-.016,.350,.060),Vector3(.050,.061,.045),"6e1210"],
	"liver":[Vector3(.050,.262,.020),Vector3(.078,.058,.086),"4e1410"],
	"stomach":[Vector3(-.050,.232,.036),Vector3(.047,.058,.045),"c08a7c"],
	"bowel":[Vector3(0.,.090,.034),Vector3(.104,.092,.084),"c4877c"],
}
# The drawn shape, to find where a wound line really meets the skin: each
# link's ends and widths, each socket's radius, and the joints now.
var link_size=[]
var socket_size={}
var now=[]
# Which joints each material's part spans, so a wound opens only the parts
# around it and never a limb that passes through the line of the blade.
var spans={}
const SURF=[[0,1],[14,14],[2,3],[3,4],[8,9],[9,10],[5,6],[11,12],[6,7],[12,13],[4,4],[10,10],[5,11],[2,8],[1,14],[7,15],[13,16]]
const TRUNK=[0,1,14,5,11,2,8]
const CHEST=[[-.15,.02,.028],[-.11,.134,.11],[.043,.157,.131],[.25,.13,.117],[.32,.135,.115],[.60,.18,.128],[.85,.217,.127],[.96,.211,.126],[1.08,.163,.099],[1.16,.082,.073],[1.17,0.,0.]]
const SHELL=[[.048,0.],[.063,.74],[.119,1.],[.30,1.025],[.71,-1.08],[.87,-1.],[.932,-.8],[.943,0.]]

# Rings form a tapered shell around a unit length link.
func shell_mesh(rows,material):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var last=[]
	var sides=24
	for row in rows:
		var ring=[]
		for k in sides:
			var phi=TAU*k/sides
			ring.append(Vector3(row[1]*sin(phi),row[0]-.5,row[2]*cos(phi)))
		if last:
			for i in sides:
				var k=(i+1)%sides
				for v in [last[i],ring[i],ring[k],last[i],ring[k],last[k]]:
					st.add_vertex(v)
		last=ring
	st.index()
	st.generate_normals()
	return g.mesh(self,st.commit(),Vector3.ZERO,Vector3.ONE,material)

# A copy of the material for this part alone, so that a cut can end it.
func own(material):
	var m=material.duplicate()
	skins.append(m)
	for group in [torso_skins]+limb_skins:
		if material in group:
			group.append(m)
	return m

func link(a,b,wide,narrow,material):
	material=own(material)
	var row=[[.048,0.,0.],[.063,wide*.74,wide*.74],[.119,wide,wide],[.30,wide*1.025,wide],[.71,narrow*1.08,narrow*1.06],[.87,narrow,narrow],[.932,narrow*.8,narrow*.8],[.943,0.,0.]]
	var part=shell_mesh(row,material)
	links.append([part,a,b])
	link_size.append([a,b,wide,narrow])
	spans[part.material_override]=[a,b]
	return part

func socket(k,r,material):
	var part=g.oval(self,Vector3.ZERO,Vector3.ONE*r*2,own(material),24)
	sockets.append([part,k])
	socket_size[k]=r
	spans[part.material_override]=[k]
	return part

func skin(color,rough,metal,drained="000000"):
	var m=ShaderMaterial.new()
	m.shader=preload("res://art/body.gdshader")
	m.set_shader_parameter("tint",Color(color))
	m.set_shader_parameter("drained",Color(drained))
	m.set_shader_parameter("rough",rough)
	m.set_shader_parameter("metal",metal)
	skins.append(m)
	return m

func skin_set():
	var out=[skin("488aa4" if who==0 else "e4af76",.48,.08,"75525c" if who==0 else "8d4c41")]
	out.append(skin("386c83" if who==0 else "c78b56",.53,.07,"5d4550" if who==0 else "7f463c"))
	out.append(skin("25343b",.53,.17,"25343b"))
	return out

func build(i):
	who=i
	torso_skins=skin_set()
	for k in 4:
		limb_skins.append(skin_set())
	var shell=torso_skins[0]
	var core=torso_skins[1]
	var joint=torso_skins[2]
	root=g.node(self)
	chest=shell_mesh([[-.15,.02,.028],[-.11,.134,.11],[.043,.157,.131],[.25,.13,.117],[.32,.135,.115],[.60,.18,.128],[.85,.217,.127],[.96,.211,.126],[1.08,.163,.099],[1.16,.082,.073],[1.17,0.,0.]],own(shell))
	links.append([chest,0,1])
	spans[chest.material_override]=[0,1]
	var neck=link(1,14,.070,.063,joint)
	var torso=[chest,link(5,11,.111,.111,core),neck]
	head=g.oval(self,Vector3.ZERO,Vector3.ONE*.224,own(shell),32)
	spans[head.material_override]=[14]
	for side in 2:
		var k=2+side*6
		socket(k,.091,core)
		var a=limb_skins[side]
		socket(k+1,.067,a[2])
		var palm=socket(k+2,.068,a[1])
		arms.append([link(k,k+1,.081,.070,a[0]),link(k+1,k+2,.067,.049,a[0]),palm])
		var l=limb_skins[2+side]
		socket(k+3,.094,core)
		socket(k+4,.079,l[2])
		socket(k+5,.066,l[2])
		socket(15+side,.054,l[1])
		legs.append([link(k+3,k+4,.097,.078,l[0]),link(k+4,k+5,.078,.051,l[0]),link(k+5,15+side,.060,.052,l[1])])
	for k in ORGANS:
		var row=ORGANS[k]
		var m=StandardMaterial3D.new()
		m.albedo_color=Color(row[2])
		m.roughness=.22
		m.metallic_specular=.6
		var part=g.oval(root,Vector3(row[0].x,row[0].y,-row[0].z),row[1]*2.,m,20)
		part.visible=false
		inner[k]=part
	# The bowel seen through a belly wound: a few coils just behind it.
	var coil=StandardMaterial3D.new()
	coil.albedo_color=Color("c4877c")
	coil.roughness=.22
	coil.metallic_specular=.6
	var coils=g.node(root)
	coils.visible=false
	for k in 9:
		var a=k*2.39996
		var r=.012+.022*sqrt(k/8.)
		g.oval(coils,Vector3(cos(a)*r,(k%3-1)*.026,sin(a)*r*.6),Vector3(.044,.036,.04),coil,12)
	inner["coils"]=coils
	# Ribs, seen across a chest that has been opened.
	var bone_m=StandardMaterial3D.new()
	bone_m.albedo_color=Color("e2d4bc")
	bone_m.roughness=.45
	var ribs=g.node(root)
	ribs.visible=false
	for k in 5:
		var y=.29+k*.034
		for side in [-1.,1.]:
			g.rod(ribs,Vector3(.005*side,y,-.105),Vector3(.11*side,y-.03,-.06),.006,bone_m,8)
	inner["ribs"]=ribs
	var tissue=StandardMaterial3D.new()
	tissue.albedo_color=Color("b06a62")
	tissue.roughness=.25
	tissue.metallic_specular=.6
	for k in 56:
		var link_part=g.rod(self,Vector3.ZERO,Vector3.UP,.015,tissue,10)
		link_part.visible=false
		gut_links.append(link_part)
		# Swollen between the narrower links, as a bowel is.
		var ball=g.oval(self,Vector3.ZERO,Vector3(.044,.04,.044),tissue,12)
		ball.visible=false
		gut_balls.append(ball)
	blades=[g.sword(self),g.scimitar(self)]
	for n in blades:
		for part in n.get_children():
			if part is MeshInstance3D and part.material_override is ShaderMaterial:
				steels.append(part.material_override)
	parted.build(self)
	blade=blades[0]
	# Thin out the torso between eye level and an outside view of the body
	# during a fall. Never fade the hands.
	for item in sockets:
		if item[1] in [2,8]:
			torso.append(item[0])
	close_parts=torso+[head]

func animate(s,first,offset):
	var p=s.p[who]
	var x=[]
	for point in p.rig:
		x.append(g.vec(point))
	parted.extend(p,x)
	now=x
	var top=x[0].direction_to(x[1])
	var forward=top.cross(x[2]-x[8]).normalized()
	var basis3=Basis(forward.cross(top).normalized(),top,-forward)
	root.transform=Transform3D(basis3,x[0])
	for item in links:
		g.align(item[0],x[item[1]],x[item[2]])
	for item in sockets:
		item[0].position=x[item[1]]
	# Show how much strength each limb has left. Derived from the displayed
	# tick, so seeking back restores the healthy colour.
	for k in 4:
		var drain=0. if parted.cut_now.has(2+k) else 1.-p["function"][2+k]/100.
		for m in limb_skins[k]:
			m.set_shader_parameter("drain",drain)
	chest.basis=basis3.scaled_local(Vector3(1.,x[0].distance_to(x[1]),1.))
	var head_up=x[1].direction_to(x[14])
	var right=forward.cross(head_up).normalized()
	head.basis=Basis(right,head_up,right.cross(head_up)).scaled_local(Vector3.ONE*.224)
	head.position=x[14]
	var alpha=smoothstep(.29,.54,offset) if first else 1.
	for part in close_parts:
		part.visible=alpha>0.
	for m in torso_skins:
		m.set_shader_parameter("fade",alpha)
	var axis=x[17].direction_to(x[18])
	var y_axis=(x[19]-x[20]).cross(axis).normalized()
	var arm=int(p.get("arm",0))
	blade=blades[arm]
	blades[1-arm].visible=false
	blade.visible=true
	var size=[1.265,.90][arm]
	blade.basis=Basis(axis.cross(y_axis),y_axis,-axis).scaled_local(Vector3(1.,1.,x[17].distance_to(x[18])/size))
	blade.position=x[17].lerp(x[18],.135/1.265)
	parted.show(p,x,alpha)

# Whether a wound in one link opens a drawn part. A wound in the trunk opens
# only the trunk; one in a limb opens that limb and the joints at its ends.
func opens(bone,material):
	if not spans.has(material):
		return false
	var span=spans[material]
	var ends=SURF[bone]
	if bone in [0,12,13,14]:
		# The head is a ball on top of the neck. Only a wound in the neck
		# itself can reach it; a wound in the chest never opens it, however
		# the head swings across the line of the blade.
		if span==[14] and bone!=14:
			return false
		for j in span:
			if not j in TRUNK:
				return false
		return true
	if bone==1:
		return span==[14] or span==[1,14]
	if span==[0,1] or span==[5,11] or span==[1,14]:
		return false
	for j in span:
		if j in ends:
			return true
	return false

# Open the given wounds in the parts around each. Each is [start, end, edge
# direction, half width, half thickness, rawness, link].
func open_wounds(list):
	list=list.slice(maxi(0,list.size()-16))
	for m in skins:
		var from=PackedVector4Array()
		var to=PackedVector4Array()
		var edge=PackedVector4Array()
		for w in list:
			if not opens(w[6],m):
				continue
			from.append(Vector4(w[0].x,w[0].y,w[0].z,w[4]))
			to.append(Vector4(w[1].x,w[1].y,w[1].z,w[5]))
			edge.append(Vector4(w[2].x,w[2].y,w[2].z,w[3]))
		var n=from.size()
		from.resize(16)
		to.resize(16)
		edge.resize(16)
		m.set_shader_parameter("holes",n)
		m.set_shader_parameter("hole_from",from)
		m.set_shader_parameter("hole_to",to)
		m.set_shader_parameter("hole_edge",edge)

# Whether a point is inside the drawn body near one link.
func inside(bone,p):
	if now.is_empty():
		return false
	if bone==1:
		return p.distance_to(now[14])<.112
	if bone in [0,12,13]:
		# The trunk is an oval shell from the hips to the neck.
		var top=now[0].direction_to(now[1])
		var length=now[0].distance_to(now[1])
		var right=root.basis.x.normalized()
		var back=root.basis.z.normalized()
		var d=p-now[0]
		var t=d.dot(top)/maxf(length,.01)
		if t>CHEST[0][0] and t<CHEST[-1][0]:
			var r=Vector2(CHEST[0][1],CHEST[0][2])
			for k in CHEST.size()-1:
				if t<=CHEST[k+1][0]:
					var u=(t-CHEST[k][0])/(CHEST[k+1][0]-CHEST[k][0])
					r=Vector2(lerpf(CHEST[k][1],CHEST[k+1][1],u),lerpf(CHEST[k][2],CHEST[k+1][2],u))
					break
			var q=Vector2(d.dot(right)/maxf(r.x,.001),d.dot(back)/maxf(r.y,.001))
			if q.length_squared()<1.:
				return true
	var ends=SURF[bone]
	for row in link_size:
		var trunk=bone in [0,12,13,14]
		if (row[0] in ends or row[1] in ends) and (not trunk or (row[0] in TRUNK and row[1] in TRUNK)):
			var a=now[row[0]]
			var b=now[row[1]]
			var axis=b-a
			var t=(p-a).dot(axis)/maxf(axis.length_squared(),1e-6)
			if t>SHELL[0][0] and t<SHELL[-1][0]:
				var r=0.
				for k in SHELL.size()-1:
					if t<=SHELL[k+1][0]:
						var u=(t-SHELL[k][0])/(SHELL[k+1][0]-SHELL[k][0])
						var r0=SHELL[k][1]*(row[3] if SHELL[k][1]<0 else row[2])
						var r1=SHELL[k+1][1]*(row[3] if SHELL[k+1][1]<0 else row[2])
						r=lerpf(absf(r0),absf(r1),u)
						break
				if (p-a-axis*t).length()<r:
					return true
	for k in ends:
		if socket_size.has(k) and p.distance_to(now[k])<socket_size[k]:
			return true
	return false

# Where a wound line, going into the body, first meets the drawn skin.
func skin_point(bone,at,into):
	var s=-.12
	var was=inside(bone,at+into*s)
	if was:
		return at
	while s<.12:
		var next=s+.004
		if inside(bone,at+into*next):
			var lo=s
			var hi=next
			for k in 6:
				var mid=(lo+hi)*.5
				if inside(bone,at+into*mid):
					hi=mid
				else:
					lo=mid
			return at+into*hi
		s=next
	return at

# How far back from the point the sword is red, how wet, and how long since.
func blood_on_blade(coat,wet,age):
	for m in steels:
		m.set_shader_parameter("coat",coat)
		m.set_shader_parameter("wet",wet)
		m.set_shader_parameter("age",age)

# Whether blood running from a wound in one link is drawn on a part. Only
# on parts that move with that link: the shoulder balls and the neck turn
# against the chest, so a run from the trunk would slide across them.
func runs_on(bone,material):
	if not spans.has(material):
		return false
	var span=spans[material]
	if bone in [0,12]:
		return span==[0,1] or span==[5,11]
	if bone==13:
		return span==[0,1] or span==[2] or span==[8]
	if bone==14:
		return span==[1,14]
	if bone==1:
		return span==[14]
	return opens(bone,material)

# Blood running from each wound, on the parts around it: [place, outward
# direction, length of the run, how wet it still is, link, the way it runs].
# The way it runs was down when the wound was made, and turns with the link,
# so the run stays where it flowed. The head never takes a run from below.
func bleed(list):
	list=list.slice(maxi(0,list.size()-12))
	for m in skins:
		var at=PackedVector4Array()
		var out=PackedVector4Array()
		var way=PackedVector3Array()
		for w in list:
			if not runs_on(w[4],m):
				continue
			at.append(Vector4(w[0].x,w[0].y,w[0].z,w[2]))
			out.append(Vector4(w[1].x,w[1].y,w[1].z,w[3]))
			way.append(w[5])
		var n=at.size()
		at.resize(12)
		out.resize(12)
		way.resize(12)
		m.set_shader_parameter("bleeds",n)
		m.set_shader_parameter("bleed_at",at)
		m.set_shader_parameter("bleed_out",out)
		m.set_shader_parameter("bleed_way",way)

# The organs an opened trunk shows, and the bowel that hangs out of it.
# The lungs swell with each breath and the heart beats, both slower as he
# weakens and not at all once he is dead.
func viscera(s,shown):
	var p=s.p[who]
	var kinds={}
	for g in p.get("gashes",[]):
		kinds[int(g.kind)]=true
	var now=s.t/240.
	var hp=float(p.hp)
	var alive=hp>0.
	var breath=sin(now*TAU*(.28+.35*(1.-hp/100.))) if alive else 0.
	var beat=now*(1.55+.5*(1.-hp/100.))+.37*who
	beat-=floor(beat)
	var pulse=(exp(-pow((beat-.12)/.07,2.))+.35*exp(-pow((beat-.34)/.06,2.))) if alive else 0.
	# Coils sit just behind the first belly wound.
	var coils=inner["coils"]
	coils.visible=false
	if shown:
		for gash in p.get("gashes",[]):
			if int(gash.kind)==0:
				var at=g.vec(gash.at)-g.vec(gash.n).normalized()*.045
				coils.position=root.to_local(at)
				coils.visible=true
				break
	inner["ribs"].visible=shown and kinds.has(2)
	for k in inner:
		if k=="coils" or k=="ribs":
			continue
		var row=ORGANS[k]
		var show=shown and ((k in ["lung_r","lung_l","heart"] and kinds.has(2)) or (k in ["liver","stomach"] and kinds.has(1)) or (k=="bowel" and kinds.has(0)))
		inner[k].visible=show
		if not show:
			continue
		var size=row[1]*2.
		if k.begins_with("lung"):
			size*=Vector3(1.+.06*breath,1.+.03*breath,1.+.08*breath)
		elif k=="heart":
			size*=1.-.10*pulse
		inner[k].scale=size
	var n=0
	for chain in p.get("guts",[]):
		for k in range(1,chain.size()):
			if n>=gut_links.size():
				break
			var a=g.vec(chain[k-1])
			var b=g.vec(chain[k])
			gut_links[n].visible=shown
			g.align(gut_links[n],a,b)
			gut_balls[n].visible=shown
			gut_balls[n].position=b
			n+=1
	for k in range(n,gut_links.size()):
		gut_links[k].visible=false
		gut_balls[k].visible=false
