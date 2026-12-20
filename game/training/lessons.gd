extends RefCounted
const TITLES=["Follow the cursor","Catch and hold","Move the X","Choose the distance","Read the draw","Answer manually","Wounds and recovery","Unassisted duel"]
const PARTNERS=[0,5,5,0,6,4,0,2]
const GAPS=[4.2,3.1,2.68,5.45,3.8,3.45,1.93,5.85]
const COUNTS=[4,2,2,4,4,3,2,1]
const DEMO_TICKS=270
var lesson=0
var phase=0
var start_cross=null
var failure=""
var until_tick=0
var done=false
var state_changed=false
var demo=0
var history=[]
var entry=0
var arc_start=0.
var fine_start=0.
var moved=false
var had_bind=false
var amount=0.

func init(id,trial=0,show_demo=true):
	lesson=id
	phase=trial
	done=false
	state_changed=false
	demo=1 if show_demo and id!=7 else 0
	history.clear()
	reset_step()

func reset_step():
	entry=0
	arc_start=0.
	fine_start=0.
	amount=0.
	moved=false
	had_bind=false
	start_cross=null
	failure=""
	until_tick=0

# A retry or takeover may start midway through a recorded action. Only
# actions begun after the new baseline count toward the current task.
func rebase(s,i):
	reset_step()
	entry=s.t
	arc_start=s.p[i].arc
	fine_start=s.p[i].fine_arc
	had_bind=s.bind>0
	if had_bind:
		start_cross=Vector3(s.cross[0],s.cross[1],s.cross[2])

func guide():
	return PARTNERS[lesson] if lesson!=4 or phase==3 else 0

func gap():
	return 3.0 if lesson==4 and phase==3 else GAPS[lesson]

func pace():
	if demo:
		return .52
	if lesson==3 and phase in [1,3]:
		return .4
	if (lesson==4 and phase==3) or lesson==5:
		return .6
	return 1.

func hint(input):
	var a=input.label(6)
	var b=input.label(7)
	var l=input.label(8)
	var fine=input.label(5)
	var retreat=input.label(2)
	var sidestep=input.label(4)
	var tasks=[
		["Hold %s and move the mouse in a slow arc." % fine,"Release %s and flick the mouse left." % fine,"Flick the mouse right.","Flick diagonally up or down with a sideways sweep."],
		["Keep the mouse still. Let the partner approach and hold the X for 2 seconds.","Once the blades cross, hold %s until they separate." % retreat],
		["When the blades cross, tap %s to move the X sideways." % sidestep,"Stop walking. Hold %s and move the mouse a little." % fine],
		["Tap %s and let the arm reach full extension." % a,"Tap %s then %s immediately to pull back early." % [a,b],"Tap %s and let the step finish." % l,"Tap %s then %s before the step finishes." % [l,retreat]],
		["Tap %s then %s before the bar fills." % [b,a],"Tap %s. When the bar fills, tap %s." % [b,a],"Tap %s twice to cancel the draw." % b,"Hold %s and move left, firmly, to turn the incoming attack aside." % fine],
		["Hold %s and move left, firmly, to turn the approach aside." % fine,"Adjust the mouse, then tap %s to answer." % a,"Turn the next approach aside. Hold %s and move left." % fine],
		["Run the still partner through. Aim the point and try %s." % l,"Pull free with %s and keep fighting until the partner bleeds out." % b],
		["Win a continuous duel against the Rival."]]
	return tasks[lesson][mini(phase,COUNTS[lesson]-1)]

func status(s,p,a):
	if done:
		return "All steps complete. Your progress is saved."
	if demo:
		return "Watch first. Press %s to skip and take control." % a.label(10)
	if failure:
		return failure
	if p.down: return "You are down but can still aim and thrust while you get up."
	if s.t<p.lock and p.start<0 and not (lesson==3 and phase in [1,3] and p.act and p.returning<0):
		return "Recovering   ·   %.2f s until ready" % ((p.lock-s.t)/240./pace())
	match lesson:
		0:
			if phase==0: return "Steering   ·   %d%%" % roundi(amount*100)
			return "Ready   ·   Make one short, fast mouse movement."
		1:
			if phase==0: return "Contact   ·   %.2f / 2.00 s" % (s.bind/240.)
			return "Hold %s to retreat." % a.label(2) if had_bind else "Let the partner come to you."
		2:
			if not s.bind: return "Waiting for contact. Press %s to recenter." % a.label(10)
			return "Crossing moved   ·   %d%%" % roundi(amount*100)
		3:
			if phase in [1,3]: return "Slow motion   ·   40% speed   ·   Press the two controls in quick succession."
			return "Ready   ·   Let the move finish before the next step."
		4:
			if phase==3: return "60% speed   ·   Keep the crossing in place as the partner moves."
			if p.start<0: return "Ready   ·   %s starts the draw." % a.label(7)
			if phase==2: return "Tap %s again to cancel." % a.label(7)
			if s.t-p.start>=84: return "Full draw   ·   %.2f s left" % ((216-s.t+p.start)/240.)
			return "Drawing   ·   %d / 350 ms" % roundi((s.t-p.start)/.24)
		5:
			return "60% speed   ·   The partner repeats the same approach."
		6:
			return "The same duel continues after each hit. Watch the vitality bars."
	return "Only death ends the duel."

