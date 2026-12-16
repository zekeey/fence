extends Node3D
var g=preload("res://view/mesh.gd").new()
var active={}
var last_mode=-1

func clear_all():
	for row in active.values():
		row.patch.free()
		row.drops.free()
	active.clear()

func make(m,victim,level):
	var rng=RandomNumberGenerator.new()
	rng.seed=int(m.id)*8191+643
	var target=victim.anchors[int(m.bone)]
	var local=Basis(Vector3.UP,m.angle)*(g.vec(m.pos)-g.vec(m.anchor))
	var n=Basis(Vector3.UP,m.angle)*g.vec(m.local)
	var center=Vector3.ZERO
	var rad=Vector3(.173,.18,.143)
	if m.part==0:
		center=g.vec(m.chest_point)
		n=g.vec(m.chest_normal)
		rad=Vector3.ZERO
	elif m.part==1:
		center=Vector3(0,clampf(local.y-1.615,-.07,.081),0)
		rad=Vector3(.085,.078,.098)
	else:
		var lower=m.bone in [3,5,8,9]
		center.y=.5-m.along
		rad=Vector3(.063,.03,.068) if lower else Vector3(.097,.04,.093)
		n=g.vec(m.radial)
		# The upper sleeve ends in a rounded cap. Keep impacts on that
		# surface when the contact normal points along the arm.
		if m.bone in [2,4]:
			rad.y=.098/maxf(.01,target.basis.y.length())
		else:
			n.y=0.
	if m.bone in [10,11]:
		center=Vector3.ZERO
		n=target.global_basis.inverse()*g.vec(m.local)
		rad=Vector3(.045,.047,.048)
	if n.length()<.001:
		n=Vector3.FORWARD
	n=n.normalized()
	var patch=g.node(target,center+n*rad)
	var axis=n.cross(Vector3.UP if abs(n.y)<.92 else Vector3.RIGHT).normalized()
	patch.basis=Basis(axis,n,axis.cross(n))*Basis(Vector3.UP,rng.randf_range(-.75,.75))
	if m.part>=2:
		patch.scale.y=1.
	var drops=g.node(self)
	var globules=[]
	var pigment=g.mat("7d0c09",.49).duplicate()
	var amount=clampf(m.amount/60.,.13,1.)
	if level==2:
		g.oval(patch,Vector3.ZERO,Vector3(.089,.029,.089),"e0cb89",10)
	else:
		g.oval(patch,Vector3.ZERO,Vector3(.104,.027,.078),pigment,16)
		for j in 11:
			var angle=j*TAU/11.
			var edge=Vector3(cos(angle)*.044,-.004,sin(angle)*.029)
			var w=rng.randf_range(.019,.047)
			g.oval(patch,edge,Vector3(w,.021,w),pigment,10)
		if level==0:
			g.oval(patch,Vector3(0,.011,0),Vector3(.087,.012,.022),"340e0a",14)
			for j in 10:
				var x=(j-4.5)*.008
				var z=(1 if j%2 else -1)*.012
				g.rod(patch,Vector3(x,.011,z),Vector3(x+.006,.014,z*.52),.0023,"ac603e" if j%3 else "572218",6)
			if m.amount>=32:
				g.oval(patch,Vector3(0,.014,0),Vector3(.069,.009,.01),g.mat("b13325",.27),14)
			for i in int(7+amount*11):
				var velocity=g.vec(m.velocity).normalized()*rng.randf_range(.14,.65)+Vector3(rng.randf_range(-.51,.51),rng.randf_range(.12,1.10),rng.randf_range(-.42,.42))
				var bead=g.oval(drops,g.vec(m.pos),Vector3.ONE*.018,g.mat("80130c",.27),8)
				globules.append([bead,velocity,rng.randf_range(.004,.014)])
	return {"patch":patch,"drops":drops,"beads":globules,"ink":pigment,"scale":amount}

func show_events(s,fighters,level):
	if last_mode!=level:
		clear_all()
	last_mode=level
	var keep={}
	for m in s.marks:
		var age=(s.t-m.t)/240.
		if age<0 or (level==2 and age>.18):
			continue
		keep[m.id]=true
		if not active.has(m.id):
			active[m.id]=make(m,fighters[1-int(m.who)],level)
		var row=active[m.id]
		var scale_factor=(.55+row.scale*.44+.26*smoothstep(0.,1.65,age))*(.63 if level==1 else 1.)
		row.patch.scale=Vector3(scale_factor,1.,scale_factor*(2.1 if m.part>=2 else 1.))
		row.ink.albedo_color=Color("a41810").lerp(Color("440e09"),smoothstep(.1,7.,age))
		row.ink.roughness=lerpf(.36,.87,smoothstep(0.,6.,age))
		row.drops.visible=m.round==s.round
		for item in row.beads:
			var p=g.vec(m.pos)
			var v=item[1]
			var hit=(v.y+sqrt(v.y*v.y+19.62*p.y))/9.81
			var t=minf(age,hit)
			item[0].position=p+v*t-Vector3.UP*4.905*t*t
			item[0].scale=Vector3(1.,1.7,1.)*item[2]
			if age>=hit:
				item[0].position.y=.002
				item[0].scale=Vector3(2.9,.225,2.2)*item[2]
	for k in active.keys():
		if not keep.has(k):
			active[k].patch.free()
			active[k].drops.free()
			active.erase(k)
