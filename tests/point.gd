extends SceneTree
# The point in your hand, through the same events a mouse or trackpad sends.
var app
var count=0
var failed=0
var noted=[]

func _initialize():
	call_deferred("begin")

func check(value,message):
	count+=1
	if not value:
		failed+=1
	print("PASS " if value else "FAIL ",message)

func run_ticks(n):
	for i in ceili(n/4.):
		app.advance(mini(4,n-4*i))

func key(code,press=true):
	var e=InputEventKey.new()
	e.keycode=code
	e.pressed=press
	app.adapter.ingest(e)

func me():
	return app.state.p[app.slot]

func him():
	return app.state.p[1-app.slot]

func strike():
	return app.adapter.strike

func fresh(gap=6.25,partner=0):
	app.adapter.scheme=app.adapter.POINT
	app.distance=gap
	app.partner=partner
	app.game_seed=4711
	app.start("practice",0,false,true)
	run_ticks(120)

# Move the point by so much of its own travel, over so many ticks, in 120 Hz
# events. The travel is in the units the point keeps, about aim units.
func slide(d,ticks):
	var parts=maxi(1,ticks/2)
	var unit=.004*app.adapter.sensitivity*app.adapter.travel*strike().GAIN
	for i in parts:
		var e=InputEventMouseMotion.new()
		e.screen_relative=Vector2(d.x,-d.y)/parts/unit
		app.adapter.ingest(e)
		app.advance(2)

# Bearing in the world of a point of a fighter, from where he stands.
func bearing(p,at="want"):
	return atan2(p[at][0]-p.pos[0],-(p[at][2]-p.pos[2]))

# Where the point is held, for an aim given on the body as things stand.
func held_for(at):
	return Vector2((strike().face+strike().bearing(at.x,at.y))/strike().SPAN,at.y)

func begin():
	app=load("res://main.tscn").instantiate()
	# Before it enters the tree, so a player's saved preferences stay out of it.
	app.test=self
	root.add_child(app)
	app.set_process(false)
	app.sounds.muted=true
	schemes()
	for slot in 2:
		app.slot=slot
		mapping(slot)
		tracking(slot)
		turning(slot)
		catalogue(slot)
		thrust(slot)
	replays()
	contact()
	print("Checks ",count," failed ",failed)
	for n in noted:
		print("NOTE ",n)
	quit(int(failed>0))

# Three schemes in one setting. Old profiles move to the new scheme once.
func schemes():
	var a=app.adapter
	check(load("res://input.gd").new().scheme==a.POINT,"a new profile starts with the point in your hand")
	var kept=[a.scheme,a.travel]
	var got=[]
	for saved in [{"deliberate":true},{"deliberate":false},{},{"scheme":1},{"scheme":0},{"scheme":2,"travel":1.4},{"scheme":7,"travel":9.}]:
		var c=ConfigFile.new()
		for k in saved:
			c.set_value("v1",k,saved[k])
		a.scheme=a.CLASSIC
		a.travel=1.
		app.restore(c)
		got.append([a.scheme,a.travel])
	check(got==[[2,1.],[2,1.],[2,1.],[1,1.],[0,1.],[2,1.4],[2,1.6]],"profiles from before move to the point once, and a saved choice is kept %s" % [got])
	a.scheme=kept[0]
	a.travel=kept[1]
	var cycle=[]
	for i in 3:
		app.click("scheme")
		cycle.append(a.scheme)
	var travel=[]
	for i in 6:
		app.click("travel")
		travel.append(a.travel)
	check(cycle==[(kept[0]+1)%3,(kept[0]+2)%3,kept[0]] and travel==[1.2,1.4,1.6,.6,.8,1.],"the setting cycles %s and point travel %s" % [cycle,travel])
	a.scheme=a.POINT
	app.lesson.lesson=0
	app.start("tutorial",0,false)
	check(not a.planning and not a.strike.point,"the tutorial keeps the classic controls")
	app.start("practice")
	var help=app.ui.strike_help()
	check(a.planning and a.strike.point and help.contains("fast to cut") and not help.contains("Shift"),"practice uses the point, and the help says how")
	a.scheme=a.DELIBERATE
	app.start("practice")
	check(a.planning and not a.strike.point and app.ui.strike_help().contains("Shift"),"the deliberate scheme is still there")

