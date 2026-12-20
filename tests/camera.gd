extends SceneTree
# The cameras over the shoulder and through the eyes keep their own heading.
# Turning, cutting and leaning leave the screen still; only the other man's
# movement turns it, slowly. The fighters are driven with the plain commands
# a recording holds, so the checks do not depend on any control scheme.
var app
var count=0
var failed=0
var seq=1000000
# A view that holds still may still differ in the last bits of its 32-bit
# transform, about 1e-7 rad. Anything below this is no movement at all.
const STILL=1e-6
# The worst of each measure since watch() was called.
var yaw0=0.
var eye0=Vector3.ZERO
var carrier0=Vector3.ZERO
var face0=0.
var turned=Vector2.ZERO
var swung=0.
var drift=0.
var fastest=0.
var last_yaw=0.
var last_t=0

func _initialize():
	call_deferred("begin")

func check(value,message):
	count+=1
	if not value:
		failed+=1
	print("PASS " if value else "FAIL ",message)

func me():
	return app.state.p[app.slot]

func him():
	return app.state.p[1-app.slot]

# Advance the duel by n ticks with these commands, each [key,x,y] for the
# player or [key,x,y,slot], and draw it as a frame of play would.
func step(n,cmds=[]):
	var msg="A %d %d" % [n,cmds.size()]
	for c in cmds:
		seq+=1
		msg+=" 0 %d %d %d %.9f %.9f 0" % [c[3] if c.size()>3 else app.slot,seq,c[0],c[1],c[2]]
	app.state=app.send(msg)
	app.show_world()
	sample()

func wait(n):
	for i in n/2:
		step(2)

func fresh(gap,cam,partner=0):
	app.cam=cam
	app.distance=gap
	app.partner=partner
	app.weapon=0
	app.rival=0
	app.game_seed=4711
	app.start("practice",0,false,true)
	wait(120)
	watch()

func look():
	var ahead=-app.stage.camera.global_basis.z
	return atan2(ahead.x,-ahead.z)

func eye():
	return app.stage.camera.global_position

# What carries the eye: the head through the eyes, the feet over the
# shoulder. Turning in place moves both, since the feet shuffle round and
# the head swings about the spine; the camera itself must add nothing.
func carrier():
	return app.stage.geom.vec(me().rig[14] if app.cam in [4,5] else me().pos)

# Where his chest is, as a yaw from where the player stands.
func bearing():
	var a=app.stage.geom.vec(me().pos)
	var c=app.stage.geom.vec(him().rig[1])
	return atan2(c.x-a.x,-(c.z-a.z))

# How far the kept heading is from him, in degrees.
func off():
	return absf(rad_to_deg(wrapf(bearing()-app.stage.heading,-PI,PI)))

func watch():
	yaw0=look()
	eye0=eye()
	carrier0=carrier()
	face0=float(me().face)
	turned=Vector2.ZERO
	swung=0.
	drift=0.
	fastest=0.
	last_yaw=yaw0
	last_t=int(app.state.t)

func sample():
	var y=look()
	var t=int(app.state.t)
	# Once a bout is decided every camera gives way to the side view.
	if app.state.finish>=0:
		last_yaw=y
		last_t=t
		return
	swung=maxf(swung,absf(wrapf(y-yaw0,-PI,PI)))
	drift=maxf(drift,((eye()-eye0)-(carrier()-carrier0)).length())
	var d=wrapf(float(me().face)-face0,-PI,PI)
	turned=Vector2(maxf(turned.x,d),minf(turned.y,d))
	if t>last_t:
		fastest=maxf(fastest,absf(wrapf(y-last_yaw,-PI,PI))/((t-last_t)/240.))
	last_yaw=y
	last_t=t

# Bring the aim toward x at 1.5 aim/s, below any flick, until done says so.
func aim_to(x,done,limit=900):
	for i in limit:
		if done.call():
			return true
		var dx=clampf(x-float(me().x),-.0125,.0125)
		step(2,[[0,dx,0.]] if absf(dx)>1e-6 else [])
	return done.call()

func settle_aim(x):
	for i in 400:
		var dx=clampf(x-float(me().x),-.0125,.0125)
		if absf(dx)<1e-6:
			return
		step(2,[[0,dx,0.]])

func facing():
	return wrapf(float(me().face)-face0,-PI,PI)

func begin():
	app=load("res://main.tscn").instantiate()
	# Before it enters the tree, so a player's saved preferences stay out of it.
	app.test=self
	root.add_child(app)
	app.set_process(false)
	app.sounds.muted=true
	for slot in 2:
		app.slot=slot
		for cam in [4,5,0]:
			turning(slot,cam)
		cutting(slot)
		leaning(slot)
		shaking(slot)
		circling(slot)
		racing(slot)
	seeking()
	print("Checks ",count," failed ",failed)
	quit(int(failed>0))

