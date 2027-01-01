extends Node3D
const Style=preload("res://art/style.gd")
# Blood that has left the body: cords and drops and mist in the air (art/blood.gdshader), the marks they leave
# (art/splat.gdshader), and a liquid that lies on the paving and runs into its joints and channels. It is a film's
# blood: it comes under pressure, and there is more of it than there would be. For the eye only; which wound bleeds,
# and whether it is an artery, is decided by the simulation.
# Whatever flies is told once to the one that draws it, and its way is reckoned to the end there and then. So nothing
# need be done for it while it flies, but to see what lands.
const CELLS=384
const MOST=3000          # In the air at once,
const BURST=1800         # marks on the floor from blows, and
const RUN=4000           # from what bleeds on: then the oldest of each go, so that an open artery does not wipe out the rest.
const FLOOR=.0035
# How much of it there is to be seen: everything that flies, falls or runs goes by these, and by nothing else.
const BLOW=.34           # Of what a blow throws,
const JET=.30            # of what an open artery throws, and how far: the root of it,
const WELLS=.40          # of what runs out of a wound and drips,
const POOLS=.34          # and of what all that leaves on the floor.
var now=0.               # s, as the fight goes: it stands still when the fight does.
var air
var air_next=0
var floor_marks
var mark_next=[0,0]
var lands={}             # By the sixtieth of a second: [where, how fast it then goes, how thick, how much is in it, ml].
var looked=0
var image
var texture
var dirty=false
var since=0.
var rng=RandomNumberGenerator.new()
var paving
var men=[]               # Whom it may fall on.
var runs=1               # Which lot the marks go to of what is thrown now: 0 that of a blow, 1 that of what bleeds.
var was={}               # Of each wound, where it was, and what it still owes the floor.

func setup(material):
	Style.declare(self,"effect","blood")
	paving=material
	# (It works out the stone once, now and not in the middle of a duel.)
	if core!=null: core.run("floor 0")
	air=many("blood",MOST)
	floor_marks=many("splat",BURST+RUN)
	floor_marks.multimesh.mesh.material.set_shader_parameter("lots",Vector2i(BURST,RUN))
	# (The marks lie under whatever still flies.)
	floor_marks.multimesh.mesh.material.render_priority=-1
	clear()

func many(shader,n):
	var q=QuadMesh.new()
	q.size=Vector2(2,2)
	q.material=Style.made(shader)
	var m=MultiMesh.new()
	m.transform_format=MultiMesh.TRANSFORM_3D
	m.mesh=q
	m.instance_count=n
	var node=MultiMeshInstance3D.new()
	node.multimesh=m
	node.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	node.custom_aabb=AABB(Vector3(-9,-1,-9),Vector3(18,9,18))
	add_child(node)
	return node

const NOTHING=Transform3D(Basis(Vector3.ZERO,Vector3(-99,.001,0),Vector3(1,0,0)),Vector3.ZERO)
const NO_MARK=Transform3D(Basis(Vector3.ZERO,Vector3(1e9,0,1),Vector3.ZERO),Vector3.ZERO)
func clear():
	now=0.
	looked=0
	lands={}
	was={}
	fallen.clear()
	quiet=99
	for i in MOST: air.multimesh.set_instance_transform(i,NOTHING)
	for i in BURST+RUN: floor_marks.multimesh.set_instance_transform(i,NO_MARK)
	air_next=0
	mark_next=[0,0]
	image=Image.create(CELLS,CELLS,false,Image.FORMAT_RGBAH)
	image.fill(Color(0,0,0,-1))
	texture=ImageTexture.create_from_image(image)
	paving.set_shader_parameter("spill",texture)
	dirty=false
	tell()

func tell(gore=1.):
	floor_marks.multimesh.mesh.material.set_shader_parameter("next",Vector2i(mark_next[0],mark_next[1]))
	for n in [air,floor_marks]:
		n.multimesh.mesh.material.set_shader_parameter("now",now)
		n.multimesh.mesh.material.set_shader_parameter("gore",gore)

# ---- What flies. ----
func at_time(from,fast,held,t):
	var sinks=Vector3(0,-9.81/held,0)
	return from+(fast-sinks)*((1.-exp(-held*t))/held)+sinks*t

