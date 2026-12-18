extends Node3D
# Wounds attached to the solved surface. They have no effect on the
# simulation and are reconstructed from the tape when seeking. The brief
# setting clears surface marks. Holes stay unless marks are off.
var g=preload("res://view/mesh.gd").new()
const HOLE=.021
var active={}
var last_mode=-1

func clear_all():
	for row in active.values():
		row.patch.free()
	active.clear()

# Follow the link the blade entered. The torso turns as well as tilting, so
# its wounds use the full chest frame.
func place(m,fighter):
	if int(m.bone)==0:
		var frame=fighter.root.transform
		return [frame*g.vec(m.chest_point),(frame.basis*g.vec(m.chest_heading)).normalized()]
	return [g.vec(m.surface),g.vec(m.heading).normalized()]

func show_events(s,fighters,level):
	if last_mode!=level:
		clear_all()
	last_mode=level
	var keep={}
	var channels=[[],[]]
	for m in s.marks:
		var age=(s.t-m.t)/240.
		if age<0 or level==2 or (level==1 and age>.38 and m.deep<=.004):
			continue
		keep[m.id]=true
		if not active.has(m.id):
			active[m.id]={"patch":g.oval(self,Vector3.ZERO,Vector3.ONE,"f8e8bc",14)}
		var row=active[m.id]
		var victim=1-int(m.who)
		var spot=place(m,fighters[victim])
		row.patch.position=spot[0]
		row.patch.material_override=g.mat("f8e8bc" if m.injury==1 else "a3261c",.4)
		var size=.018 if m.injury==1 else .032
		var deep=m.deep>.004
		if deep:
			# The opening itself marks the spot once the flash has passed.
			size=.0005
		row.patch.scale=Vector3.ONE*(size+.034*maxf(0.,1.-age*4.))
		if deep:
			var depth=minf(m.deep,m.chord) if m.chord>0. else m.deep
			var out=spot[1]
			var start=spot[0]-out*.016
			var end=spot[0]+out*(depth+(.034 if m.through else 0.))
			channels[victim].append([start-out*.02,end,HOLE])
	for k in active.keys():
		if not keep.has(k):
			active[k].patch.free()
			active.erase(k)
	for i in 2:
		fighters[i].open_wounds(channels[i])