# The sums in strike.gd against the pose the arm really aims for.
func mapping(slot):
	fresh()
	var s=strike()
	var worst=0.
	var blade=0.
	# Within the reach, so the feet stay put.
	for at in [Vector2(-.75,-.6),Vector2(-.4,.3),Vector2(0,-.12),Vector2(.5,-.3),Vector2(.75,.5)]:
		s.look(at)
		run_ticks(90)
		var p=me()
		worst=maxf(worst,absf(wrapf(bearing(p)-p.face-s.bearing(p.x,p.y),-PI,PI)))
		blade=maxf(blade,absf(p.x-at.x)+absf(p.y-at.y))
	check(worst<.002 and blade<.002,"slot %d, the point's bearing is known to %.2f° and the sword takes the aim to %.4f" % [slot,rad_to_deg(worst),blade])

# Scripted paths at 2 to 24 aim per second reach the simulation at full speed.
func tracking(slot):
	var worst=0.
	var lag=0.
	for rate in [2.,6.,12.,24.]:
		for path in [[Vector2(-.6,-.2),Vector2(.6,-.3)],[Vector2(.7,.3),Vector2(-.5,-.3)],[Vector2(.1,.6),Vector2(.1,-.6)],[Vector2(-.55,-.75),Vector2(.55,.05)]]:
			fresh()
			var s=strike()
			s.look(path[0])
			run_ticks(120)
			var goal=held_for(path[1])
			var d=goal-s.finger
			var ticks=maxi(2,roundi(d.length()/rate*240.))
			var parts=maxi(1,ticks/2)
			var unit=.004*app.adapter.sensitivity*app.adapter.travel*s.GAIN
			for i in parts:
				var e=InputEventMouseMotion.new()
				e.screen_relative=Vector2(d.x,-d.y)/parts/unit
				app.adapter.ingest(e)
				app.advance(2)
				var want=s.target(s.face)
				lag=maxf(lag,(Vector2(me().x,me().y)-want).length())
			app.advance(6)
			worst=maxf(worst,(Vector2(me().x,me().y)-path[1]).length())
	check(worst<.02 and lag<.02,"slot %d, paths at 2 to 24 aim/s land %.4f from the intended aim, and lag the cursor by at most %.4f" % [slot,worst,lag])
	# Slow movement is still smoothed, and a trembling finger does nothing.
	fresh()
	var s=strike()
	var still=s.aim
	for i in 120:
		var e=InputEventMouseMotion.new()
		e.screen_relative=Vector2([1,0,-1,0][i%4],[0,1,0,-1][i%4])
		app.adapter.ingest(e)
		app.advance(4)
	check(s.aim.distance_to(still)<.0005,"slot %d, a trembling finger at rest does not move the point" % slot)
	var past=[]
	var raw=0.
	var eased=0.
	for i in 120:
		var e=InputEventMouseMotion.new()
		e.screen_relative=Vector2([0,1,0,2][i%4],0)
		app.adapter.ingest(e)
		app.advance(4)
		past.append([s.finger.x,s.aim.x])
		if i>30:
			raw+=pow(past[i][0]-2.*past[i-1][0]+past[i-2][0],2.)
			eased+=pow(past[i][1]-2.*past[i-1][1]+past[i-2][1],2.)
	check(eased<raw*.01,"slot %d, a slow slide is %.0f times smoother than the raw movement" % [slot,sqrt(raw/eased)])