# A bit of it. `behind`: how long after it the next comes out (s), or, below 0, how much slower that one is, if all leave at once.
# `ml` is what it brings to the floor; `late` how far into this step it leaves. `onto`: the man it may fall on, or -1.
func throw(from:Vector3,fast:Vector3,thick:float,behind=0.,ml=.0,late=0.,onto=-1):
	var held=clampf(.0052/thick,.55,3.2)
	# When does it come down? (From the throw without air, and then a little nearer, twice.)
	var high=maxf(from.y-FLOOR,0.)
	var t=(fast.y+sqrt(fast.y*fast.y+19.62*high))/9.81
	for k in 3:
		var e=exp(-held*t)
		var y=high+(fast.y+9.81/held)*(1.-e)/held-9.81/held*t
		var falls=(fast.y+9.81/held)*e-9.81/held
		if falls>-.05: break
		t=maxf(t-y/falls,.005)
	var met=null
	if onto>=0: met=meets(from,fast,held,t,onto)
	if met!=null:
		t=met[1]
		men[onto].stains.spot(met[0],men[onto].bone(met[0]),met[2],.030+thick*6.,.30)
	else:
		var when=int((now+late+t)*60.)+1
		if not lands.has(when): lands[when]=[]
		var e=exp(-held*t)
		lands[when].append([at_time(from,fast,held,t),Vector3(fast.x*e,0,fast.z*e),thick,ml,runs])
	air.multimesh.set_instance_transform(air_next,Transform3D(Basis(fast,Vector3(now+late,t,thick),Vector3(held,behind,rng.randf()*.99)),from))
	air_next=(air_next+1)%MOST

# What hangs in the air a moment.
func mist(from:Vector3,fast:Vector3,big:float,lasts:float,grows=2.2):
	air.multimesh.set_instance_transform(air_next,Transform3D(Basis(fast,Vector3(now,lasts,big),Vector3(6.5,grows,1.+rng.randf()*.99)),from))
	air_next=(air_next+1)%MOST

# Whether it meets that man on its way: the part, when, and where.
const STOUT=[[2,.18],[0,.17],[1,.15],[4,.11],[6,.065],[7,.055],[14,.065],[15,.055],[21,.09],[25,.09]]
func meets(from,fast,held,lasts,who):
	if who>=men.size(): return null
	for t in [.04,.09,.15,.23,.33,.46]:
		if t>lasts: return null
		var p=at_time(from,fast,held,t)
		for s in stout:
			if p.distance_squared_to(s[who+2])<s[1]*s[1]: return [s[0],t,p]
	return null
# (Where those parts are, looked up once a picture: [part, how stout, where of the one, where of the other].)
var stout=[]
func look_up():
	stout=[]
	for s in STOUT:
		if men.size()==2: stout.append([s[0],s[1],men[0].bone(s[0]).origin,men[1].bone(s[0]).origin])

func any(): return Vector3(rng.randfn(),rng.randfn(),rng.randfn())

# ---- What a wound does. ----
# The blow itself: cords flung the way the blade went, drops all round, and a red mist. `way`: how the blade went, m/s.
func burst(at:Vector3,out:Vector3,way:Vector3,strength:float,thrust:bool,of:int):
	look_up()
	runs=0
	var hard=clampf(strength,.25,1.6)
	var across=way-out*way.dot(out)
	across=across.limit_length(9.)/9.
	var other=1-of
	# Cords of it, each a throw of its own: what left first is fastest, and the rest hangs on behind.
	for c in int(ceil((11+17*hard)*BLOW)):
		var aim=(out*rng.randf_range(.35,1.)+across*rng.randf_range(.3,1.7)+Vector3.UP*rng.randf_range(.05,.75)+any()*(.20 if thrust else .28)).normalized()
		var fast=rng.randf_range(1.6,4.6)*(.65+.45*hard)
		var n=rng.randi_range(5,11)
		var thick=rng.randf_range(.0036,.0092)*(.8+.35*hard)
		var bend=any()*.05
		for k in n:
			var share=1.-k*.068
			throw(at+any()*.006,(aim+bend*float(k)/n)*fast*share,thick*(1.-.45*k/n),-.068/share,.10,0.,other if k%4==0 and c%2==0 else -1)
	# Loose drops, many of them small, and some that go far.
	for k in int(160*hard*BLOW):
		var aim=out*rng.randf_range(.1,1.)+across*rng.randf_range(0.,1.5)+Vector3.UP*rng.randf_range(-.1,.7)+any()*.42
		throw(at+any()*.012,aim*rng.randf_range(.7,4.)*(.7+.3*hard),rng.randf_range(.0014,.0024+.0036*rng.randf()),0.,.03,0.,other if k%8==0 else -1)
	for k in int((12+15*hard)*BLOW*.8):
		mist(at+any()*.02,(out*.9+across*1.2+Vector3.UP*.15+any()*.35)*rng.randf_range(.6,3.4),rng.randf_range(.040,.095)*(.8+.35*hard),rng.randf_range(.25,.65))
	runs=1
	# And on himself, round the place.
	var near=nearest(of,at)
	men[of].stains.spot(near,men[of].bone(near),at,.055+.04*hard,.12+.12*hard)

