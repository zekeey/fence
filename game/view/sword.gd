extends Node3D
# A sword as it is drawn, made from the same measures the simulation uses. The blade
# grows up +Y from the cross at 0, its edge faces -Z, the outside of the hand is +X.
var steel
var body=0
var length=1.
var bloody_at=-1.
var coat=0.
var parts={}             # What it is made of, by material, while it is built.
# Bright metal needs something to mirror, and the court has no sky to give it:
# a pale sky, sunlit walls and a dark floor are told to it here.
const METAL="shader_type spatial;
render_mode cull_disabled;
uniform vec3 tint : source_color = vec3(.80,.82,.85);
uniform float rough = .25;
uniform float mirror = 1.0;
varying vec3 local;
void vertex(){ local=VERTEX; }
void fragment(){
	vec3 n=normalize(NORMAL);
	vec3 r=(INV_VIEW_MATRIX*vec4(reflect(-VIEW,n),0.)).xyz;
	vec3 wall=vec3(.42,.36,.27);
	vec3 seen=r.y>0. ? mix(wall,vec3(.62,.72,.84),smoothstep(.10,.42+rough*.5,r.y)) : mix(wall,vec3(.13,.115,.10),smoothstep(.0,.22+rough*.6,-r.y));
	float edge=pow(1.-clamp(dot(n,VIEW),0.,1.),4.);
	// The inside, by the hand, lies in its own shade.
	float shade=FRONT_FACING ? 1. : .30;
	ALBEDO=tint*.55*shade;
	METALLIC=.75;
	ROUGHNESS=rough;
	EMISSION=mix(tint,vec3(1.),edge*.6)*seen*mirror*shade*.62;
}"
static var metal_shader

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
	parts={}
	put(blade(d),m,com)
	match d.name:
		"sabre": sabre(d,com)
		"epee": epee(d,com)
		_: rapier(d,com)
	for mat in parts:
		var n=MeshInstance3D.new()
		n.mesh=parts[mat].commit()
		n.material_override=mat
		add_child(n)

# What is of one metal is drawn as one.
func put(mesh,mat,com):
	if not parts.has(mat):
		parts[mat]=SurfaceTool.new()
	parts[mat].append_from(mesh,0,Transform3D(Basis.IDENTITY,-com))

func metal(tint,rough,mirror=1.):
	if metal_shader==null:
		metal_shader=Shader.new()
		metal_shader.code=METAL
	var m=ShaderMaterial.new()
	m.shader=metal_shader
	m.set_shader_parameter("tint",Color(tint))
	m.set_shader_parameter("rough",rough)
	m.set_shader_parameter("mirror",mirror)
	return m

func dull(tint,rough):
	var m=StandardMaterial3D.new()
	m.albedo_color=Color(tint)
	m.roughness=rough
	return m

func begin():
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(0)
	return st

func done(st):
	st.index()
	st.generate_normals()
	return st.commit()

# ---- The three hilts. ----
# The duelling sabre: one sheet of steel, broad over the hand, that runs on
# down before the knuckles to the pommel.
func sabre(d,com):
	var low=-d.grip-d.pommel
	var g=d.guard
	var bright=metal("ced3d8",.24)
	# From behind the hand over the top and down: [back, up, half width, how far its sides bend down].
	var way=[[.038,-.012,.012,.002],[.026,-.001,.034,.010],[.004,.005,.050,.020],[-.022,.002,.054,.024],[-g*.76,-.014,.048,.021],[-g*.98,-.038,.034,.013],[-g*1.05,-.066,.021,.006],[-g*.97,-.096,.013,.003],[-g*.70,low+.026,.010,.002],[-g*.32,low+.006,.009,.001],[-.004,low,.008,.001]]
	for part in leaf(way): put(part,bright,com)
	put(turned([[0.,low-.012],[.007,low-.011],[.011,low-.004],[.0125,low+.006],[.011,low+.016],[d.grip_r*.95,low+.022]]),bright,com)
	put(grip(d,low+.020,.0011,17.),dull("1d1a1a",.55),com)
	# The back of the grip is steel too.
	put(tube([Vector3(0,-.012,d.grip_r*.86),Vector3(0,-.05,d.grip_r*1.02),Vector3(0,-.09,d.grip_r*.98),Vector3(0,low+.016,d.grip_r*.70)],.0046),bright,com)
	put(turned([[.013,-.004],[.013,.006],[.009,.010],[.004,.012]]),bright,com)

