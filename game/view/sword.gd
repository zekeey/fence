extends Node3D
# A sword as it is drawn, made from the same measures the simulation uses.
var steel
var body=0
var length=1.
var bloody_at=-1.
var coat=0.

func build(shapes,index):
	for c in get_children():
		c.queue_free()
	var d=shapes.swords[index]
	body=int(d.body)
	length=d.blade
	coat=0.
	bloody_at=-1.
	var com=Vector3(d.com[0],d.com[1],d.com[2])
	var m=ShaderMaterial.new()
	m.shader=preload("res://art/steel.gdshader")
	m.set_shader_parameter("tip",d.blade-com.y)
	steel=m
	var n=MeshInstance3D.new()
	n.mesh=blade(d)
	n.material_override=m
	n.position=-com
	add_child(n)
	var g=preload("res://view/mesh.gd").new()
	var hilt=g.mat("b08a50" if d.name!="longsword" and d.name!="greatsword" else "8d9196",.35,.7)
	var at=func(x,y,z): return Vector3(x,y,z)-com
	g.capsule(self,at.call(0,-.006,-d.guard),at.call(0,-.006,d.guard),.0075,hilt)
	if int(d.cup):
		g.capsule(self,at.call(-d.guard,-.006,0),at.call(d.guard,-.006,0),.0075,hilt)
		g.oval(self,at.call(0,-.004,0),Vector3(d.guard*1.7,.05,d.guard*1.7),hilt,18)
	g.capsule(self,at.call(0,-.012,0),at.call(0,-d.grip,0),d.grip_r,"3b261c")
	g.oval(self,at.call(0,-d.grip-d.pommel,0),Vector3(1.6,2.,2.)*d.pommel,hilt,16)

# Flat, with a ridge, narrowing to a point; curved if the sword is.
func blade(d):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(-1)
	var rows=[]
	var steps=18
	for i in steps+1:
		var u=float(i)/steps
		var close=smoothstep(.90,1.,u)
		var half=lerpf(d.width0,d.width1,u)*(1.-close)
		rows.append([u*d.blade,d.curve*u*u,maxf(half,.0004),maxf(d.thick*lerpf(1.1,.7,u)*(1.-close),.0003)])
	for i in steps:
		var rings=[]
		for r in [rows[i],rows[i+1]]:
			rings.append([Vector3(0,r[0],r[1]-r[2]),Vector3(r[3],r[0],r[1]),Vector3(0,r[0],r[1]+r[2]),Vector3(-r[3],r[0],r[1])])
		for k in 4:
			var q=(k+1)%4
			for v in [rings[0][k],rings[1][k],rings[1][q],rings[0][k],rings[1][q],rings[0][q]]:
				st.add_vertex(v)
	st.generate_normals()
	return st.commit()

func place(b):
	var k=body*7
	transform=Transform3D(Basis(Quaternion(b[k+3],b[k+4],b[k+5],b[k+6]).normalized()),Vector3(b[k],b[k+1],b[k+2]))

func stain(reach,now):
	coat=maxf(coat,minf(reach,length))
	bloody_at=now

func update(now,gore):
	steel.set_shader_parameter("coat",coat)
	steel.set_shader_parameter("age",(now-bloody_at)/240. if bloody_at>=0 else 99.)
	steel.set_shader_parameter("gore",gore)