func nearest(who,at):
	var best=0
	var far=9.
	for s in STOUT:
		var d=men[who].bone(s[0]).origin.distance_to(at)-s[1]
		if d<far: far=d; best=s[0]
	return best

# A wound that bleeds, over so long. `rate`: the share of his blood it loses in a second; `beat`: how hard the heart drives
# it just now, about 1; `age`: how long he has had it, s. An artery throws it in a jet, as far as he is tall; any other
# wound spurts a moment when it is fresh, and then runs down and drips. `force_left`: how much of its force an artery still has.
func bleed(key,at:Vector3,out:Vector3,rate:float,dt:float,artery:bool,pressed:bool,beat:float,age:float,of:int,force_left:float=.85):
	rate=maxf(rate,.012) if artery else rate
	if not was.has(key): was[key]=[at,0.,0.,rng.randf()*TAU]
	var w=was[key]
	if w[0].distance_to(at)>.4: w[0]=at
	var pace=((at-w[0])/dt).limit_length(3.)
	var from=w[0]
	w[0]=at
	# (What it owes the floor is given to what falls next.)
	w[1]=minf(w[1]+rate*dt*POOLS*(2600.*force_left if artery else 1700.),30.)
	var fresh=1.-smoothstep(.15,1.3,age)
	var push=clampf(rate*58.,.45,1.25)*sqrt(JET)*(.30+.70*beat)*force_left if artery else clampf(rate*70.,.18,.75)*fresh
	if artery or push>.10 and not pressed:
		# The jet. It sways as he does, and never comes twice quite the same way.
		w[3]+=dt*(5.+3.*sin(w[3]*.37))
		var side=out.cross(Vector3.UP)
		side=side.normalized() if side.length()>.1 else Vector3.RIGHT
		var aim=(out*(1. if out.y>-.3 else .6)+Vector3.UP*(.62 if artery else .25)+side*.22*sin(w[3])+Vector3.UP*.13*sin(w[3]*1.7)).normalized()
		var n=maxi(1,roundi(dt*(95. if artery else 60.)))
		var step=dt/n
		for k in n:
			var late=step*k
			var to=aim
			var force=push
			var thick=minf(.0056,.0022+.016*push)+.0072*push
			if pressed:
				# With a hand on it, it comes out between the fingers: thin, and to every side of it.
				var a=w[3]*.4+TAU*.38*float((air_next+k)%3-1)
				to=(out*.45+side*cos(a+1.57)*.9+Vector3.UP*(.35+.55*sin(a+1.57))).normalized()
				force=push*.55
				thick=.0034+.0024*push
			var ml=minf(w[1],.9)*.5
			w[1]-=ml
			throw(from.lerp(at,float(k)/n)+out*(.03 if pressed else .006),to*(.6+4.3*force)*rng.randf_range(.94,1.06)+any()*.07+pace*.6,thick*rng.randf_range(.8,1.2),step*(4.6 if pressed else 1.5),ml,late,1-of if k==0 else -1)
		# What tears off it at its root.
		var loose=push*dt*JET*(420. if artery else 240.)*(.5 if pressed else 1.)
		for k in int(loose)+(1 if rng.randf()<fposmod(loose,1.) else 0):
			throw(at+out*(.03 if pressed else .008),(aim+any()*(.5 if pressed else .24))*(.4+4.2*push)*rng.randf_range(.35,1.1)*(.6 if pressed else 1.)+pace*.6,rng.randf_range(.0014,.0024+.0034*rng.randf()),0.,.02,dt*rng.randf())
		if rng.randf()<dt*push*42.*JET: mist(at+aim*.05,(aim+any()*.18)*rng.randf_range(1.,4.)*push*(.5 if pressed else 1.)+pace*.5,rng.randf_range(.035,.075),rng.randf_range(.25,.6))
	if pressed or not artery:
		# It wells out, and drips from him: round the edge of the hand, if there is one on it.
		w[2]+=dt*WELLS*clampf(rate*(900. if pressed else 620.),.8,26.)
		while w[2]>1.:
			w[2]-=1.
			var aside=out.cross(Vector3.UP).normalized() if absf(out.y)<.95 else Vector3.RIGHT
			var ml=minf(w[1],2.2)*.6
			w[1]-=ml
			throw(at+out*(.034 if pressed else .014)+aside*rng.randfn(0.,.028 if pressed else .010)+Vector3.DOWN*rng.randf_range(.01,.06),out*rng.randf_range(.02,.22)+aside*rng.randfn(0.,.08)+pace*.5,rng.randf_range(.0026,.0048),0.,ml,dt*rng.randf())