# The epee: a deep round bell with the hand well inside it, a straight grip, a long pommel.
func epee(d,com):
	var g=d.guard
	var bright=metal("dfe3e6",.13,1.15)
	var deep=.052
	var top=.007
	var round_=(g*g+deep*deep)/(2.*deep)
	var most=asin(g/round_)
	var rows=[]
	for i in 15:
		var a=most*i/14.
		rows.append([round_*sin(a),top-round_*(1.-cos(a))])
	put(turned(rows,36),bright,com)
	put(hoop(g,top-deep,.0021),bright,com)
	put(turned([[.0125,top-.002],[.0125,top+.0045],[.008,top+.006],[.004,top+.0065]]),metal("8f979f",.35),com)
	# A pad inside, for the fingers.
	put(turned([[0.,-.006],[.034,-.009],[.036,-.012],[0.,-.012]]),dull("4a2f22",.9),com)
	var low=-d.grip
	put(grip(d,low,.0009,22.),dull("2e211b",.75),com)
	var p=d.pommel
	put(turned([[0.,low-p*2.3],[p*.55,low-p*2.2],[p*.80,low-p*1.6],[p*.92,low-p*.8],[p*.86,low-p*.1],[p*.70,low+.003]]),bright,com)

# The rapier: long straight quillons, rings swept round the outside of the
# hand with a shell in them, a bow before the knuckles, a ball to balance it.
func rapier(d,com):
	var g=d.guard
	var low=-d.grip
	var p=d.pommel
	var dark=metal("b4bac2",.27,1.05)
	var gilt=metal("c79a4c",.28,1.1)
	var bar=.0037
	put(tube([Vector3(0,.001,-.118),Vector3(0,0,-.06),Vector3(0,0,0),Vector3(0,0,.06),Vector3(0,.001,.118)],bar*1.1),dark,com)
	for s in [-1.,1.]: put(ball(Vector3(0,.001,.121*s),.0078),gilt,com)
	put(turned([[.0,.012],[.010,.011],[.0135,.004],[.0135,-.006],[.011,-.012]]),dark,com)
	put(tube([Vector3(0,-.001,-.026),Vector3(0,-.018,-g*.98),Vector3(0,-.055,-g*1.16),Vector3(0,-.092,-g*.90),Vector3(0,low-p*.55,-p*.55)],bar),dark,com)
	put(ball(Vector3(0,-.055,-g*1.16),.0056),gilt,com)
	# The arms, up on either side of the blade, and what springs from them.
	for s in [-1.,1.]:
		put(tube([Vector3(0,0,.012*s),Vector3(0,.018,.022*s),Vector3(0,.036,.018*s),Vector3(0,.046,.008*s)],bar*.9),dark,com)
	for s in [1.,-1.]:
		var w=g*(1. if s>0. else .84)
		put(tube([Vector3(0,.001,-.040),Vector3(w*.72*s,.004,-.034),Vector3(w*1.02*s,.004,0),Vector3(w*.72*s,.004,.034),Vector3(0,.001,.040)],bar),dark,com)
		put(tube([Vector3(0,.044,-.010),Vector3(w*.52*s,.036,-.020),Vector3(w*.74*s,.030,0),Vector3(w*.52*s,.036,.020),Vector3(0,.044,.010)],bar*.8),dark,com)
		put(ball(Vector3(w*1.02*s,.004,0),.0054),gilt,com)
		# From the ring, sweeping forward and down to the bow.
		put(tube([Vector3(w*1.0*s,.003,.010),Vector3(w*.96*s,-.016,-.022),Vector3(w*.62*s,-.036,-g*.86),Vector3(0,-.058,-g*1.16)],bar*.88),dark,com)
	put(tube([Vector3(g*.95,.003,.016),Vector3(g*.80,-.034,-.016),Vector3(g*.44,-.066,-g*.82),Vector3(0,-.080,-g*1.02)],bar*.8),dark,com)
	# The shell between the rings.
	put(turned([[.012,.041],[.020,.0395],[.029,.035],[.037,.0275],[.0425,.0185],[.0455,.010]],30),dark,com)
	put(hoop(.0455,.010,.0017),dark,com)
	put(grip(d,low,.0013,26.),metal("7b6a4c",.45,.55),com)
	put(ball(Vector3(0,low-p,0),p,22),dark,com)
	put(turned([[p*.62,low-p*.25],[p*.50,low-p*.02],[p*.62,low+.004]]),dark,com)

