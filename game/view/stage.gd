extends Node3D
var geom=preload("res://view/mesh.gd").new()
var injuries=preload("res://view/wounds.gd").new()
var court=preload("res://view/court.gd").new()
var spill=preload("res://view/blood.gd").new()
var fighters=[]
var camera=Camera3D.new()
var overlay=[]
var orbit=-.68
var elevation=.21
var radius=3.9
var target=null
var blood=1
var reduced=false
var shade=false
var focus=0
var track={}
var mode=0

func _ready():
	add_child(court)
	add_child(injuries)
	add_child(spill)
	for i in 2:
		var actor=preload("res://view/figure.gd").new()
		add_child(actor)
		actor.build(i)
		fighters.append(actor)
	camera.near=.024
	camera.far=60
	add_child(camera)
	camera.current=true
	for color in ["e1b84c","65d4e0","faf6e1"]:
		var marker=geom.oval(self,Vector3.ZERO,Vector3.ONE*.046,color)
		overlay.append(marker)
		marker.visible=false

func view(s,cam,slot,markers=false):
	mode=cam
	court.update_contacts(s.p)
	# Follow a collapse continuously, including during replay scrubbing.
	var low=1.-smoothstep(.28,.92,s.p[slot].rig[0][1])
	var other_low=1.-smoothstep(.28,.92,s.p[1-slot].rig[0][1])
	var p=s.p[slot]
	var a=geom.vec(p.pos)
	var b=geom.vec(s.p[1-slot].pos)
	a.y=0
	b.y=0
	var f=a.direction_to(b)
	if f.length_squared()<.5:
		f=Vector3.FORWARD
	var u=Vector3.UP
	var mid=(a+b)*.5
	var gap=a.distance_to(b)
	# The cameras over the shoulder and through the eyes look where the
	# player faces, not at the other man. Nothing turns him to face the
	# other now, so a camera on the line between them swung round and drew
	# back whenever he looked away.
	if cam in [0,4,5] and s.finish<0:
		var face=float(p.face)
		f=Vector3(sin(face),0,-cos(face))
		mid=a+f*clampf(gap*.5,.6,2.)
	var r=f.cross(Vector3.UP)
	var aim=mid+u*1.12
	var lens=39.
	var eye=a-f*(1.47+.45*low)+r*1.42+u*1.94
	match cam:
		0:
			aim=mid.lerp(a,.38*low)+u*(1.08-.20*other_low-.55*low)+r*.13
			lens=49
		1:
			eye=mid+r*maxf(4.72+.70*maxf(low,other_low),gap*1.18)+u*1.49-f*.53
			aim=mid+u*.90
			lens=36.
		2:
			eye=mid+r*1.9+u*4.63-f*maxf(2.8,gap*.83)
			lens=47.
		3:
			eye=mid-r*maxf(4.8,gap*1.33)-f*1.6+u*2.31
			lens=34.
			aim=mid+u
		4,5:
			# Keep the arms in view as the head moves forward over the knees.
			# A continuous angle avoids a camera snap at either change of balance.
			var head=geom.vec(p.rig[14])
			var crouch=1.-smoothstep(.28,1.45,head.y)
			eye=head-u*(.065 if cam==4 else .11)-f*(.17+.15*crouch)+r*(.018 if cam==4 else .085)
			eye.y=maxf(.21,eye.y)
			aim=eye+f*2.1-u*((.85 if cam==4 else .92)-.64*crouch+.24*other_low)
			eye+=(-f*.99+u*.69+r*.74)*low
			lens=76. if cam==4 else 69.
		6:
			aim=mid+u*1.22
			if focus==1:
				aim=geom.vec(p.hand)
			if focus==3:
				aim=geom.vec(p.rig[14])
			if focus==4:
				aim=geom.vec(p.rig[0])
			if focus==5:
				aim=geom.vec(p.rig[0]).lerp(geom.vec(p.rig[1]),.8)
			if focus==2:
				if s.touch>=0 and (not s.marks or s.touch>s.marks[-1].t):
					aim=geom.vec(s.touch_point)
				elif s.marks:
					aim=geom.vec(s.marks[-1].pos)
			eye=aim+((r*cos(orbit)+f*sin(orbit))*cos(elevation)+u*sin(elevation))*radius
			lens=38.
		7:
			eye=a+f*1.81+r*1.11+u*1.49
			aim=a+u*1.241+r*.588
			lens=33.
		8:
			eye=a+f*1.5-r*1.26+u*1.58
			aim=a+u*1.33
			lens=34.
	if s.finish>=0 and cam<6:
		# Keep the falling body and the surviving player in frame, even
		# when the local player was using a first-person camera.
		eye=mid+r*maxf(4.15,gap*1.2)+u*1.6-f*.71
		aim=mid+u*.86
		lens=36.
	# Keep both hands in frame on narrower gameplay windows.
	if cam<6:
		var aspect=get_viewport().get_visible_rect().size.aspect()
		if aspect<1.6:
			lens=rad_to_deg(2.*atan(tan(deg_to_rad(lens)*.5)*1.6/aspect))
	camera.position=eye
	camera.fov=lens
	camera.look_at(aim)
	if s.finish<0 and cam in [0,4,5]:
		var room=frame_hands(p)
		if cam!=0 and room>0.:
			# Stay over the near shoulder when a hand drops close to the body.
			camera.position+=r*minf(.58,room*1.6)
			camera.look_at(aim)
			frame_hands(p)
	for i in 2:
		var first=i==slot and cam in [4,5] and s.finish<0
		var offset=camera.position.distance_to(geom.vec(p.rig[14])) if first else 0.
		fighters[i].animate(s,first,offset)
	injuries.show_events(s,fighters,blood)
	for actor in fighters:
		actor.viscera(s,blood!=2)
	spill.show_state(s,court,fighters,blood)
	for fighter in fighters:
		fighter.parted.paint(blood!=2)
	for i in 3:
		overlay[i].visible=markers and (i<2 or s.bind>0)
	overlay[0].position=geom.vec(p.want)
	overlay[1].position=geom.vec(p.tip)
	overlay[2].position=geom.vec(s.cross)

# Pull back along the view ray as a palm approaches an edge. The soft
# margin keeps the transition continuous without relying on previous frames.
func frame_hands(p):
	var aspect=get_viewport().get_visible_rect().size.aspect()
	var spread=tan(deg_to_rad(camera.fov)*.5)
	var padding=.075
	var needed=-INF
	for k in [4,10]:
		var v=camera.to_local(geom.vec(p.rig[k]))
		var size=maxf(absf(v.y)+padding,(absf(v.x)+padding)/aspect)
		needed=maxf(needed,v.z+size/spread)
	if needed>-padding:
		var offset=needed if needed>padding else pow(needed+padding,2.)/(4.*padding)
		camera.position+=camera.basis.z*minf(.48,offset)
		return minf(.48,offset)
	return 0.
