extends RefCounted
# The deliberate control scheme, a preview. Moving the mouse or a finger on the
# trackpad only aims. Holding the strike key and letting go thrusts at the
# target. Letting go with Shift held makes a strong cut through the target
# instead: the sword is drawn back and carried out to its own side, then
# falls across the target and on past it. Aimed low, it is a level cut across
# the belly. A drag never plans a cut; that proved
# unreliable, because the same drag also aims. It only sends ordinary
# commands, so the simulation, the opponent and replays know nothing about it.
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
# A trackpad reports whole pixels, and a resting finger trembles by one or two.
const TREMOR=.0048   # Movement the aim ignores, about a pixel and a half.
const STEADY=3.2     # Smoothing of a slow finger, in hertz. Lower is calmer.
const QUICK=16.      # How much faster it follows as the finger speeds up.
const HOME=Vector2(.10,-.12)
var finger=HOME      # Where the raw movement adds up to.
var held=HOME        # The same without the tremor.
var halfway=HOME
var aim=HOME         # What is drawn and what the sword follows.
var drag=Vector2.ZERO
var drawn=Vector2.ZERO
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
var clinch=false      # Driving a blade home, or fighting one off.
var gripping=false
var grip_sent=false
var strong=false      # The planned cut is a strong one, out of a drawn-back sword.
var hewn=Vector2.ZERO # Its stroke: from out on the sword's side, falling across the target.
var drawn_at=-1       # Tick the sword was drawn back for it.
const READY=86        # Ticks a drawn-back sword takes to be ready, and a little.
const LAPSE=200       # Ticks after which a drawn-back sword is let go again.
const LOW=-.35        # Aimed below this, a strong cut goes level across the belly.

# Called when the command stream is cleared, such as after a pause.
func reset():
	drag=Vector2.ZERO
	drawn=Vector2.ZERO
	holding=false
	waiting=-1
	swung=-1
	steady=false
	gripping=false
	grip_sent=false
	strong=false
	drawn_at=-1

func observe(p,t):
	hand=Vector2(p.x,p.y)
	if t<tick:
		# A new duel or a rewind. A pause or a new camera keeps the target.
		look(hand if t>0 else HOME)
		swung=-1
	tick=int(t)
	ready_at=int(p.lock)
	stamina=p.st-p.reserve
	able=p.ready_hand and not p.limp
	acting=p.act!=0
	caught=p.pulling
	# Without the sword the key reaches for it.
	clinch=p.offer>0 or p.driven>0 or p.brace>0. or not p.attached

# Aim at once, without easing.
func look(at):
	finger=at
	held=at
	halfway=at
	aim=at

# One tick of smoothing. Two gentle stages in a row, so that neither the
# position nor the speed of the aim jumps when the finger moves by a pixel.
func settle():
	var away=finger-held
	if away.length()>TREMOR:
		held+=away-away.limit_length(TREMOR)
	var rate=STEADY+QUICK*(held-aim).length()*8.
	var k=1.-exp(-TAU*rate/240.)
	halfway+=(held-halfway)*k
	aim+=(halfway-aim)*k
	drawn+=(drag-drawn)*(1.-exp(-TAU*9./240.))

func stroke():
	if drag.length()<MINIMUM:
		return Vector2.ZERO
	if strong:
		return hewn
	var s=(drawn if drawn.length()>.01 else drag).normalized()*clampf(drawn.length()*DRAG,SHORTEST,LONGEST)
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
	return stamina<(30. if strong else 8. if stroke()!=Vector2.ZERO else 10.)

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
	return at.distance_to(ends()[0])<.06 and drawn.distance_to(drag)<.02

func move(d):
	# A drag while holding aims like any other movement; it never plans a
	# cut. Shift on release does that.
	finger=(finger+d*GAIN).clamp(Vector2(-.95,-.9),Vector2(.95,.9))

func press():
	if clinch:
		gripping=true
		return
	if waiting>=0:
		return
	holding=true
	# Freeze what is on the screen, not where the finger got to.
	look(aim)
	drag=Vector2.ZERO
	drawn=Vector2.ZERO

func cancel():
	var was=holding or waiting>=0
	holding=false
	waiting=-1
	drag=Vector2.ZERO
	strong=false
	drawn_at=-1
	return was

func release(strong=false):
	gripping=false
	if not holding:
		return
	holding=false
	self.strong=strong
	drawn_at=-1
	if strong:
		# From well out on the sword's side and a little above, falling across
		# the target and on past it, so the blade gathers speed first.
		var side=1. if hand.x>=aim.x else -1.
		hewn=Vector2(-side,-.5).normalized()*1.7
		if aim.y<LOW:
			# Aimed low, it runs level and a little downward, from the left
			# across to the right, through the belly and out. Falling, it
			# lands on the chest; from the right, his own arm is in the way.
			hewn=Vector2(1.,-.1).normalized()*1.7
		drag=hewn/DRAG
		drawn=drag
	# Too early is simply too early. A release just short of ready waits.
	if remaining()>EARLY or not able or tired():
		drag=Vector2.ZERO
		drawn=Vector2.ZERO
		return
	waiting=tick

# Commands for the next few ticks: [offset, key, x, y].
func commands(n):
	var out=[]
	if not steady:
		out.append([0,5,1.,0.])
		steady=true
		grip_sent=false
	# In a clinch the same key closes both hands, or seizes the blade.
	if gripping!=grip_sent:
		out.append([0,6,1. if gripping else 0.,0.])
		grip_sent=gripping
	var h=hand
	if waiting>=0 and tick-waiting>300:
		waiting=-1
		drag=Vector2.ZERO
		strong=false
	for i in n:
		settle()
		var now=tick+i+1
		if waiting>=0 and strong:
			# Draw the sword back as soon as it may, then cut once it is ready.
			if drawn_at<0 and now>=ready_at and not acting:
				out.append([i,7,1.,0.])
				out.append([i,7,0.,0.])
				drawn_at=now
			elif drawn_at>=0 and now-drawn_at>LAPSE:
				waiting=-1
				drag=Vector2.ZERO
				strong=false
				drawn_at=-1
		var cue=waiting>=0 and now>=ready_at and not acting and (stroke()==Vector2.ZERO or cocked(h))
		if strong:
			cue=waiting>=0 and drawn_at>=0 and now-drawn_at>=READY and cocked(h)
		if cue:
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
			strong=false
			drawn_at=-1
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
