extends Node3D
# One uncostumed articulated figure. Every link is drawn between the same
# physical points used by contacts. There is no result-specific pose.
var g=preload("res://view/mesh.gd").new()
var who=0
var root
var chest
var head
var blade
var arms=[]
var legs=[]
var links=[]
var sockets=[]
var torso=[]
var shell
var joint
var core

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

func link(a,b,wide,narrow,material):
	var row=[[.048,0.,0.],[.063,wide*.74,wide*.74],[.119,wide,wide],[.30,wide*1.025,wide],[.71,narrow*1.08,narrow*1.06],[.87,narrow,narrow],[.932,narrow*.8,narrow*.8],[.943,0.,0.]]
	var part=shell_mesh(row,material)
	links.append([part,a,b])
	return part

func socket(k,r,material):
	var part=g.oval(self,Vector3.ZERO,Vector3.ONE*r*2,material,24)
	sockets.append([part,k])
	return part

func build(i):
	who=i
	shell=g.mat("488aa4" if i==0 else "e4af76",.48,.08)
	core=g.mat("386c83" if i==0 else "c78b56",.53,.07)
	joint=g.mat("25343b",.53,.17)
	root=g.node(self)
	chest=shell_mesh([[-.15,.02,.028],[-.11,.134,.11],[.043,.157,.131],[.25,.13,.117],[.32,.135,.115],[.60,.18,.128],[.85,.217,.143],[.96,.211,.137],[1.08,.163,.099],[1.16,.082,.073],[1.17,0.,0.]],shell)
	links.append([chest,0,1])
	torso=[chest,link(5,11,.111,.111,core),link(1,14,.070,.063,joint)]
	head=g.oval(self,Vector3.ZERO,Vector3(.205,.254,.224),shell,32)
	for side in 2:
		var k=2+side*6
		socket(k,.091,core)
		socket(k+1,.067,joint)
		var palm=socket(k+2,.068,core)
		arms.append([link(k,k+1,.081,.070,shell),link(k+1,k+2,.067,.049,shell),palm])
		socket(k+3,.094,core)
		socket(k+4,.079,joint)
		socket(k+5,.066,joint)
		socket(15+side,.054,core)
		legs.append([link(k+3,k+4,.097,.078,shell),link(k+4,k+5,.078,.051,shell),link(k+5,15+side,.063,.053,core)])
	blade=g.sword(self)

func animate(s,first,_reduced):
	var p=s.p[who]
	var x=[]
	for point in p.rig:
		x.append(g.vec(point))
	var top=x[0].direction_to(x[1])
	var forward=top.cross(x[2]-x[8]).normalized()
	var basis3=Basis(forward.cross(top).normalized(),top,-forward)
	root.transform=Transform3D(basis3,x[0])
	for item in links:
		g.align(item[0],x[item[1]],x[item[2]])
	for item in sockets:
		item[0].position=x[item[1]]
	chest.basis=basis3.scaled_local(Vector3(1.,x[0].distance_to(x[1]),1.))
	var head_up=x[1].direction_to(x[14])
	var right=forward.cross(head_up).normalized()
	head.basis=Basis(right,head_up,right.cross(head_up)).scaled_local(Vector3(.205,.254,.224))
	head.position=x[14]
	for item in torso:
		item.visible=not first
	head.visible=not first
	var axis=x[17].direction_to(x[18])
	var y_axis=(x[19]-x[20]).cross(axis).normalized()
	blade.basis=Basis(axis.cross(y_axis),y_axis,-axis).scaled_local(Vector3(1.,1.,x[17].distance_to(x[18])/1.265))
	blade.position=x[17].lerp(x[18],.135/1.265)
