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
# Where the cameras over the shoulder and through the eyes look, as a yaw in
# the same sense as a fighter's facing. It is kept from frame to frame, and
# only the other man's movement turns it, so turning, cutting and leaning
# never move the screen. It reads nothing of the player's own facing.
var heading=0.
var spin=0.
var chasing=false
# The tick, camera and side of the last view that kept the heading. A seen
# tick below zero makes the next one start afresh.
var seen=-1
var seen_cam=-1
var seen_slot=-1
var head_at=Vector3.ZERO
# How far a fall or a lost sword has the close views drawn back to keep the
# hands, eased in and out so that it never snaps the view.
var fallen=0.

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
	# The cameras over the shoulder and through the eyes keep their own
	# heading (see follow). Turning the body under it leaves the screen still.
	var dt=-1.
	if cam in [0,4,5] and s.finish<0:
		dt=follow(s,cam,slot,a)
		f=Vector3(sin(heading),0,-cos(heading))
		# A fixed metre ahead, so the shoulder view keeps one angle to the
		# heading. Measured from the gap, it swung as the feet shuffled
		# through a turn.
		mid=a+f
		# Only a collapse draws these views back. A step, a lunge or a lean
		# lowers the hips to about .83 m, and that must leave them still.
		low=1.-smoothstep(.28,.80,s.p[slot].rig[0][1])
	else:
		seen=-1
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
			# The eye rides the head through a 6 Hz filter, so a lean or a
			# stumble carries it without shaking the view. It never trails the
			# head by more than 6 cm, which keeps it inside the hidden head.
			var head=geom.vec(p.rig[14])
			if dt<0.:
				head_at=head
			else:
				head_at=head+(head_at.lerp(head,1.-exp(-TAU*6.*dt))-head).limit_length(.06)
			head=head_at
			# Keep the arms in view as the head moves forward over the knees.
			# A continuous angle avoids a camera snap at either change of balance.
			var crouch=1.-smoothstep(.28,1.45,head.y)
			eye=head-u*(.065 if cam==4 else .11)-f*(.17+.15*crouch)+r*(.018 if cam==4 else .085)
			eye.y=maxf(.21,eye.y)
			aim=eye+f*2.1-u*((.85 if cam==4 else .92)-.64*crouch+.24*other_low)
			eye+=(-f*.99+u*.69+r*.74)*low
			# Six degrees wider than before, for hands that now stay where
			# the body puts them when it turns under the view. Standing, the
			# view no longer draws back to fit them.
			lens=82. if cam==4 else 75.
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
	# On the ground or without a sword, and only then, the close views draw
	# back as a hand nears the edge, as the brief asks of a fall: empty hands
	# hang below the view. Fencing, nothing the hands do moves the screen.
	if cam in [0,4,5] and s.finish<0:
		var down=1. if p.down or not p.attached else 0.
		fallen=down if dt<0. else move_toward(fallen,down,dt/.4)
		if fallen>0.:
			var room=frame_hands(p,fallen)
			if cam!=0 and room>0.:
				# Stay over the near shoulder when a hand drops close to the body.
				camera.position+=r*minf(.58,room*1.6)
				camera.look_at(aim)
				frame_hands(p,fallen)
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

# Pull back along the view ray as a palm approaches an edge, by `weight`
# of what it needs. The soft margin keeps the transition continuous without
# relying on previous frames.
func frame_hands(p,weight):
	var aspect=get_viewport().get_visible_rect().size.aspect()
	var spread=tan(deg_to_rad(camera.fov)*.5)
	var padding=.075
	var needed=-INF
	for k in [4,10]:
		var v=camera.to_local(geom.vec(p.rig[k]))
		var size=maxf(absf(v.y)+padding,(absf(v.x)+padding)/aspect)
		needed=maxf(needed,v.z+size/spread)
	if needed>-padding:
		var offset=(needed if needed>padding else pow(needed+padding,2.)/(4.*padding))*weight
		camera.position+=camera.basis.z*minf(.48,offset)
		return minf(.48,offset)
	return 0.

# Turn the heading toward the other man's chest only once it leaves the
# middle of the screen, 20 degrees either side. Then ease toward him, never
# faster than 1 rad/s, and stop about 8 degrees short so the screen rests
# again. Returns the seconds since the last view, or -1 when the view starts
# afresh: a seek, a restart, a step back in time, a jump longer than a live
# frame can make, or another camera or side. Then it looks straight at him.
func follow(s,cam,slot,a):
	var t=int(s.t)
	var dt=(t-seen)/240.
	var fresh=seen<0 or cam!=seen_cam or slot!=seen_slot or t==0 or dt<0. or dt>.25
	seen=t
	seen_cam=cam
	seen_slot=slot
	if fresh:
		spin=0.
		chasing=false
	var chest=geom.vec(s.p[1-slot].rig[1])
	var to=Vector2(chest.x-a.x,chest.z-a.z)
	# Too close to read a bearing, as in a clinch. Hold the view.
	if to.length()<.3:
		spin=0.
		chasing=false
		return -1. if fresh else dt
	var off=wrapf(atan2(to.x,-to.y)-heading,-PI,PI)
	if fresh:
		heading=wrapf(heading+off,-PI,PI)
		return -1.
	if absf(off)>.349:
		chasing=true
	elif absf(off)<.14:
		chasing=false
	# Aim at 6 degrees short of him, so the approach ends near 8 degrees
	# with little speed left, and reach full speed over a quarter second.
	var want=signf(off)*clampf((absf(off)-.105)/.45,0.,1.) if chasing else 0.
	spin=move_toward(spin,want,4.*dt)
	var step=spin*dt
	var room=maxf(absf(off)-.105,0.)
	if step*off>0. and absf(step)>room:
		step=signf(off)*room
		spin=0.
	heading=wrapf(heading+step,-PI,PI)
	return dt
