extends RefCounted
# Draws what a clean cut leaves. The body keeps its own meshes, ended by a
# plane. A piece that came off is drawn with copies of the same meshes, ended
# by the same plane from the other side. All of it comes from the displayed
# tick, so seeking and replays need nothing more.
const LENGTH={0:.434,2:.338,3:.319,4:.338,5:.319,6:.459,7:.459,8:.454,9:.454,14:.268}
# Simulated link to the points at its ends.
const ENDS={0:[1,0],2:[2,3],3:[3,4],4:[8,9],5:[9,10],6:[5,6],7:[11,12],8:[6,7],9:[12,13],14:[1,14]}
# Distance across the body where a cut passes, for the face of the cut.
const ROUND={2:[.081,.072],3:[.067,.050],4:[.081,.072],5:[.067,.050],6:[.097,.079],7:[.097,.079],8:[.078,.052],9:[.078,.052],14:[.070,.062]}
const TORSO=[[.10,.157,.131],[.25,.13,.117],[.32,.135,.115],[.60,.18,.128],[.85,.217,.127],[.96,.211,.126]]
var body
var faces=[]
var pieces={}
var flesh
var bone
var blood=true
var cut_now={}

func build(figure):
	body=figure
	flesh=ShaderMaterial.new()
	flesh.shader=preload("res://art/flesh.gdshader")
	bone=StandardMaterial3D.new()
	bone.roughness=.6
	bone.cull_mode=BaseMaterial3D.CULL_DISABLED

func paint(shown):
	blood=shown
	var skin=body.torso_skins[0].get_shader_parameter("tint")
	flesh.set_shader_parameter("skin",skin)
	flesh.set_shader_parameter("plain",not shown)
	bone.albedo_color=Color("e6d9bd") if shown else skin*.6
	for m in body.skins:
		m.set_shader_parameter("inside",Color("5a100d") if shown else skin*.5)

# Stretch each stump back to its whole length, so that the mesh keeps its
# shape and only the plane ends it.
func extend(p,x):
	cut_now={}
	for c in p.get("cuts",[]):
		var link=int(c.link)
		var n=body.g.vec(c.n)
		var at
		if link==1:
			at=x[14]
		else:
			var ends=ENDS[link]
			at=x[ends[1]]
			var axis=(at-x[ends[0]]).normalized()
			if axis.length_squared()<.5:
				axis=n
			x[ends[1]]=x[ends[0]]+axis*LENGTH[link]
		cut_now[int(c.part)]={"c":c,"at":at,"n":n}

func gone(a,b):
	# Whether a drawn part lies beyond a cut. A socket has the same a and b.
	for part in cut_now:
		var c=cut_now[part].c
		if part==1 and c.level==2 and a==14 and b==14:
			return true
		if part==0 and (a in [5,6,7,11,12,13,15,16]):
			return true
		if part<2:
			continue
		var base=2+6*((part-2)%2)+(3 if part>=4 else 0)
		var tail=[base+1,base+2]
		if part>=4:
			tail.append(15+part-4)
		if c.level==1:
			tail.remove_at(0)
		if a in tail:
			return true
	return false

func slice(part,at,n,side):
	var m=part.material_override
	if n==null:
		m.set_shader_parameter("severed",false)
		return
	n=n*side
	m.set_shader_parameter("severed",true)
	m.set_shader_parameter("plane",Vector4(n.x,n.y,n.z,n.dot(at)))

# Half sizes of the body where the cut passes.
func size_at(link,keep):
	if link==0:
		var t=1.-keep
		var last=TORSO[0]
		for row in TORSO:
			if row[0]>=t:
				var f=clampf((t-last[0])/maxf(row[0]-last[0],.001),0.,1.)
				return Vector2(lerpf(last[1],row[1],f),lerpf(last[2],row[2],f))
			last=row
		return Vector2(last[1],last[2])
	if link==1:
		return Vector2.ONE*.112
	var r=ROUND[link]
	var taper=lerpf(r[0],r[1],smoothstep(.2,.75,keep))
	return Vector2.ONE*taper

# The face of the cut: an ellipse, longer the more the cut slants.
func face(parent,at,n,axis,right,link,keep):
	var row=[body.g.rod(parent,Vector3.ZERO,Vector3.UP,1.,flesh,32),body.g.rod(parent,Vector3.ZERO,Vector3.UP,1.,bone,20)]
	lay(row,at,n,axis,right,link,keep)
	return row