# Turn the body a quarter round each way with him standing still, out of
# reach so nothing touches. The eye is measured against what carries it.
func turning(slot,cam):
	fresh(3.,cam)
	aim_to(.95,func(): return facing()>=PI/2)
	settle_aim(0.)
	wait(240)
	aim_to(-.95,func(): return facing()<=-PI/2)
	settle_aim(0.)
	wait(240)
	var what="head" if cam in [4,5] else "feet"
	check(turned.x>=deg_to_rad(85.) and turned.y<=deg_to_rad(-85.) and rad_to_deg(swung)<1. and drift<.02,"slot %d, cam %d, the body turns %+.0f and %+.0f degrees, the view turns %.4f degrees and the eye moves %.1f cm beyond the %s" % [slot,cam,rad_to_deg(turned.x),rad_to_deg(turned.y),rad_to_deg(swung),drift*100,what])

# Flick cuts, the second to the edge of the aim, which turns the body after
# it. Out of reach, so he does not move.
func cutting(slot):
	for cam in [4,0]:
		fresh(3.,cam)
		var before=int(me().serial)
		step(1,[[0,.17,0.]])
		step(1,[[0,.17,0.]])
		step(1,[[0,.16,0.]])
		wait(300)
		step(1,[[0,-.47,0.]])
		step(1,[[0,-.47,0.]])
		step(1,[[0,-.46,0.]])
		wait(160)
		settle_aim(0.)
		wait(240)
		var cuts=int(me().serial)-before
		check(cuts>=2 and swung<STILL,"slot %d, cam %d, %d cuts turn the body %+.0f degrees and the view %.5f degrees" % [slot,cam,cuts,rad_to_deg(turned.y if absf(turned.y)>absf(turned.x) else turned.x),rad_to_deg(swung)])

# Q and E lean the body over; the view does not turn, and the eye goes with
# the head, a little behind it while it moves.
func leaning(slot):
	fresh(3.,4)
	var reach=0.
	for k in [11,12]:
		for phase in [1.,0.]:
			for i in 60:
				step(2,[[k,phase,0.]] if i==0 else [])
				reach=maxf(reach,(carrier()-carrier0).length())
	wait(240)
	var rest=((eye()-eye0)-(carrier()-carrier0)).length()
	check(swung<STILL and reach>.08 and drift<=.06 and rest<.002,"slot %d, leaning moves the head %.0f cm and turns the view %.5f degrees; the eye trails the head by at most %.1f cm and comes back to it within %.1f mm" % [slot,reach*100,rad_to_deg(swung),drift*100,rest*1000])

# A head shaking at 20 Hz, as in a stumble, moves the eye less than a third
# as much. A head that moves and stays is followed at once.
func shaking(slot):
	fresh(3.,4)
	var s=app.state.duplicate(true)
	var at=app.stage.geom.vec(s.p[slot].rig[14])
	var t=int(s.t)
	var heads=[]
	var eyes=[]
	# Hold the head still first, to know where the eye sits from it.
	for i in 24:
		t+=2
		s.t=t
		s.p[slot].rig[14]=[at.x,at.y,at.z]
		app.stage.view(s,4,slot)
	var offset=eye()-at
	for i in 120:
		t+=2
		var h=at+Vector3(.015*sin(TAU*20.*t/240.),.01*cos(TAU*20.*t/240.),0)
		s.t=t
		s.p[slot].rig[14]=[h.x,h.y,h.z]
		app.stage.view(s,4,slot)
		if i>=30:
			heads.append(h)
			eyes.append(eye())
	var spread=func(path):
		var lo=path[0]
		var hi=path[0]
		for v in path:
			lo=lo.min(v)
			hi=hi.max(v)
		return (hi-lo).length()
	var ratio=spread.call(eyes)/spread.call(heads)
	var moved=at+Vector3(.12,-.05,.04)
	for i in 24:
		t+=2
		s.t=t
		s.p[slot].rig[14]=[moved.x,moved.y,moved.z]
		app.stage.view(s,4,slot)
	var follow=(eye()-moved-offset).length()
	check(ratio<.35 and follow<.001,"slot %d, a head shaking at 20 Hz moves the eye %.0f%% as much; a head that moves 13 cm and stays is followed to %.2f mm in 0.2 s" % [slot,ratio*100,follow*1000])

