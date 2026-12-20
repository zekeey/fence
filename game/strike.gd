extends RefCounted
# Two control schemes for a mouse or a trackpad. Both only send ordinary
# commands, so the simulation, the opponent and replays know nothing about
# them.
#
# Deliberate, a preview. Moving the mouse or a finger on the trackpad only
# aims. Holding the strike key and letting go thrusts at the target. Letting
# go with Shift held makes a strong cut through the target instead: the sword
# is drawn back and carried out to its own side, then falls across the target
# and on past it. Aimed low, it is a level cut across the belly. A drag never
# plans a cut; that proved unreliable, because the same drag also aims.
#
# The point in your hand (`point`). The marker is the sword's point. Moved
# slowly it places the point, which is a guard, a parry or a bind; moved fast
# it swings it, in any direction and over any length, and physics alone says
# what that does. The strike key thrusts at once. The point is kept as a
# bearing in the world and a height, not as an aim on the body, so turning
# never moves it. Carried past the sword's reach, it brings the feet round
# under it, and that is the only way to turn.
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

# The point in your hand. Its finger, held, halfway and aim are a world bearing
# divided by SPAN, and the aim's own height, so that distances are in about
# the same units as the body's aim and the smoothing above keeps its meaning.
var point=false
const SPAN=.85        # Radians the point turns per unit of aim, near the middle.
const SLOW=1.5        # Aim per second below which a finger is smoothed. Faster passes straight through.
const TURN_FROM=.8    # Aim beyond which the feet come round (profile turn_from).
const REFUSED=84      # Ticks a refused thrust greys the marker.
var face=0.           # Where the hips face, as last seen.
var spin=0.           # How fast they turn, per tick.
var seen=-1           # Tick of that sight.
var extension=0.
var drawn_back=0.
var grip=1.
var length=1.13       # Hand to point.
var trim=0.           # What the sums below miss, measured on the sword's own pose.
var before=HOME       # The finger where the last batch of ticks left it.
var speed=0.          # How fast the finger moves, in aim per second.
var tap=false
var pressed=-1        # Tick a thrust was asked for, until the answer is seen.
var refused=-100000   # Tick the last one was refused.
var why=""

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
	tap=false
	pressed=-1

# Switch between the deliberate scheme and the point in your hand. The two
# keep the aim differently, so start again from where the sword is.
func use(on):
	if on==point:
		return
	point=on
	reset()
	look(hand)

func observe(p,t):
	hand=Vector2(p.x,p.y)
	sight(p,t)
	if t<tick:
		# A new duel or a rewind. A pause or a new camera keeps the target.
		look(hand if t>0 else HOME)
		swung=-1
		pressed=-1
		refused=-100000
	tick=int(t)
	ready_at=int(p.lock)
	stamina=p.st-p.reserve
	able=p.ready_hand and not p.limp
	acting=p.act!=0
	caught=p.pulling
	# Without the sword the key reaches for it.
	clinch=p.offer>0 or p.driven>0 or p.brace>0. or not p.attached

# Aim at once, without easing. The aim is given on the body, as the
# simulation has it.
func look(at):
	if point:
		at=Vector2((face+bearing(at.x,at.y))/SPAN,at.y)
	finger=at
	held=at
	halfway=at
	aim=at
	before=at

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
	if point:
		var at=marker()
		return [at,at]
	var s=stroke()
	var edge=Vector2.ONE
	return [(aim-s*.5).clamp(-edge,edge),(aim+s*.5).clamp(-edge,edge)]

# The aim the marker shows, on the body as the simulation has it.
func marker():
	return target(face) if point else aim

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
	if point:
		# The point goes as far as the sword reaches, so the marker is always
		# where the point can be. Pushed on against that, it carries the
		# feet round; let go, they turn on until it is back within the reach
		# and then stop under it.
		finger+=d*GAIN
		finger.y=clampf(finger.y,-.9,.9)
		finger.x=clampf(finger.x,(face+bearing(-1.,finger.y))/SPAN,(face+bearing(1.,finger.y))/SPAN)
		return
	# A drag while holding aims like any other movement; it never plans a
	# cut. Shift on release does that.
	finger=(finger+d*GAIN).clamp(Vector2(-.95,-.9),Vector2(.95,.9))

func press():
	if clinch:
		gripping=true
		return
	if point:
		# A thrust at the marker, at once. If the sword cannot go, the
		# simulation refuses it and the marker says so.
		tap=true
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
	if point:
		return out+steer(n)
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

# The point in your hand, from here on.

