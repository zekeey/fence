extends RefCounted
# Cuts and sews what a man wears: rings and panels of cloth, each corner held by one or more of his parts, so that
# it bends at the joints without a gap. All is made in the reference pose (upright, arms down, facing -Z, metres).
# What is sewn into different pieces but meets at the same place shares its normals: no seam is seen there.
var pieces={}
var normals={}           # Of each place, summed over the faces that meet there.
var sharp=0              # Faces made under different numbers do not smooth into one another.

var loose=false          # What hangs over the rest, and has no flesh right under it: cut, one sees through it.

func dye(slot):
	return Color((slot+.5)/16.,1. if loose else 0.,0,1)

func piece(name):
	if not pieces.has(name):
		pieces[name]={"at":PackedVector3Array(),"uv":PackedVector2Array(),"dye":PackedColorArray(),"bones":PackedInt32Array(),"weights":PackedFloat32Array(),"keys":[],"faces":PackedInt32Array()}
	return pieces[name]

# A corner: where, where in the picture of marks, which dye, and what holds it: [part, how much, part, how much ..].
func corner(name,at,uv,slot,hold):
	var p=piece(name)
	p.at.append(at)
	p.uv.append(uv)
	p.dye.append(dye(slot))
	p.keys.append(Vector4i(roundi(at.x*20000.),roundi(at.y*20000.),roundi(at.z*20000.),sharp))
	var all=0.
	for k in range(1,hold.size(),2): all+=hold[k]
	for k in 4:
		p.bones.append(int(hold[k*2]) if k*2<hold.size() else 0)
		p.weights.append(hold[k*2+1]/all if k*2<hold.size() else 0.)
	return p.at.size()-1

# Seen from outside the three go round with the clock.
func face(name,a,b,c):
	var p=pieces[name]
	var n=(p.at[c]-p.at[a]).cross(p.at[b]-p.at[a])
	if n.length_squared()<1e-16: return
	p.faces.append_array([a,b,c])
	for k in [a,b,c]: normals[p.keys[k]]=normals.get(p.keys[k],Vector3.ZERO)+n

func finish():
	var made={}
	for name in pieces:
		var p=pieces[name]
		var n=PackedVector3Array()
		for k in p.keys: n.append(normals.get(k,Vector3.UP).normalized())
		var a=[]
		a.resize(Mesh.ARRAY_MAX)
		a[Mesh.ARRAY_VERTEX]=p.at
		a[Mesh.ARRAY_NORMAL]=n
		a[Mesh.ARRAY_TEX_UV]=p.uv
		a[Mesh.ARRAY_COLOR]=p.dye
		# (Bent as it is drawn: art/carried.gdshaderinc.)
		var which=PackedFloat32Array()
		for q in p.bones: which.append(q)
		a[Mesh.ARRAY_CUSTOM0]=which
		a[Mesh.ARRAY_CUSTOM1]=p.weights
		a[Mesh.ARRAY_INDEX]=p.faces
		var m=ArrayMesh.new()
		m.add_surface_from_arrays(Mesh.PRIMITIVE_TRIANGLES,a,[],{},(Mesh.ARRAY_CUSTOM_RGBA_FLOAT<<Mesh.ARRAY_FORMAT_CUSTOM0_SHIFT)|(Mesh.ARRAY_CUSTOM_RGBA_FLOAT<<Mesh.ARRAY_FORMAT_CUSTOM1_SHIFT))
		made[name]=m
	return made

# ---- A tube of rings along a way. ----
# Each ring: at, way (along the tube, from the first ring to the last), front (what lies at the middle of the
# picture), wide and deep (half), hold, dye, piece; and if wanted v (how far down the picture), form (a Callable:
# from the angle and the place to the place). The picture is as one sees it from outside; `turned`, as in a mirror. Dye and piece are those of the band from this ring to the next.
const PLAIN=Rect2(.985,.985,.01,.01)     # Where the picture is empty.
func tube(rings,sides,picture=PLAIN,shut=[false,false],turned=false):
	var v0=0.
	var long=[0.]
	for i in range(1,rings.size()): long.append(long[-1]+rings[i].at.distance_to(rings[i-1].at))
	var places=[]
	for i in rings.size():
		var r=rings[i]
		var t=r.way.normalized()
		var f=(r.front-t*r.front.dot(t)).normalized()
		var x=t.cross(f)
		var row=[]
		for k in sides+1:
			var a=TAU*(k%sides)/sides-PI
			var p=r.at+x*r.wide*sin(a)+f*r.deep*cos(a)
			if r.has("form"): p=r.form.call(a,p)
			row.append(p)
		places.append(row)
	for i in rings.size()-1:
		var r=rings[i]
		var rows=[]
		for j in [i,i+1]:
			var q=rings[j]
			var v=q.get("v",long[j]/maxf(long[-1],1e-6))
			var row=[]
			for k in sides+1:
				var u=float(k)/sides
				row.append(corner(r.piece,places[j][k],picture.position+picture.size*Vector2(u if turned else 1.-u,v),r.dye,q.hold))
			rows.append(row)
		for k in sides:
			face(r.piece,rows[0][k],rows[1][k+1],rows[0][k+1])
			face(r.piece,rows[0][k],rows[1][k],rows[1][k+1])
	for e in 2:
		if not shut[e]: continue
		var i=0 if e==0 else rings.size()-1
		var r=rings[i]
		var name=rings[mini(i,rings.size()-2)].piece
		var slot=rings[mini(i,rings.size()-2)].dye
		var mid=Vector3.ZERO
		for k in sides: mid+=places[i][k]/sides
		mid+=r.way.normalized()*(-.18 if e==0 else .18)*minf(r.wide,r.deep)
		var spot=picture.position+picture.size*Vector2(.5,float(e)) if picture!=PLAIN else PLAIN.position
		var c=corner(name,mid,spot,slot,r.hold)
		var rim=[]
		for k in sides: rim.append(corner(name,places[i][k],spot,slot,r.hold))
		for k in sides:
			if e==0: face(name,c,rim[k],rim[(k+1)%sides])
			else: face(name,c,rim[(k+1)%sides],rim[k])

