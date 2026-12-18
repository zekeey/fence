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
const SIZE=[1.265,1.10,1.45]
var parted=preload("res://view/parted.gd").new()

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
	return part

func socket(k,r,material):
	var part=g.oval(self,Vector3.ZERO,Vector3.ONE*r*2,own(material),24)
	sockets.append([part,k])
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
	var neck=link(1,14,.070,.063,joint)
	var torso=[chest,link(5,11,.111,.111,core),neck]
	head=g.oval(self,Vector3.ZERO,Vector3.ONE*.224,own(shell),32)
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
	blades=[g.sword(self),g.rapier(self),g.greatsword(self)]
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
	for k in 3:
		blades[k].visible=k==arm
	var size=SIZE[arm]
	blade.basis=Basis(axis.cross(y_axis),y_axis,-axis).scaled_local(Vector3(1.,1.,x[17].distance_to(x[18])/size))
	blade.position=x[17].lerp(x[18],.135/1.265)
	if arm==1:
		flex(p,x,s.t)
	parted.tick=s.t
	parted.show(p,x,alpha)

# The hilt follows the hand, and the blade curves from it to the point.
func flex(p,x,tick):
	var guard=(x[19]+x[20])*.5
	var axis=x[17].direction_to(guard)
	var flat=(x[19]-x[20]).cross(axis).normalized()
	blade.basis=Basis(axis.cross(flat),flat,-axis)
	blade.position=x[17]+axis*.1174
	var back=blade.basis.transposed()
	var off=back*(x[18]-blade.position)-Vector3(0,0,-.9826)
	var steel=blade.get_meta("spring")
	steel.set_shader_parameter("bend",off)
	var short=maxf(0.,1.10-x[17].distance_to(x[18]))
	var side=Vector3(off.x*.2,off.y,0.)
	side=side.normalized() if side.length()>.004 else Vector3.UP
	steel.set_shader_parameter("bow",side*minf(.26,.62*sqrt(short*.9))*clampf(1.-Vector2(off.x,off.y).length()/.16,0.,1.) if short>.002 else Vector3.ZERO)
	var ring=g.vec(p.ring)
	var beat=sin(tick*.62)
	steel.set_shader_parameter("quiver",back*ring*beat)

# Wedges for one part of the body, each [root, way out, blade, gape, reach, half length].
func open_wedges(group,list):
	var root_=PackedVector4Array()
	var open=PackedVector4Array()
	var line=PackedVector4Array()
	for w in list.slice(maxi(0,list.size()-6)):
		root_.append(Vector4(w[0].x,w[0].y,w[0].z,w[4]))
		open.append(Vector4(w[1].x,w[1].y,w[1].z,w[3]))
		line.append(Vector4(w[2].x,w[2].y,w[2].z,w[5]))
	var n=root_.size()
	root_.resize(6)
	open.resize(6)
	line.resize(6)
	for m in group:
		m.set_shader_parameter("wedges",n)
		if n>0:
			m.set_shader_parameter("wedge_root",root_)
			m.set_shader_parameter("wedge_open",open)
			m.set_shader_parameter("wedge_line",line)

# Open the given wounds through every part of the figure. Each is
# [start, end, edge direction, half width, half thickness, rawness].
func open_wounds(list):
	var from=PackedVector4Array()
	var to=PackedVector4Array()
	var edge=PackedVector4Array()
	for w in list.slice(maxi(0,list.size()-16)):
		from.append(Vector4(w[0].x,w[0].y,w[0].z,w[4]))
		to.append(Vector4(w[1].x,w[1].y,w[1].z,w[5]))
		edge.append(Vector4(w[2].x,w[2].y,w[2].z,w[3]))
	var n=from.size()
	from.resize(16)
	to.resize(16)
	edge.resize(16)
	for m in skins:
		m.set_shader_parameter("holes",n)
		m.set_shader_parameter("hole_from",from)
		m.set_shader_parameter("hole_to",to)
		m.set_shader_parameter("hole_edge",edge)