# Where the hips face and how fast they turn, and the sword's reach, as the
# simulation last showed them. Kept in both schemes, so that switching to the
# point mid-duel finds it where the sword is.
func sight(p,t):
	var turned=wrapf(float(p.face)-face,-PI,PI)
	spin=turned/(t-seen) if seen>=0 and t>seen and t-seen<=16 else 0.
	face=float(p.face)
	seen=int(t)
	extension=float(p.ext)
	drawn_back=float(p.draw)
	grip=float(p.grip)
	var blade=Vector3(p.tip[0]-p.hand[0],p.tip[1]-p.hand[1],p.tip[2]-p.hand[2]).length()
	if blade>.3:
		length=blade
	# The arm's own goal for the point says what the sums leave out: a weak
	# arm, a body on its knees. Within reason, take the difference.
	var to=Vector2(p.want[0]-p.pos[0],p.want[2]-p.pos[2])
	if to.length()>.3:
		var off=wrapf(atan2(to.x,-to.y)-face,-PI,PI)-(bearing(p.x,p.y)-trim)
		if absf(off)<.25:
			trim+=(off-trim)*.5
	# Keep the point within half a turn of the hips. Only the bearing
	# matters, not how many times the body has turned round.
	var round_=roundf((finger.x*SPAN-face)/TAU)*TAU/SPAN
	if point and round_!=0.:
		for v in ["finger","held","halfway","aim","before"]:
			set(v,get(v)-Vector2(round_,0.))
	if pressed>=0:
		if p.deny>=pressed:
			refused=int(p.deny)
			why="No hand free" if not p.ready_hand or p.limp else "Short of stamina" if p.st-p.reserve<10. else "Recovering"
			pressed=-1
		elif t>pressed+6:
			pressed=-1

# Where the point lies for an aim, as a bearing from the hips against the way
# they face. These are the sums of the pose the arm aims for
# (Fighter::desired). The hand sits in front and to the side, and the blade
# turns 1.01 rad per unit of aim, so the point itself turns only .7 to .96 rad.
# Its height depends on the aim's height alone, never on the turn.
func bearing(x,y):
	var turn=1.01*x-.335*grip+.12*extension*grip
	var flat=length*cos(.28+.85*y-.26*extension+.09*drawn_back)
	var ahead=.395+extension-.225*drawn_back+flat*cos(turn)
	var aside=(.235+.08*drawn_back)*grip+.155*x+flat*sin(turn)
	return atan2(aside,ahead)+trim

# The aim that puts the point on a bearing against the hips. Beyond the
# sword's reach, as far as it goes.
func aim_for(to,y):
	if to<=bearing(-1.,y):
		return -1.
	if to>=bearing(1.,y):
		return 1.
	var x=clampf((to-bearing(0.,y))/SPAN,-1.,1.)
	for k in 4:
		var slope=(bearing(x+.001,y)-bearing(x-.001,y))/.002
		x=clampf(x-(bearing(x,y)-to)/slope,-1.,1.)
	return x

# The aim that puts the point where it is held, for hips facing `at`.
func target(at):
	return Vector2(aim_for(wrapf(aim.x*SPAN-at,-PI,PI),aim.y),clampf(aim.y,-1.,1.))

func steer(n):
	var out=[]
	if tap:
		tap=false
		out.append([0,6,1.,0.])
		out.append([0,6,0.,0.])
		pressed=tick+1
	# A slow finger is smoothed as in the deliberate scheme. A fast one goes
	# straight through, so a fast swing is a fast swing. Its speed lingers a
	# moment, so a stroke is not smoothed in its last few events.
	speed=maxf((finger-before).length()*240./n,speed*exp(-n/16.))
	var quick=smoothstep(SLOW*.8,SLOW*1.33,speed)
	var h=hand
	for i in n:
		# Spread the movement of the last frame over its ticks, as the
		# classic controls spread events by their time.
		var to=before.lerp(finger,(i+1.)/n)
		var away=to-held
		if away.length()>TREMOR:
			held+=away-away.limit_length(TREMOR)
		var rate=STEADY+QUICK*(held-aim).length()*8.
		var k=lerpf(1.-exp(-TAU*rate/240.),1.,quick)
		halfway+=(held-halfway)*k
		aim+=(halfway-aim)*k
		# The hips go on turning while these ticks run.
		var want=target(face+spin*(i+1))
		var step=want-h
		if step.length()>.00002:
			out.append([i,0,step.x/FINE,step.y/FINE])
			h+=step
	before=finger
	return out

# How far the point lies out to one side, against the reach at which the
# feet start turning. Past 1 they come round.
func turning():
	return absf(marker().x)/TURN_FROM

func refusal():
	return tick-refused<REFUSED and tick>=refused