# The point stays where it is in the world while the feet come round under it.
func turning(slot):
	fresh()
	var start=me().face
	var drift=[]
	var under=[]
	for side in [1.,-1.]:
		# Carry the point past the reach until the hips have turned about 90°.
		var from=me().face
		for i in 240:
			slide(Vector2(side*.03,0),2)
			if absf(me().face-from)>deg_to_rad(84.):
				break
		app.advance(4)
		var left=bearing(me())
		var stopped=me().face
		var most=0.
		for i in 120:
			app.advance(2)
			most=maxf(most,absf(wrapf(bearing(me())-left,-PI,PI)))
		run_ticks(240)
		most=maxf(most,absf(wrapf(bearing(me())-left,-PI,PI)))
		drift.append(rad_to_deg(most))
		under.append([rad_to_deg(me().face-from),rad_to_deg(me().face-stopped)])
		# The sword's own point, once it has caught up.
		drift.append(rad_to_deg(absf(wrapf(bearing(me(),"tip")-left,-PI,PI))))
	var turned=true
	for u in under:
		turned=turned and absf(u[0])>=90. and absf(u[1])>=4.
	check(turned and drift.max()<1.,"slot %d, with the mouse still the feet come round %s° under the point and it moves %s°" % [slot,str(under.map(func(u): return "%.0f (%.0f still)" % u)),str(drift.map(func(v): return "%.2f" % v))])
	check(absf(me().face-start)<deg_to_rad(20.),"slot %d, and carrying it back brings him round again, %.0f° from where he began" % [slot,rad_to_deg(me().face-start)])
	# Walking and leaning do not move the point's bearing either.
	fresh()
	start=me().face
	var was=bearing(me())
	key(KEY_D)
	run_ticks(120)
	key(KEY_D,false)
	key(app.adapter.codes[21])
	run_ticks(120)
	key(app.adapter.codes[21],false)
	run_ticks(120)
	check(absf(wrapf(bearing(me())-was,-PI,PI))<deg_to_rad(.5) and absf(me().face-start)<.001,"slot %d, stepping aside and leaning leave the point and the hips where they were" % slot)

const STROKES=[["riverso tondo",-.7,-.22,.7,-.30],["mandritto tondo",.75,-.22,-.65,-.30],["high tondo",-.7,-.08,.7,-.14],["mandritto sgualembrato",.7,.35,-.45,-.45],["riverso sgualembrato",-.6,.35,.55,-.45],["ridoppio",-.55,-.75,.55,.05],["fendente",.1,.6,.1,-.6],["riverso stramazzone",-.2,-.25,.2,-.30],["mandritto stramazzone",.25,-.25,-.15,-.30],["long stramazzone",-.3,-.22,.3,-.32]]

# A stroke that stays within the reach never turns the body.
func catalogue(slot):
	var most=0.
	var off=0.
	for st in STROKES:
		for rate in [6.,24.]:
			fresh()
			var s=strike()
			s.look(Vector2(st[1],st[2]))
			run_ticks(120)
			var from=me().face
			var d=held_for(Vector2(st[3],st[4]))-s.finger
			slide(d,maxi(2,roundi(d.length()/rate*240.)))
			run_ticks(160)
			most=maxf(most,absf(me().face-from))
			off=maxf(off,(Vector2(me().x,me().y)-Vector2(st[3],st[4])).length())
	check(most<1e-6 and off<.02,"slot %d, %d catalogue strokes at 6 and 24 aim/s turn the hips %.4f° and end %.3f from their aim" % [slot,STROKES.size(),rad_to_deg(most),off])

# The strike key thrusts at once. When it cannot, the marker says so.
func thrust(slot):
	fresh()
	var s=strike()
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(8)
	check(me().serial==1 and me().last_move==2 and not s.refusal(),"slot %d, a press thrusts at once" % slot)
	run_ticks(20)
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(8)
	app.show_world()
	check(me().serial==1 and s.refusal() and s.why.begins_with("Recovering"),"slot %d, a press during the recovery is refused, and the marker greys: %s" % [slot,s.why])
	run_ticks(s.REFUSED)
	check(not s.refusal(),"slot %d, and the grey goes again" % slot)
	run_ticks(400)
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(8)
	check(me().serial==2,"slot %d, the next press thrusts" % slot)
	# Drawn back with R, the same key makes a prepared thrust; Shift does nothing more.
	fresh()
	key(app.adapter.codes[7])
	key(app.adapter.codes[7],false)
	run_ticks(110)
	var e=InputEventKey.new()
	e.keycode=KEY_SPACE
	e.pressed=true
	e.shift_pressed=true
	app.adapter.ingest(e)
	e=e.duplicate()
	e.pressed=false
	app.adapter.ingest(e)
	run_ticks(8)
	check(me().serial==1 and me().last_move==4,"slot %d, drawn back with %s, the key makes a prepared thrust" % [slot,app.adapter.label(7)])