# Off a wet blade that is swung, along the way its point goes.
func flung(at:Vector3,pace:Vector3,dt:float):
	var n=clampf(pace.length()-4.,0.,10.)*dt*11.*BLOW
	for k in int(n)+(1 if rng.randf()<fposmod(n,1.) else 0):
		throw(at-pace*dt*rng.randf(),pace*rng.randf_range(.22,.5)+any()*.25,rng.randf_range(.0014,.0034),0.,.02,dt*rng.randf())

# ---- What falls. ----
func land(d):
	var at=d[0]
	if absf(at.x)>5.9 or absf(at.z)>5.9: return
	if d[3]>.008: fallen.append("%.3f %.3f %.3f 1" % [at.x,at.z,d[3]])
	# (Of what runs on and on not every drop leaves its own mark, the fine ones least of all: they fall on each other.)
	if d[4]==1 and rng.randf()>(.22 if d[2]<.0024 else .55): return
	var pace=d[1].length()
	var way=d[1]/pace if pace>.05 else Vector3(cos(at.x*91.),0,sin(at.x*91.))
	var drawn=1.+clampf((pace-.5)*.55,0.,2.2)
	var big=d[2]*rng.randf_range(5.,8.5)
	var x=way*big*drawn
	var z=Vector3(-way.z,0,way.x)*big
	var k=mark_next[d[4]]+BURST*d[4]
	floor_marks.multimesh.set_instance_transform(k,Transform3D(Basis(x,Vector3(now,rng.randf(),drawn),z),Vector3(at.x,FLOOR+.0000003*k,at.z)+x*.3))
	mark_next[d[4]]=(mark_next[d[4]]+1)%(RUN if d[4]==1 else BURST)

# What falls is given to the floor, which is the simulation library's (bridge/spill.hpp), and flows there.
var fallen=PackedStringArray()
var core
var owed=0.
func flow(dt):
	owed=minf(owed+dt*30.,6.)
	var steps=int(owed)
	if steps<1 or core==null: return
	owed-=steps
	if fallen.is_empty() and quiet>60: return
	var tiles=JSON.parse_string(core.run("floor %d %s" % [steps," ".join(fallen)]))
	quiet=quiet+1 if fallen.is_empty() and tiles.is_empty() else 0
	fallen.clear()
	for t in tiles:
		var im=Image.create_from_data(16,16,false,Image.FORMAT_RGBAH,Marshalls.base64_to_raw(t[2]))
		image.blit_rect(im,Rect2i(0,0,16,16),Vector2i(int(t[0]),int(t[1])))
		dirty=true
var quiet=99             # How often running nothing on the floor has changed enough to be told: then it rests.
var flows=true

func advance(dt):
	now+=dt
	look_up()
	var t=int(now*60.)
	while looked<t:
		looked+=1
		if lands.has(looked):
			for d in lands[looked]: land(d)
			lands.erase(looked)
	if flows: flow(dt)
	since+=dt
	if dirty and since>.045:
		since=0.
		dirty=false
		texture.update(image)
	tell(1. if flows else 0.)
