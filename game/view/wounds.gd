extends Node3D
# Optional contact indicators, attached to the solved surface. They have no
# effect on the simulation and are reconstructed from the tape when seeking.
var g=preload("res://view/mesh.gd").new()
var active={}
var last_mode=-1

func clear_all():
	for row in active.values():
		row.patch.free()
	active.clear()

func show_events(s,_fighters,level):
	if last_mode!=level:
		clear_all()
	last_mode=level
	var keep={}
	for m in s.marks:
		var age=(s.t-m.t)/240.
		if age<0 or level==2 or (level==1 and age>.38):
			continue
		keep[m.id]=true
		if not active.has(m.id):
			active[m.id]={"patch":g.oval(self,Vector3.ZERO,Vector3.ONE,"f8e8bc",14)}
		var patch=active[m.id].patch
		patch.position=g.vec(m.surface)
		var held=s.p[1-int(m.who)].embedded==m.id
		var color="f8e8bc" if m.injury==1 else ("f0ae51" if held else "b84637")
		patch.material_override=g.mat(color)
		var size=.020 if m.injury==1 else (.048 if m.disabled or m.injury==3 else .034)
		if m.opened>=0:
			age=minf(age,(s.t-m.opened)/240.)
		patch.scale=Vector3.ONE*(size+.03*maxf(0.,1.-age*4.))
	for k in active.keys():
		if not keep.has(k):
			active[k].patch.free()
			active.erase(k)