func replays():
	app.slot=0
	fresh(2.25,2)
	for i in 8:
		slide(Vector2(.5 if i%2 else -.5,.1),12)
		run_ticks(30)
		key(KEY_SPACE)
		key(KEY_SPACE,false)
		run_ticks(180)
	var trace=app.core.call("run","T")
	var copy=ClassDB.instantiate("MisuraCore")
	copy.call("run","L"+trace)
	var same=true
	for t in [app.state.t,900,333,1400]:
		same=same and settled(copy.call("run","S %d" % t))==settled(app.core.call("run","S %d" % t))
	check(same,"a duel with the point in your hand replays exactly")

func settled(text):
	var d=JSON.parse_string(text)
	if d.has("blood"):
		for k in ["tiles","clear","splats","splat_from"]:
			d.blood.erase(k)
	return JSON.stringify(d)

# Fast strokes within reach of a man standing still reach him, and every one
# that reaches him counts. A blade that only touches his body and is not
# judged at all is the failure the carry rule in the simulation fixes.
func contact():
	app.slot=0
	var tally={"scored":0,"steel":0,"touched":0,"missed":0,"opened":0,"early":0}
	var lines=[]
	for gap in [1.4,1.55]:
		for st in STROKES:
			for rate in [12.,24.]:
				# Out of measure, the point at the start of the stroke. Then walk in.
				fresh(2.15)
				var s=strike()
				s.look(Vector2(st[1],st[2]))
				run_ticks(150)
				key(KEY_W)
				for i in 200:
					app.advance(2)
					if Vector2(me().pos[0]-him().pos[0],me().pos[2]-him().pos[2]).length()<=gap+.04:
						break
				key(KEY_W,false)
				run_ticks(90)
				var begun=int(app.state.t)
				var early=0
				for m in app.state.marks:
					early+=int(m.who==0)
				var d=held_for(Vector2(st[3],st[4]))-s.finger
				var steel=false
				var ticks=maxi(2,roundi(d.length()/rate*240.))
				var parts=maxi(1,ticks/2)
				var unit=.004*app.adapter.sensitivity*app.adapter.travel*s.GAIN
				for i in parts+60:
					if i<parts:
						var e=InputEventMouseMotion.new()
						e.screen_relative=Vector2(d.x,-d.y)/parts/unit
						app.adapter.ingest(e)
					app.advance(2)
					steel=steel or app.state.bind>0
				var scored=false
				for m in app.state.marks:
					scored=scored or (m.who==0 and m.t>begun)
				steel=steel or int(app.state.last)>begun
				var touched=app.state.touch_slot==0 and app.state.touch>begun
				var result="scored" if scored else "steel" if steel else "touched" if touched else "missed"
				tally[result]+=1
				tally.opened+=int(him().gashes.size()>0)
				tally.early+=int(early>0)
				if result in ["touched","missed"]:
					lines.append("%s at %.0f aim/s, gap %.2f: %s" % [st[0],rate,gap,result])
	check(tally.touched==0 and tally.missed==0,"fast strokes in measure: %d scored, %d met his sword, %d touched him unjudged, %d missed; %d opened the belly, %d had a hit before the stroke" % [tally.scored,tally.steel,tally.touched,tally.missed,tally.opened,tally.early])
	if tally.touched or tally.missed:
		noted.append("unjudged or missed strokes: "+"; ".join(lines))
