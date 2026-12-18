extends Node3D
# Wounds attached to the solved surface. They have no effect on the
# simulation and are reconstructed from the tape when seeking. The brief
# setting clears surface marks. Holes stay unless marks are off.
var g=preload("res://view/mesh.gd").new()
var active={}
var last_mode=-1
var lining
var flesh

func _init():
	flesh=StandardMaterial3D.new()
	flesh.albedo_color=Color("1c0504")
	flesh.roughness=.6
	flesh.cull_mode=BaseMaterial3D.CULL_DISABLED
	lining=CylinderMesh.new()
	lining.top_radius=1.
	lining.bottom_radius=1.
	lining.height=1.
	lining.radial_segments=16
	lining.rings=1
	lining.cap_bottom=false

func clear_all():
	for row in active.values():
		for part in row.values():
			part.free()
	active.clear()

# Follow the link the blade entered. The torso turns as well as tilting, so
# its wounds use the full chest frame.
func place(m,fighter):
	if int(m.bone)==0:
		var frame=fighter.root.transform
		return [frame*g.vec(m.chest_point),(frame.basis*g.vec(m.chest_heading)).normalized(),(frame.basis*g.vec(m.chest_flat)).normalized()]
	return [g.vec(m.surface),g.vec(m.heading).normalized(),g.vec(m.flat).normalized()]

func show_events(s,fighters,level):
	if last_mode!=level:
		clear_all()
	last_mode=level
	var keep={}
	var channels=[[],[]]
	for m in s.marks:
		var age=(s.t-m.t)/240.
		var deep=m.deep>.004
		var cut=m.injury==0
		if age<0 or level==2 or m.injury==3 or m.off or (level==1 and age>.38 and not deep and not cut):
			continue
		keep[m.id]=true
		if not active.has(m.id):
			active[m.id]={"patch":g.oval(self,Vector3.ZERO,Vector3.ONE,"f8e8bc",10)}
		var row=active[m.id]
		var victim=1-int(m.who)
		var spot=place(m,fighters[victim])
		row.patch.position=spot[0]
		row.patch.material_override=g.mat("f8e8bc" if m.injury==1 else "a3261c",.4)
		# A brief glint at the contact. The wound itself is cut into the skin.
		var size=.007 if m.injury==1 else .0005
		row.patch.scale=Vector3.ONE*(size+.010*maxf(0.,1.-age*6.))
		var out=spot[1]
		# Keep the long side of the opening square to its direction.
		var edge=spot[2]-out*spot[2].dot(out)
		if edge.length_squared()<.01:
			edge=out.cross(Vector3.UP if absf(out.y)<.9 else Vector3.RIGHT)
		edge=edge.normalized()
		if deep:
			var held=s.p[victim].wounds.has(float(m.id))
			var depth=minf(m.deep,m.chord) if m.chord>0. else m.deep
			var start=spot[0]-out*.036
			var end=spot[0]+out*(depth+(.034 if m.through else 0.))
			# The tissue closes around the slit once the blade has gone.
			var slack=0. if held else smoothstep(0.,.30,(s.t-maxf(m.opened,m.t))/240.)
			var wide=lerpf(.0145,.0105,slack)
			var thin=lerpf(.0034,.0015,slack)
			channels[victim].append([start,end,edge,wide,thin,1.])
			# Flesh just under the skin hides the parts that overlap inside.
			# A hole right through is left open so light passes.
			if not row.has("lining"):
				row.lining=g.mesh(self,lining,Vector3.ZERO,Vector3.ONE,flesh)
			var length=minf(.030,depth*.4)
			row.lining.visible=not m.through and not held and depth>.03
			var centre=spot[0]+out*(.020+length*.5)
			row.lining.transform=Transform3D(Basis(edge,out,edge.cross(out)).scaled_local(Vector3(wide*1.5,length,thin*3.)),centre)
		elif cut and m.get("wedge",0.)>0.:
			pass
		elif cut:
			channels[victim].append([spot[0]-out*.020,spot[0]+out*.012,edge,.024,.0009,.85])
	# Where a lodged sword was forced sideways, the slit has grown. Join each
	# place it was held to the next, from where it went in.
	for i in 2:
		if level==2:
			break
		var last={}
		for m in s.marks:
			if 1-int(m.who)==i and m.injury==2 and not m.off and s.t>=m.t:
				last[int(m.id)]=place(m,fighters[i])[0]
		for q in s.p[i].gashes:
			if q.wedge:
				continue
			var mid=g.vec(q.p)
			var along=g.vec(q.along)
			var reach=along*(q.depth+.03)
			var from=last.get(int(q.id),mid)
			# Compare the two places at the same depth.
			var moved=mid-from
			moved-=along*moved.dot(along)
			last[int(q.id)]=mid
			if moved.length()>.004 and moved.length()<.12:
				var centre=mid-moved*.5
				channels[i].append([centre-reach,centre+reach,moved.normalized(),moved.length()*.5+.010,.0030,1.])
			else:
				channels[i].append([mid-reach,mid+reach,g.vec(q.open),.0145,.0030,1.])
	for k in active.keys():
		if not keep.has(k):
			for part in active[k].values():
				part.free()
			active.erase(k)
	for i in 2:
		fighters[i].open_wounds(channels[i])