func lay(row,at,n,axis,right,link,keep,known=null):
	var size=size_at(link,keep) if known==null else known
	var slant=clampf(absf(n.dot(axis)),.35,1.)
	if link==1:
		slant=1.
	var down=(axis-n*axis.dot(n))
	var long=down.normalized() if down.length_squared()>.0001 else right
	var wide=long.cross(n).normalized()
	# The torso is wider than it is deep.
	var across=lerpf(size.y,size.x,absf(wide.dot(right))) if link==0 else size.x
	var along=lerpf(size.y,size.x,absf(long.dot(right))) if link==0 else size.x
	row[0].transform=Transform3D(Basis(wide*across*.96,n*.0016,long*along/slant*.96),at-n*.0010)
	var core={0:.030,1:.0,14:.019}.get(link,.0155)
	row[1].visible=core>0.
	row[1].transform=Transform3D(Basis(wide*core,n*.0016,long*core/slant),at+n*(.0-.0002)-(body.root.basis.z*-.055 if link==0 else Vector3.ZERO))

var tick=0
func show(p,x,alpha):
	for row in faces:
		for part in row:
			part.free()
	faces.clear()
	var right=body.root.basis.x.normalized()
	for item in body.links+body.sockets:
		var a=item[1]
		var b=item[2] if item.size()>2 else item[1]
		var hide=not cut_now.is_empty() and gone(a,b)
		if item[0] in body.close_parts:
			item[0].visible=item[0].visible and not hide
		else:
			item[0].visible=not hide
		slice(item[0],null,null,1.)
	body.head.visible=body.head.visible and not (cut_now.has(1) and cut_now[1].c.level==2)
	slice(body.head,null,null,1.)
	for part in cut_now:
		var row=cut_now[part]
		var link=int(row.c.link)
		var ends=[1,14] if link==1 else ENDS[link]
		for item in body.links:
			if (item[1]==ends[0] and item[2]==ends[1]) or (item[1]==ends[1] and item[2]==ends[0]):
				slice(item[0],row.at,row.n,1.)
		for item in body.sockets:
			if item[1]==ends[0]:
				slice(item[0],row.at,row.n,1.)
		if link==1:
			slice(body.head,row.at,row.n,1.)
		var axis=x[ends[0]].direction_to(x[ends[1]])
		if alpha>.5:
			faces.append(face(body,row.at,row.n,axis,right,link,float(row.c.keep)))
	chops(p,x,right)
	show_pieces(p)

const GROUP={2:0,3:0,10:0,4:1,5:1,11:1,6:2,8:2,15:2,7:3,9:3,16:3}
const BALL={10:.068,11:.068,15:.055,16:.055,1:.112}
# A chop that stopped leaves a wedge. The skin opens along two planes that
# meet where the edge got to, and each plane is drawn as a face of the cut.
func chops(p,x,right):
	var groups=[[],[],[],[],[]]
	for q in p.get("gashes",[]):
		if not q.wedge:
			continue
		var link=int(q.link)
		var root=body.g.vec(q.p)
		var open=body.g.vec(q.open).normalized()
		var line=body.g.vec(q.along)
		line=(line-open*line.dot(open)).normalized()
		var age=(tick-float(q.t))/240.
		# It gapes as the sword leaves and the weight pulls it open.
		var gape=lerpf(.035,.40 if GROUP.has(link) else .46,smoothstep(0.,.55,age))
		var trunk=not GROUP.has(link)
		groups[GROUP.get(link,4)].append([root,open,line,gape,q.depth+.03 if not trunk else q.depth+.05,.16 if not trunk else .30])
		if q.depth<.012:
			continue
		var here=link
		var size=Vector2.ONE*.07
		var a=root
		var axis=open.cross(line)
		var keep=.5
		if BALL.has(link):
			a=x[14] if link==1 else x[{10:4,11:10,15:7,16:13}[link]]
			size=Vector2.ONE*BALL[link]
		else:
			if link in [12,13]:
				here=0
			var ends=ENDS[here]
			a=x[ends[0]]
			axis=a.direction_to(x[ends[1]])
			keep=clampf((root-a).dot(axis)/LENGTH[here],.02,.98)
			size=size_at(here,keep)
		var n=open.cross(line).normalized()
		for side in [-1.,1.]:
			var slope=atan(gape)
			var up=open*cos(slope)+n*side*sin(slope)
			var out=up.cross(line).normalized()
			if out.dot(n)*side>0.:
				out=-out
			var at
			var wide=size
			if BALL.has(link):
				var far=(a-root).dot(out)
				at=a-out*far
				wide=Vector2.ONE*sqrt(maxf(0.,size.x*size.x-far*far))
			else:
				var lean=axis.dot(out)
				if absf(lean)<.22:
					continue
				at=a+axis*((root-a).dot(out)/lean)
			var row=[body.g.rod(body,Vector3.ZERO,Vector3.UP,1.,flesh,32),body.g.rod(body,Vector3.ZERO,Vector3.UP,1.,bone,20)]
			var m=flesh.duplicate()
			m.set_shader_parameter("clipped",true)
			m.set_shader_parameter("root",root)
			m.set_shader_parameter("open",open)
			row[0].material_override=m
			lay(row,at,out,axis,right,1 if BALL.has(link) else here,keep,wide)
			if not BALL.has(link) and q.depth<size.x*.8:
				row[1].visible=false
			faces.append(row)
	body.open_wedges(body.torso_skins,groups[4])
	for k in 4:
		body.open_wedges(body.limb_skins[k],groups[k])

