extends RefCounted
# The deliberate control scheme, a preview. Moving the mouse or a finger on the
# trackpad only aims. Hold the strike key to plan: the target freezes, a drag
# draws a cut through it and the sword winds up. Releasing makes that one cut.
# Releasing without a drag thrusts. It only sends ordinary commands, so the
# simulation, the opponent and replays know nothing about it.
const GAIN=.80       # Aim per unit of ordinary mouse movement.
const DRAG=1.7       # A short drag on a small trackpad is a full stroke.
const MINIMUM=.10    # Drag before a cut replaces the thrust.
const SHORTEST=.45
const LONGEST=1.15
const FOLLOW=2.6     # Fastest change of aim, per second.
const WINDUP=1.9
const SETTLE=1.2
const EARLY=60       # Ticks before recovery ends in which a release waits.
const FINE=.4        # Gain of fine steering in the simulation.
var aim=Vector2(.10,-.12)
var drag=Vector2.ZERO
var holding=false
var waiting=-1
var swung=-1         # Tick of the last cut, while its follow-through lasts.
var finish=Vector2.ZERO
var planned=Vector2.ZERO
var steady=false
var hand=Vector2.ZERO
var tick=0
var ready_at=0
var stamina=100.
var able=true
var acting=false
var caught=false

# Called when the command stream is cleared, such as after a pause.
func reset():
	drag=Vector2.ZERO
	holding=false
	waiting=-1
	swung=-1
	steady=false

func observe(p,t):
	hand=Vector2(p.x,p.y)
	if t<tick:
		# A new duel or a rewind. A pause or a new camera keeps the target.
		aim=hand if t>0 else Vector2(.10,-.12)
		swung=-1
	tick=int(t)
	ready_at=int(p.lock)
	stamina=p.st-p.reserve
	able=p.ready_hand and not p.limp
	acting=p.act!=0
	caught=p.pulling

func stroke():
	if drag.length()<MINIMUM:
		return Vector2.ZERO
	var s=drag.normalized()*clampf(drag.length()*DRAG,SHORTEST,LONGEST)
	# The game needs a little sideways motion in every cut.
	if absf(s.x)<.12:
		s.x=.12 if s.x>=0. else -.12
	return s

func ends():
	var s=stroke()
	var edge=Vector2.ONE
	return [(aim-s*.5).clamp(-edge,edge),(aim+s*.5).clamp(-edge,edge)]

func remaining():
	return maxi(0,ready_at-tick)

func tired():
	return stamina<(8. if stroke()!=Vector2.ZERO else 10.)

func wound():
	# How much of the wind-up the hand has made, from 0 to 1.
	var s=stroke()
	if s==Vector2.ZERO:
		return 0.
	var e=ends()
	var whole=(e[1]-e[0]).length()
	return clampf((e[1]-hand).dot(s.normalized())/maxf(.01,whole),0.,1.)

# A hurried cut still draws back first. This is what sets the rhythm.
func cocked(at):
	return at.distance_to(ends()[0])<.06

func move(d):
	if holding:
		drag+=d
		drag=drag.limit_length(LONGEST/DRAG)
	else:
		aim=(aim+d*GAIN).clamp(Vector2(-.95,-.9),Vector2(.95,.9))

func press():
	if waiting>=0:
		return
	holding=true
	drag=Vector2.ZERO

func cancel():
	var was=holding or waiting>=0
	holding=false
	waiting=-1
	drag=Vector2.ZERO
	return was

func release():
	if not holding:
		return
	holding=false
	# Too early is simply too early. A release just short of ready waits.
	if remaining()>EARLY or not able or tired():
		drag=Vector2.ZERO
		return
	waiting=tick

# Commands for the next few ticks: [offset, key, x, y].
func commands(n):
	var out=[]
	if not steady:
		out.append([0,5,1.,0.])
		steady=true
	var h=hand
	if waiting>=0 and tick-waiting>300:
		waiting=-1
		drag=Vector2.ZERO
	for i in n:
		if waiting>=0 and tick+i+1>=ready_at and not acting and (stroke()==Vector2.ZERO or cocked(h)):
			waiting=-1
			if stroke()==Vector2.ZERO:
				out.append([i,6,1.,0.])
				out.append([i,6,0.,0.])
			else:
				planned=stroke()
				finish=ends()[1]
				# One movement large enough to be read as a single flick.
				var d=finish-h
				if absf(d.x)<.10 or d.x*planned.x<0.:
					d.x=.10*signf(planned.x)
				out.append([i,5,0.,0.])
				out.append([i,0,d.x,d.y])
				out.append([i,5,1.,0.])
				h+=d
				swung=tick+i+1
			drag=Vector2.ZERO
			continue
		var want=aim
		var pace=FOLLOW
		if swung>=0:
			if tick+i-swung<84:
				want=finish
			elif (holding or waiting>=0) and stroke()!=Vector2.ZERO:
				swung=-1
				want=ends()[0]
				pace=WINDUP
			else:
				# Come back to the target on its own, ready for the next cut.
				pace=SETTLE
				if h.distance_to(aim)<.02:
					swung=-1
		elif (holding or waiting>=0) and stroke()!=Vector2.ZERO:
			want=ends()[0]
			pace=WINDUP
		var gap=want-h
		var step=gap.limit_length(minf(pace/240.,gap.length()*.22))
		if step.length()>.00002:
			out.append([i,0,step.x/FINE,step.y/FINE])
			h+=step
	return out