# ---- Shapes. ----
# A handle: fuller in the middle, bound round with cord or wire.
func grip(d,low,cord,turns):
	var rows=[]
	var steps=int(turns*4.)
	for i in steps+1:
		var u=float(i)/steps
		rows.append([d.grip_r*(.84+.18*sin(PI*pow(u,.8)))+cord*sin(TAU*turns*u),lerpf(low,-.004,u)])
	return turned(rows,14)

# A shape turned about the blade's line: [how far out, how high].
func turned(rows,sides=22):
	var st=begin()
	var at=func(r,k): return Vector3(r[0]*cos(TAU*k/sides),r[1],r[0]*sin(TAU*k/sides))
	# Whichever way the rows run, the faces look outward.
	var flip=rows[-1][1]<rows[0][1]
	for i in rows.size()-1:
		for k in sides:
			var a=at.call(rows[i],k)
			var b=at.call(rows[i],(k+1)%sides)
			var c=at.call(rows[i+1],(k+1)%sides)
			var e=at.call(rows[i+1],k)
			for v in ([a,c,e,a,b,c] if flip==false else [a,e,c,a,c,b]):
				st.add_vertex(v)
	return done(st)

func hoop(r,high,thick):
	var p=[]
	for i in 37: p.append(Vector3(r*cos(TAU*i/36.),high,r*sin(TAU*i/36.)))
	return tube(p,thick,8,1)

func ball(at,r,sides=14):
	var st=SurfaceTool.new()
	var m=SphereMesh.new()
	m.radius=r
	m.height=2.*r
	m.radial_segments=sides
	m.rings=sides/2
	st.append_from(m,0,Transform3D(Basis.IDENTITY,at))
	return st.commit()

func smooth(p,steps):
	var all=[]
	for i in p.size()-1:
		for k in steps:
			all.append(p[i].cubic_interpolate(p[i+1],p[maxi(i-1,0)],p[mini(i+2,p.size()-1)],float(k)/steps))
	all.append(p[-1])
	return all

# A round bar bent through these places.
func tube(places,r,sides=8,steps=7):
	var p=smooth(places,steps)
	var st=begin()
	var rings=[]
	var side=Vector3.ZERO
	for i in p.size():
		var way=(p[mini(i+1,p.size()-1)]-p[maxi(i-1,0)]).normalized()
		if side==Vector3.ZERO: side=way.cross(Vector3.UP if absf(way.y)<.9 else Vector3.RIGHT)
		side=(side-way*side.dot(way)).normalized()
		var other=way.cross(side)
		var ring=[]
		for k in sides: ring.append(p[i]+(side*cos(TAU*k/sides)+other*sin(TAU*k/sides))*r)
		rings.append(ring)
	for i in rings.size()-1:
		for k in sides:
			var q=(k+1)%sides
			for v in [rings[i][k],rings[i+1][k],rings[i+1][q],rings[i][k],rings[i+1][q],rings[i][q]]:
				st.add_vertex(v)
	return done(st)