# ---- A panel lying on something: rows of [at, uv, hold], its rim turned in toward `back` of each. ----
func panel(name,rows,slot,rim,lining=-1):
	var ids=[]
	for row in rows:
		var line=[]
		for c in row: line.append(corner(name,c[0],c[1],slot,c[2]))
		ids.append(line)
	var n=rows.size()
	var m=rows[0].size()
	for i in n-1:
		for k in m-1:
			face(name,ids[i][k],ids[i+1][k+1],ids[i][k+1])
			face(name,ids[i][k],ids[i+1][k],ids[i+1][k+1])
	# Round the edge: along the top, down the far side, back and up again.
	var edge=[]
	for k in m-1: edge.append([0,k])
	for i in n-1: edge.append([i,m-1])
	for k in m-1: edge.append([n-1,m-1-k])
	for i in n-1: edge.append([n-1-i,0])
	var under=[]
	for i in n:
		var line=[]
		for k in m:
			var on_edge=i==0 or k==0 or i==n-1 or k==m-1
			line.append(corner(name,rows[i][k][0]+rim.call(i,k),PLAIN.position if lining>=0 else rows[i][k][1],lining if lining>=0 else slot,rows[i][k][2]) if on_edge or lining>=0 else -1)
		under.append(line)
	for j in edge.size():
		var a=edge[j]
		var b=edge[(j+1)%edge.size()]
		face(name,ids[a[0]][a[1]],ids[b[0]][b[1]],under[b[0]][b[1]])
		face(name,ids[a[0]][a[1]],under[b[0]][b[1]],under[a[0]][a[1]])
	if lining>=0:
		for i in n-1:
			for k in m-1:
				face(name,under[i][k],under[i][k+1],under[i+1][k+1])
				face(name,under[i][k],under[i+1][k+1],under[i+1][k])

# ---- Small things. ----
func egg(name,at,size,hold,slot,sides=8,rows=4,front=Vector3.FORWARD):
	var rings=[]
	for i in range(1,rows):
		var a=PI*i/rows
		rings.append({"at":at+Vector3.UP*cos(a)*size.y*.5,"way":Vector3.DOWN,"front":front,"wide":size.x*.5*sin(a),"deep":size.z*.5*sin(a),"hold":hold,"dye":slot,"piece":name})
	tube(rings,sides,PLAIN,[true,true])

# A flat plate with a thickness: its outline in the plane of x and y, seen from out.
func plate(name,at,x,y,outline,thick,hold,slot,picture=PLAIN):
	var out=x.cross(y).normalized()
	var top=[]
	var low=[]
	var lo=outline[0]
	var hi=outline[0]
	for q in outline: lo=lo.min(q); hi=hi.max(q)
	for q in outline:
		var p=at+x*q.x+y*q.y
		var s=(q-lo)/(hi-lo)
		var uv=picture.position+picture.size*Vector2(s.x,1.-s.y)
		top.append(corner(name,p+out*thick,uv,slot,hold))
		low.append(corner(name,p-out*.002,PLAIN.position,slot,hold))
	var n=outline.size()
	# (The outline goes round against the clock.)
	for k in range(1,n-1): face(name,top[0],top[k+1],top[k])
	for k in n:
		var j=(k+1)%n
		face(name,top[k],top[j],low[j])
		face(name,top[k],low[j],low[k])

# A frame, as of a buckle: half its width and height, and how broad the metal.
func frame(name,at,x,y,half,broad,thick,hold,slot):
	var out=x.cross(y).normalized()
	var rows=[[],[],[],[]]
	for s in [Vector2(-1,-1),Vector2(1,-1),Vector2(1,1),Vector2(-1,1)]:
		var o=Vector2(s.x*half.x,s.y*half.y)
		var i=Vector2(s.x*(half.x-broad),s.y*(half.y-broad))
		var t=PLAIN.position
		rows[0].append(corner(name,at+x*o.x+y*o.y-out*.002,t,slot,hold))
		rows[1].append(corner(name,at+x*o.x+y*o.y+out*thick,t,slot,hold))
		rows[2].append(corner(name,at+x*i.x+y*i.y+out*thick,t,slot,hold))
		rows[3].append(corner(name,at+x*i.x+y*i.y-out*.002,t,slot,hold))
	for r in 3:
		for k in 4:
			var j=(k+1)%4
			face(name,rows[r][k],rows[r+1][k],rows[r+1][j])
			face(name,rows[r][k],rows[r+1][j],rows[r][j])