# He sidesteps across in front of the player and back. The view holds while
# he stays in the middle, then follows no faster than 1 rad/s, and comes to
# rest a few degrees short of him once he stops.
func circling(slot):
	fresh(2.,4)
	var other=1-slot
	var rests=[]
	var held=true
	for leg in [[3,480],[4,960],[3,480]]:
		var start=look()
		var inside=true
		step(2,[[leg[0],1.,0.,other]])
		for i in leg[1]/2-1:
			step(2)
			inside=inside and off()<=19.5
			if inside:
				held=held and absf(wrapf(look()-start,-PI,PI))<STILL
		step(2,[[leg[0],0.,0.,other]])
		wait(600)
		rests.append(off())
	check(fastest<=1.0001 and rad_to_deg(swung)>25. and held,"slot %d, he sidesteps across at 2 m; the view holds while he is within 20 degrees of its middle, then turns as far as %.0f degrees, never faster than %.3f rad/s" % [slot,rad_to_deg(swung),fastest])
	check(rests.max()<=8.5 and rests.min()>=4.,"slot %d, each time he stops the view rests %s degrees short of him" % [slot,", ".join(rests.map(func(x): return "%.1f" % x))])
	# A sparring partner who moves on his own, while the player steps aside.
	fresh(1.8,4,2)
	step(2,[[3,1.,0.]])
	wait(480)
	step(2,[[3,0.,0.]])
	step(2,[[4,1.,0.]])
	wait(480)
	step(2,[[4,0.,0.]])
	wait(240)
	check(fastest<=1.0001,"slot %d, against the Rival for 5 s the view turns as far as %.0f degrees, never faster than %.3f rad/s" % [slot,rad_to_deg(swung),fastest])

# Far faster than anyone can move: he is carried round the player at
# 3 rad/s. The view still turns at no more than 1 rad/s.
func racing(slot):
	fresh(1.6,4)
	var s=app.state.duplicate(true)
	var a=app.stage.geom.vec(me().pos)
	var chest=app.stage.geom.vec(him().rig[1])
	var pos=app.stage.geom.vec(him().pos)
	var t=int(s.t)
	app.state=s
	for i in 360:
		t+=2
		var c=a+(chest-a).rotated(Vector3.UP,-3.*i*2./240.)
		var p=c-chest+pos
		s.t=t
		s.p[1-slot].rig[1]=[c.x,c.y,c.z]
		s.p[1-slot].pos=[p.x,p.y,p.z]
		app.stage.view(s,4,slot)
		sample()
	check(fastest<=1.0001 and fastest>.95,"slot %d, carried round at 3 rad/s, the view turns at most %.3f rad/s" % [slot,fastest])

# Seeking, stepping back in time, restarting and changing camera all show
# the view straight at him at once, with no sweep across the courtyard.
func seeking():
	app.slot=0
	fresh(2.,4)
	var early=int(app.state.t)
	step(2,[[3,1.,0.,1]])
	wait(480)
	step(2,[[3,0.,0.,1]])
	wait(600)
	var late=int(app.state.t)
	var resting=off()
	app.cam=0
	app.show_world()
	var shoulder=off()
	app.cam=4
	app.show_world()
	check(resting>4. and shoulder<.5 and off()<.5,"changing camera at rest %.1f degrees from him starts each straight at him, %.1f and %.1f degrees" % [resting,shoulder,off()])
	app.seek(early)
	var at_early=off()
	var from=look()
	app.seek(late)
	var jumped=absf(rad_to_deg(wrapf(look()-from,-PI,PI)))
	var at_late=off()
	app.seek(late-100)
	var back=off()
	check(jumped>20. and at_early<.5 and at_late<.5 and back<.5,"seeking back, forward and back again turns the view %.0f degrees at once, ending %.1f, %.1f and %.1f degrees from him" % [jumped,at_early,at_late,back])
	# A view left 29 degrees off him by a frame earlier: one frame forward
	# turns it toward him at no more than 1 rad/s, rather than at once.
	app.stage.heading+=.5
	app.show_world()
	var before=look()
	app.seek(late-96)
	var small=absf(wrapf(look()-before,-PI,PI))/(4./240.)
	check(small>0. and small<=1.0001 and off()>25.,"a seek of one frame forward eases, at %.2f rad/s, still %.0f degrees from him" % [small,off()])
	# Back from the review, which has its own camera, a stale heading is
	# dropped.
	app.seek(late)
	app.stage.heading+=.5
	app.open_review()
	app.seek(early)
	app.back()
	check(app.page=="live" and off()<.5,"back from the review the view is %.1f degrees from him" % off())
	app.stage.heading+=.5
	app.start("practice",0,false,true)
	check(int(app.state.t)==0 and off()<.5,"a restart looks straight at him, %.1f degrees" % off())