# Sheet steel along a way in the plane of the edge, bent down at its sides, its rim turned over.
func leaf(way):
	var mid=[]
	var form=[]
	for r in way:
		mid.append(Vector3(0,r[1],r[0]))
		form.append(Vector3(r[2],r[3],0))
	mid=smooth(mid,5)
	form=smooth(form,5)
	var rows=[]
	var rims=[[],[]]
	for i in mid.size():
		var along=(mid[mini(i+1,mid.size()-1)]-mid[maxi(i-1,0)]).normalized()
		# Toward the hand: square to the way, within the plane.
		var inward=Vector3(0,-along.z,along.y)*-1.
		if inward.dot(Vector3(0,-.06,0)-mid[i])<0.: inward=-inward
		var row=[]
		for k in 13:
			var x=k/6.-1.
			row.append(mid[i]+Vector3.RIGHT*x*form[i].x+inward*form[i].y*x*x)
		rows.append(row)
		rims[0].append(row[0])
		rims[1].append(row[12])
	var st=begin()
	for i in rows.size()-1:
		for k in 12:
			for v in [rows[i][k],rows[i+1][k+1],rows[i][k+1],rows[i][k],rows[i+1][k],rows[i+1][k+1]]:
				st.add_vertex(v)
	return [done(st),tube(rims[0],.0017,6,1),tube(rims[1],.0017,6,1)]

# ---- The blades. ----
# Each has its own section, narrowing to the point; the sabre's a little curved.
func blade(d):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	st.set_smooth_group(-1)
	var rows=[]
	var steps=26
	var from=.90 if d.name=="sabre" else .95
	for i in steps+1:
		var u=float(i)/steps
		var close=smoothstep(from,1.,u)
		var half=maxf(lerpf(d.width0,d.width1,u)*(1.-close),.0004)
		var thick=maxf(d.thick*lerpf(1.1,.7,u)*(1.-close),.0003)
		var ring=[]
		for v in section(d.name,u,half,thick):
			ring.append(Vector3(v.x,u*d.blade,d.curve*u*u+v.y))
		rows.append(ring)
	for i in steps:
		var n=rows[i].size()
		for k in n:
			var q=(k+1)%n
			for v in [rows[i][k],rows[i+1][k],rows[i+1][q],rows[i][k],rows[i+1][q],rows[i][q]]:
				st.add_vertex(v)
	st.generate_normals()
	st.index()
	return st.commit()

# Cut across, going round from the edge by the outside: x through the flat, y toward the back.
func section(kind,u,w,t):
	match kind:
		"sabre":
			# A thick back, a hollow in each flat for most of its length, a fine edge.
			var hollow=1.-.62*(1.-smoothstep(.66,.78,u))
			return [Vector2(0,-w),Vector2(t*.80,-w*.25),Vector2(t*.85*hollow,w*.05),Vector2(t*.85*hollow,w*.50),Vector2(t,w*.72),Vector2(t*.75,w),
				Vector2(-t*.75,w),Vector2(-t,w*.72),Vector2(-t*.85*hollow,w*.50),Vector2(-t*.85*hollow,w*.05),Vector2(-t*.80,-w*.25)]
		"epee":
			# Three corners and three hollow sides.
			return [Vector2(-t*.7,-w),Vector2(t*.12,-w*.42),Vector2(t*1.3,0),Vector2(t*.12,w*.42),Vector2(-t*.7,w),Vector2(-t*.30,0)]
	# The rapier: square and strong between the rings, then a ridge down each flat.
	var strong=1.-smoothstep(.045,.075,u)
	var flat=lerpf(.0,.72,strong)
	return [Vector2(t*.10+t*.7*strong,-w),Vector2(t,-w*flat),Vector2(t,w*flat),Vector2(t*.10+t*.7*strong,w),Vector2(-t*.10-t*.7*strong,w),Vector2(-t,w*flat),Vector2(-t,-w*flat),Vector2(-t*.10-t*.7*strong,-w)]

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