func show_pieces(p):
	var keep={}
	for q in p.get("pieces",[]):
		var id="%d %d %d" % [q.t,q.part,q.link]
		keep[id]=true
		if not pieces.has(id):
			pieces[id]=make(q)
		pose(pieces[id],q)
	for id in pieces.keys():
		if not keep.has(id):
			pieces[id].node.free()
			pieces.erase(id)

func copy(parent,source):
	var n=source.duplicate()
	n.material_override=source.material_override.duplicate()
	n.material_override.set_shader_parameter("holes",0)
	n.material_override.set_shader_parameter("drain",0.)
	n.material_override.set_shader_parameter("fade",1.)
	parent.add_child(n)
	n.visible=true
	return n

# Parts are [node, first point, last point] in the body's own numbering.
func make(q):
	var node=body.g.node(body)
	var made={"node":node,"links":[],"balls":[],"head":null,"cut":[]}
	var link=int(q.link)
	var has={}
	for a in q.from:
		if a>=0:
			has[int(a)]=true
	if link==1:
		made.head=copy(node,body.head)
		made.cut.append(made.head)
	else:
		var ends=ENDS[link]
		for item in body.links:
			var pair=[item[1],item[2]]
			var here=(ends[0] in pair and ends[1] in pair)
			if here or (has.has(item[1]) and has.has(item[2])):
				var n=copy(node,item[0])
				made.links.append([n,item[1],item[2]])
				if here:
					made.cut.append(n)
		for item in body.sockets:
			if has.has(item[1]):
				var n=copy(node,item[0])
				made.balls.append([n,item[1]])
				if item[1]==ends[1]:
					made.cut.append(n)
			elif item[1]==ends[0] and link!=0:
				var n=copy(node,item[0])
				made.balls.append([n,item[1]])
				made.cut.append(n)
		if link==14:
			made.head=copy(node,body.head)
			made.cut.append(made.head)
	made.face=[body.g.rod(node,Vector3.ZERO,Vector3.UP,1.,flesh,32),body.g.rod(node,Vector3.ZERO,Vector3.UP,1.,bone,20)]
	return made

func pose(made,q):
	var g=body.g
	var x=[]
	for v in q.x:
		x.append(g.vec(v))
	var n=g.vec(q.n)
	var at=x[0]
	var axis=x[0].direction_to(x[1])
	var mark=x[2]-x[0]
	mark=(mark-axis*mark.dot(axis)).normalized()
	var link=int(q.link)
	var place={}
	for k in q.from.size():
		if q.from[k]>=0:
			place[int(q.from[k])]=x[k]
	# Both ends of the cut link, as far apart as when it was whole.
	if link!=1:
		place[ENDS[link][0]]=x[1]-axis*LENGTH[link]
	for item in made.links:
		g.align(item[0],place[item[1]],place[item[2]])
		if item[1]==0 and item[2]==1:
			var up=-axis
			item[0].basis=Basis(mark.cross(up).normalized(),up,-mark).scaled_local(Vector3(1.,LENGTH[0],1.))
	for item in made.balls:
		item[0].position=place[item[1]]
	if made.head:
		var top=axis
		made.head.basis=Basis(mark.cross(top).normalized(),top,-mark).scaled_local(Vector3.ONE*.224)
		made.head.position=at if link==1 else x[1]
	for part in made.cut:
		slice(part,at,n,-1.)
	lay(made.face,at,-n,axis,mark.cross(axis).normalized(),link,float(q.keep))
