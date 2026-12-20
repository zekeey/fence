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
	var bleeds=[[],[]]
	var losing={}
	if s.has("blood"):
		for w in s.blood.wounds:
			losing[int(w[0])]=w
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
		# The simulation's surface is a simple capsule. Put the wound where
		# the line of the blade meets the skin that is drawn.
		spot[0]=fighters[victim].skin_point(int(m.bone),spot[0],spot[1].normalized())
		if losing.has(int(m.id)):
			# The run grows with what the wound has lost, and stays glossy
			# while it is still flowing.
			var w=losing[int(m.id)]
			var fall=g.vec(m.fall) if m.has("fall") else Vector3.DOWN
			if fall.length_squared()<.25:
				fall=Vector3.DOWN
			bleeds[victim].append([spot[0],-spot[1],minf(.42,.03+float(w[2])*.0035),clampf(float(w[1])/2.,.12,1.),int(m.bone),fall.normalized()])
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
			var into=out
			var line=m.get("line",[])
			if held and line.size()==3:
				# While the blade is in, the hole is where the blade is, which
				# need not be where it went in: levered hard, it tears through.
				into=g.vec(line[1]).normalized()
				var keen=g.vec(line[2])
				keen-=into*keen.dot(into)
				var flat=keen.normalized() if keen.length_squared()>.01 else edge
				var at=fighters[victim].skin_point(int(m.bone),g.vec(line[0]),into)
				var reach=g.vec(line[0])+into*(float(m.get("inside",depth))+(.034 if m.through else 0.))
				channels[victim].append([at-into*.036,reach,flat,wide,thin,1.,int(m.bone)])
			else:
				channels[victim].append([start,end,edge,wide,thin,1.,int(m.bone)])
			# What the blade tore open between where it went in and the
			# furthest it has been worked from there, at the front and, if
			# it came through, at the back.
			var tear=m.get("tear",[])
			for k in range(0,tear.size()-1,2):
				var a=g.vec(tear[k])
				var b=g.vec(tear[k+1])
				if a.distance_to(b)<.008:
					continue
				var way=into if k==0 else -into
				a=fighters[victim].skin_point(int(m.bone),a,way)
				b=fighters[victim].skin_point(int(m.bone),b,way)
				var across=b-a
				across-=way*across.dot(way)
				if across.length()<.006:
					continue
				var mid=(a+b)*.5
				channels[victim].append([mid-way*.03,mid+way*.07,across.normalized(),across.length()*.5+wide,thin*1.8,1.,int(m.bone)])
			# Flesh just under the skin hides the parts that overlap inside.
			# A hole right through is left open so light passes.
			if not row.has("lining"):
				row.lining=g.mesh(self,lining,Vector3.ZERO,Vector3.ONE,flesh)
			var length=minf(.030,depth*.4)
			row.lining.visible=not m.through and not held and depth>.03
			var centre=spot[0]+out*(.020+length*.5)
			row.lining.transform=Transform3D(Basis(edge,out,edge.cross(out)).scaled_local(Vector3(wide*1.5,length,thin*3.)),centre)
		elif cut:
			channels[victim].append([spot[0]-out*.020,spot[0]+out*.012,edge,.024,.0009,.85,int(m.bone)])
	# A trunk opened by a hard cut gapes along the line of the cut.
	if level!=2:
		for i in 2:
			for gash in s.p[i].get("gashes",[]):
				var at=g.vec(gash.at)
				var n=g.vec(gash.n).normalized()
				var along=g.vec(gash.along)
				along=(along-n*along.dot(n)).normalized()
				var open=smoothstep(0.,.35,(s.t-float(gash.t))/240.)
				channels[i].append([at+n*.035,at-n*.05,along,float(gash.length)*.5,.004+.028*open,1.,0])
	for k in active.keys():
		if not keep.has(k):
			for part in active[k].values():
				part.free()
			active.erase(k)
	for i in 2:
		fighters[i].open_wounds(channels[i])
		fighters[i].bleed(bleeds[i])