func demonstration(t,adapter):
	var prev=demo-1
	demo=t+1
	var samples=[
		[[4,5,1.,0.],[25,0,-.19,.16],[53,0,.23,.22],[78,0,.35,-.16],[100,5,0.,0.],[125,0,-.55,0.],[213,0,.56,.25]],
		[],
		[[114,4,1.,0.],[159,4,0.,0.],[191,5,1.,0.],[218,0,.12,.03]],
		[[8,6,1.,0.],[9,6,0.,0.],[99,8,1.,0.],[100,8,0.,0.],[130,2,1.,0.],[144,2,0.,0.]],
		[[6,7,1.,0.],[7,7,0.,0.],[48,6,1.,0.],[49,6,0.,0.],[136,7,1.,0.],[137,7,0.,0.],[230,6,1.,0.],[231,6,0.,0.]],
		[[4,5,1.,0.],[44,0,-.27,0.],[65,5,0.,0.]],
		[[31,8,1.,0.],[32,8,0.,0.]]]
	for item in samples[lesson]:
		if prev<item[0] and t>=item[0]:
			adapter.send(item[1],item[2],item[3])

func feedback(s,text):
	failure=text
	until_tick=s.t+220

func observe(s,old,i):
	if done or demo or not old:
		return
	var p=s.p[i]
	var o=s.p[1-i]
	var prev=old.p[i]
	if s.t>=until_tick:
		failure=""
	if lesson==0:
		history.append(Vector2(p.x,p.y))
		if history.size()>78:
			history.pop_front()
	if not s.bind:
		start_cross=null
	elif start_cross==null:
		had_bind=true
		start_cross=Vector3(s.cross[0],s.cross[1],s.cross[2])
	var displacement=0.
	if start_cross!=null:
		displacement=start_cross.distance_to(Vector3(s.cross[0],s.cross[1],s.cross[2]))
	var launched=p.launch>entry
	var fresh=p.serial!=prev.serial and launched
	if fresh or p.start>prev.start:
		failure=""
	# The partner may still land a hit after first touching the guard.
	# Wait until the outgoing move is over before awarding a catch.
	var still_attacking=o.launch==o.intercepted and o.act!=0 and o.returning<0
	var caught=o.intercepted>entry and not still_attacking and s.finish<0
	var success=false
	# Use events retained at 240 Hz. A displayed frame can contain an entire
	# gesture, including the release, or miss peak extension completely.
	match lesson:
		0:
			if phase==0:
				amount=clampf((p.arc-arc_start)/.20,0.,1.)
				success=amount>=1.
			elif fresh and p.last_move==1:
				success=(phase==1 and p.stroke_x<0) or (phase==2 and p.stroke_x>0) or (phase==3 and absf(p.slope)>.24)
				if not success: feedback(s,"Wrong direction. Let the hand settle and try again.")
			elif p.fine:
				feedback(s,"Release fine steering before flicking.")
			elif prev.fine:
				failure=""
		1:
			if phase==0:
				amount=clampf(s.bind/480.,0.,1.)
				success=s.bind>=480
				if old.bind and not s.bind: feedback(s,"Contact broke. Reset or wait for the partner to return.")
				if s.bind: failure=""
			else:
				var retreat=p.vel[0]*sin(p.face)-p.vel[2]*cos(p.face)
				moved=moved or retreat<-.08
				success=had_bind and moved and not s.bind
		2:
			var speed=Vector2(p.vel[0],p.vel[2]).length()
			var lateral=absf(p.vel[0]*cos(p.face)+p.vel[2]*sin(p.face))
			if not s.bind:
				moved=false
				fine_start=p.fine_arc
			elif phase==0:
				moved=moved or lateral>.08
			elif speed<.16:
				moved=moved or p.fine_arc-fine_start>.008
			else:
				fine_start=p.fine_arc
			amount=clampf(displacement/.012,0.,1.) if moved else 0.
			success=s.bind>0 and amount>=1.
		3:
			# A retained peak and return event work across changes to the
			# attack clock, even if the move ends inside one displayed frame.
			if phase==0: success=launched and p.last_move==2 and p.peak>=.30
			if phase==1: success=launched and p.last_move==2 and p.released>=p.launch and p.peak<.30
			if phase==2: success=launched and p.last_move==3 and (p.returning>=p.launch or p.act==0) and p.check<p.launch
			if phase==3: success=launched and p.last_move==3 and p.check>=p.launch
			if not success and launched and p.act==0 and prev.act:
				feedback(s,"Let the arm settle and try the step again.")
		4:
			if phase==0: success=p.early>entry
			if phase==1: success=p.full>entry and p.peak>.1
			if phase==2: success=p.feint>entry
			if phase==3: success=caught and o.last_move==4
			if phase==0 and p.full>entry and fresh: feedback(s,"Too late. Press the second control sooner.")
			if phase==1 and p.early>entry and fresh: feedback(s,"Too early. Wait for the bar to fill.")
			if p.start<0 and prev.reserve and p.act==0 and p.feint<=entry:
				feedback(s,"The draw expired. Start a fresh draw.")
			if phase<2 and p.start>=0: amount=clampf((s.t-p.start)/84.,0.,1.)
		5:
			if phase!=1: success=caught
			else: success=launched and (p.peak>.04 or p.last_move==1) and (p.arc-arc_start>.012 or p.last_move==1)
		6:
			if phase==0:
				for m in s.marks:
					if m.t>entry and m.who==i:
						success=true
						break
			else:
				success=s.finish>=0 and s.winner==i
		7:
			success=s.finish>=0 and s.winner==i
	if p.deny>prev.deny:
		feedback(s,"Still recovering or short of stamina. Release and try again.")
	if s.finish>=0 and not success and s.winner!=i:
		feedback(s,"Trial ended. Reset this step to try again.")
	if success:
		phase+=1
		rebase(s,i)
		state_changed=true
		done=phase>=COUNTS[lesson]
