extends RefCounted
const TITLES=["Follow the cursor","Catch and hold","Move the X","Choose the distance","Read the draw","Answer manually","Win the match","Unassisted match"]
const PARTNERS=[0,5,5,0,6,4,1,2]
const GAPS=[4.2,3.1,2.68,5.45,3.8,3.45,5.85,5.85]
const COUNTS=[4,2,2,4,4,3,2,1]
var lesson=0
var phase=0
var last=0
var meters=0.
var bind_steps=0
var start_cross=null
var failure=""
var done=false
var state_changed=false
var demo=0
var history=[]
var entry=0
var fired=false

func init(id,trial=0,show_demo=true):
	lesson=id
	phase=trial
	last=0
	meters=0.
	bind_steps=0
	start_cross=null
	failure=""
	done=false
	state_changed=false
	demo=1 if show_demo and id!=7 else 0
	history.clear()
	entry=0
	fired=false

func guide():
	return PARTNERS[lesson] if lesson!=4 or phase==3 else 0

func gap():
	return 3.0 if lesson==4 and phase==3 else GAPS[lesson]

func hint(input):
	var a=input.label(6)
	var b=input.label(7)
	var l=input.label(8)
	var fine=input.label(5)
	var retreat=input.label(2)
	var sidestep=input.label(4)
	var tasks=[
		["Trace a slow arc. Keep speed below 3.4, then stop.","Flick left without holding %s." % fine,"After recovery, flick right.","Draw a quick diagonal with a clear horizontal stroke."],
		["Approach until the blades touch. Let the crossing move for two seconds.","Use %s to withdraw until the blades separate." % retreat],
		["Use %s to shift the crossing point without steering." % sidestep,"Hold %s and steer gently without moving your feet." % fine],
		["Use %s for a quick thrust. Let the arm return." % a,"Use %s, then %s before full reach." % [a,b],"Use %s and allow the step to finish." % l,"Use %s then tap %s before the foot lands." % [l,retreat]],
		["Use %s then %s in under 350 ms." % [b,a],"Use %s and wait 350–899 ms before %s." % [b,a],"Press %s twice deliberately. The 15 spent stays spent." % b,"Watch the other hand draw. Intercept the committed attempt."],
		["Intercept the repeated approach.","Steer to a new line and make your own return.","Catch the partner's next movement."],
		["Score first blood. One nonfatal hit wins this trial.","You trail 1–2. Win by death before your rival scores."],
		["Win a first-to-three match without guidance."]]
	return tasks[lesson][mini(phase,COUNTS[lesson]-1)]

func demonstration(t,adapter):
	var prev=demo-1
	demo=t+1
	var samples=[
		[[4,5,1.,0.],[18,0,.34,.14],[48,5,0.,0.],[72,0,-.55,0.],[158,0,.56,.25]],
		[[4,1,1.,0.],[80,1,0.,0.],[120,5,1.,0.],[144,0,.045,.14]],
		[[4,4,1.,0.],[64,4,0.,0.],[79,5,1.,0.],[114,0,.12,.03]],
		[[8,6,1.,0.],[9,6,0.,0.],[90,8,1.,0.],[91,8,0.,0.],[118,2,1.,0.],[128,2,0.,0.]],
		[[6,7,1.,0.],[7,7,0.,0.],[110,6,1.,0.],[111,6,0.,0.]],
		[[4,1,1.,0.],[104,1,0.,0.],[184,0,.23,-.1]],
		[[2,1,1.,0.],[91,1,0.,0.],[141,6,1.,0.]]]
	for item in samples[lesson]:
		if prev<item[0] and t>=item[0]:
			adapter.send(item[1],item[2],item[3])

func observe(s,old,i):
	if done or demo or not old:
		return
	var p=s.p[i]
	var o=s.p[1-i]
	var prev=old.p[i]
	var travel=Vector2(p.x-prev.x,p.y-prev.y)
	history.append(Vector2(p.x,p.y))
	if history.size()>78:
		history.pop_front()
	if p.serial!=prev.serial:
		last=s.t
		fired=true
	if not s.bind:
		start_cross=null
	elif start_cross==null:
		start_cross=Vector3(s.cross[0],s.cross[1],s.cross[2])
	var displacement=0.
	if start_cross!=null:
		displacement=start_cross.distance_to(Vector3(s.cross[0],s.cross[1],s.cross[2]))
	var success=false
	match lesson:
		0:
			if phase==0:
				if p.speed<3.4 and p.act==0:
					meters+=travel.length()
				success=meters>.24
			elif p.act==1 and s.t==last:
				success=(phase==1 and travel.x<0) or (phase==2 and travel.x>0) or (phase==3 and absf(p.slope)>.24)
				failure="Wrong direction. Let the hand settle, then try again."
			elif p.fine and phase>0:
				failure="Fine steering suppresses swipes. Release it."
		1:
			if phase==0:
				bind_steps=maxi(bind_steps,s.bind)
				success=s.bind>=480 and displacement>.012
				if old.bind and not s.bind:
					failure="Separated at %.2f s. Relax your mouse and hold contact." % (old.bind/240.)
			else:
				success=old.bind>0 and not s.bind and absf(p.vel[2])>.1
		2:
			var moving=Vector3(p.vel[0],0,p.vel[2]).length()>.08
			success=s.bind>8 and displacement>.012 and p.press<.05 and ((phase==0 and moving and travel.length()<.001) or (phase==1 and not moving and p.fine and travel.length()>.0001))
			if p.press>.05:
				failure="Pressure is spending stamina. Ease off."
		3:
			if phase==0: success=p.act==2 and p.ext>.295
			if phase==1: success=p.act==2 and p.retract>entry and p.retract-p.launch<30 and prev.ext>.005
			if phase==2: success=p.act==3 and s.t-p.launch>=56 and p.check<p.launch and p.launch>entry
			if phase==3: success=p.check>entry and p.act==3 and s.t-p.launch>56
			if not success and p.act==0 and prev.act:
				failure="The step or return ended outside the trial. Try again from rest."
		4:
			if phase==0: success=p.act==2 and prev.reserve==20 and p.launch>=entry and p.st<=75.01
			if phase==1: success=p.act==4 and p.ext>.1
			if phase==2: success=p.feint>entry and prev.draw>.04
			if phase==3: success=o.act==4 and o.stop and o.block>=o.launch and s.bind>0
			if p.start<0 and prev.reserve and p.act==0:
				failure="Reservation returned. The initial 15 stays spent."
		5:
			if phase!=1: success=o.act!=0 and o.stop and o.launch>entry and o.block>=o.launch
			else: success=p.launch>entry and (p.ext>.04 or (p.act==1 and p.speed>3.4)) and absf(p.x)>.045
		6,7:
			success=s.finish>=0 and s.winner==i and (lesson==7 or (phase==0 and s.reason==3) or (phase==1 and s.reason==4))
			if s.finish>=0 and not success:
				failure="The match ended before the objective. Retry this trial."
	if p.deny>0 and s.t-p.deny<71:
		failure="Still recovering or short of stamina. Use a fresh input."
	if success:
		entry=s.t
		phase+=1
		failure=""
		start_cross=null
		state_changed=true
		done=phase>=COUNTS[lesson]
