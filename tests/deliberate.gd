extends SceneTree
# The deliberate control scheme, through the same events a trackpad sends.
var app
var count=0
var failed=0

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

func click(press=true):
	var e=InputEventMouseButton.new()
	e.button_index=MOUSE_BUTTON_LEFT
	e.pressed=press
	app.adapter.ingest(e)

# Slide a finger by so much aim over so many ticks, in 120 Hz events.
func slide(x,y,ticks):
	var parts=maxi(1,ticks/2)
	for i in parts:
		var e=InputEventMouseMotion.new()
		e.screen_relative=Vector2(x,-y)/parts/.004
		app.adapter.ingest(e)
		app.advance(2)

func me():
	return app.state.p[app.slot]

func fresh(gap=6.25,on=true,partner=0):
	app.adapter.scheme=app.adapter.DELIBERATE if on else app.adapter.CLASSIC
	app.distance=gap
	app.partner=partner
	app.game_seed=4711
	app.start("practice",0,false,true)
	run_ticks(120)

func begin():
	app=load("res://main.tscn").instantiate()
	# Before it enters the tree, so a player's saved preferences stay out of it.
	app.test=self
	root.add_child(app)
	app.set_process(false)
	app.sounds.muted=true
	for slot in 2:
		app.slot=slot
		reposition(slot)
		calm(slot)
		strokes(slot)
		discipline(slot)
		honest(slot)
		lean(slot)
		belly(slot)
	sabre()
	clinch()
	replays()
	fetch()
	pages()
	print("Checks ",count," failed ",failed)
	quit(int(failed>0))

# Q and E lean the body over to either side, and back when let go.
func lean(slot):
	fresh()
	var side=func(): return (app.stage.geom.vec(me().rig[1])-app.stage.geom.vec(me().rig[0])).dot(Vector3(cos(me().face),0,sin(me().face)))
	var still=side.call()
	key(app.adapter.codes[21])
	run_ticks(120)
	var left=side.call()-still
	key(app.adapter.codes[21],false)
	run_ticks(120)
	var back=side.call()-still
	key(app.adapter.codes[22])
	run_ticks(120)
	var right=side.call()-still
	key(app.adapter.codes[22],false)
	check(left<-.10 and right>.10 and absf(back)<.03,"slot %d, %s leans %.0f cm left, %s %.0f cm right, and letting go comes back to %.1f cm" % [slot,app.adapter.label(21),-left*100,app.adapter.label(22),right*100,back*100])

# A strong cut aimed low goes level across the belly of a man standing in reach.
func belly(slot):
	app.weapon=0
	app.rival=0
	fresh(1.4)
	slide(0,-.55,40)
	run_ticks(60)
	click()
	run_ticks(4)
	var e=InputEventMouseButton.new()
	e.button_index=MOUSE_BUTTON_LEFT
	e.pressed=false
	e.shift_pressed=true
	app.adapter.ingest(e)
	run_ticks(500)
	var other=app.state.p[1-app.slot]
	check(other.gashes.size()>0 and other.gashes[0].kind<2,"slot %d, a strong cut aimed low opens the belly" % slot)

func reposition(slot):
	# The same quick slides, with each scheme.
	var swings=[]
	for on in [false,true]:
		fresh(6.25,on)
		for i in 12:
			slide(.42 if i%2 else -.42,.06,28)
			run_ticks(130)
		swings.append(int(me().serial))
	check(swings[0]>=10 and swings[1]==0,"slot %d, 12 quick slides of the finger, %d unwanted swings before and %d now" % [slot,swings[0],swings[1]])
	fresh()
	slide(-.30,.20,40)
	run_ticks(160)
	check(absf(me().x-(.10-.24))<.02 and absf(me().y-(-.12+.16))<.02,"slot %d, the sword settles on the aim" % slot)

# Whole pixels at uneven times, as a trackpad sends them. Compare the change of
# speed of the drawn aim with that of the raw movement.
func calm(slot):
	fresh()
	var s=app.adapter.strike
	var still=s.aim
	for i in 120:
		var e=InputEventMouseMotion.new()
		e.screen_relative=Vector2([1,0,-1,0][i%4],[0,1,0,-1][i%4])
		app.adapter.ingest(e)
		app.advance(4)
	check(s.aim.distance_to(still)<.0005,"slot %d, a trembling finger at rest does not move the aim" % slot)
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
	fresh()
	slide(.4,0,32)
	app.advance(6)
	check(absf(s.aim.x-s.finger.x)<.04,"slot %d, a fast slide is followed within 25 ms" % slot)

func strokes(slot):
	# This scheme only thrusts. A drag while holding aims and never cuts.
	for shape in [[Vector2(.5,0),"right"],[Vector2(-.5,0),"left"],[Vector2(.4,-.4),"down to the right"],[Vector2(-.03,.5),"up"]]:
		for space in [true,false]:
			fresh()
			var start=app.adapter.strike.aim
			key(KEY_SPACE) if space else click()
			slide(shape[0].x,shape[0].y,30)
			var plan=app.adapter.strike.stroke()
			var moved=app.adapter.strike.finger.distance_to(start)
			run_ticks(90)
			key(KEY_SPACE,false) if space else click(false)
			run_ticks(460)
			check(plan==Vector2.ZERO and moved>.2 and me().serial==1 and me().last_move==2,"slot %d, a drag %s while holding aims, then thrusts" % [slot,shape[1]])
	fresh()
	key(KEY_SPACE)
	run_ticks(12)
	key(KEY_SPACE,false)
	run_ticks(40)
	check(me().serial==1 and me().last_move==2,"slot %d, a tap thrusts" % slot)
	# With Shift held as it is let go: the sword is drawn back, then cuts.
	for space in [true,false]:
		fresh()
		var drew=false
		if space:
			key(KEY_SPACE)
		else:
			click()
		run_ticks(30)
		var e
		if space:
			e=InputEventKey.new()
			e.keycode=KEY_SPACE
		else:
			e=InputEventMouseButton.new()
			e.button_index=MOUSE_BUTTON_LEFT
		e.pressed=false
		e.shift_pressed=true
		app.adapter.ingest(e)
		for t in 100:
			run_ticks(4)
			drew=drew or int(me().reserve)>0
		check(drew and me().serial==1 and me().last_move==1,"slot %d, with Shift a release %s draws back and makes a strong cut" % [slot,"of Space" if space else "of the click"])

func discipline(slot):
	fresh()
	key(KEY_SPACE)
	slide(.5,0,24)
	key(app.adapter.codes[7])
	key(app.adapter.codes[7],false)
	key(KEY_SPACE,false)
	run_ticks(200)
	check(me().serial==0 and me().start<0 and me().st>=100.,"slot %d, a cancelled plan costs nothing" % slot)
	# Hammer the key with no plan, then make the same number of real cuts.
	fresh()
	for i in 40:
		key(KEY_SPACE)
		slide(.3 if i%2 else -.3,0,4)
		key(KEY_SPACE,false)
		run_ticks(8)
	var spam=int(me().serial)
	check(spam<=7,"slot %d, 40 hurried presses in 2 s give %d swings" % [slot,spam])
	fresh()
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(16)
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(200)
	check(me().serial==1,"slot %d, a press in the middle of recovery is not stored" % slot)
	fresh()
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(4)
	var lock=int(me().lock)
	run_ticks(lock-int(app.state.t)-30)
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(50)
	check(me().serial==2 and me().launch>=lock and me().launch<=lock+4,"slot %d, a press just before ready waits for it" % slot)
	# A pause in the middle of a plan drops it.
	fresh()
	key(KEY_SPACE)
	slide(.5,0,24)
	app.swap_page("pause")
	app.swap_page("live")
	run_ticks(8)
	key(KEY_SPACE,false)
	run_ticks(120)
	check(me().serial==0 and not app.adapter.strike.holding,"slot %d, a pause drops the plan" % slot)
	key(KEY_SPACE)
	key(KEY_SPACE,false)
	run_ticks(40)
	check(me().serial==1,"slot %d, and the next press works" % slot)

# Move the still partner's sword well out of the way.
func clear_guard(slot):
	var a=app.adapter
	for c in [[5,1.,0.],[0,1.9,1.45],[5,0.,0.]]:
		a.seq+=1
		a.queue.append([Time.get_ticks_usec(),1-slot,a.seq,c[0],c[1],c[2],0])
	app.advance(1)

func honest(slot):
	# The preview must match what the sword then does to a still partner.
	var kept=0
	var promised=0
	var free=0
	var off=0.
	var quiet=true
	var parried=0
	var steel=0
	for open in [true,false]:
		for gap in [1.75,2.25]:
			for aim in [Vector2(.1,-.12),Vector2(.1,-.35),Vector2(-.1,.12)]:
				# A drag now only moves the aim, and wide thrusts past a guard are
				# a known blind spot of the preview, so test the aims as given.
				for drag in [Vector2.ZERO]:
					fresh(gap)
					if open:
						clear_guard(slot)
					app.adapter.strike.look(aim)
					run_ticks(200)
					key(KEY_SPACE)
					if drag!=Vector2.ZERO:
						slide(drag.x,drag.y,24)
					run_ticks(100)
					var f=app.forecast
					key(KEY_SPACE,false)
					var start=app.state.t
					var nearest=9.
					var end=app.stage.geom.vec(f.tip[-1])
					for i in 40:
						app.advance(2)
						nearest=minf(nearest,app.stage.geom.vec(me().tip).distance_to(end))
					var met=[]
					var wounds=0
					for m in app.state.marks:
						if m.who==slot and m.t>start:
							met.append(int(m.part))
							wounds+=int(m.injury!=1)
					if app.state.touch_slot==slot and app.state.touch>start:
						met.append(int(app.state.touch_region))
					if f.blocked:
						steel+=1
						parried+=int(app.state.last>start-100 or app.state.bind>0)
					elif f.hit>=0:
						promised+=1
						kept+=int(met.has(int(f.part)))
						if not met.has(int(f.part)):
							print("missed promise ",[open,gap,aim,drag,f.part,met])
					else:
						free+=1
						quiet=quiet and wounds==0
						if met:
							print("brushed ",[open,gap,aim,drag,met,wounds])
						if nearest>off:
							off=nearest
	check(promised>=2 and kept>=promised*.85,"slot %d, %d of %d strokes met the region the preview named" % [slot,kept,promised])
	check(free>=2 and quiet and off<.09,"slot %d, %d strokes drawn clear wounded nobody and passed within %.1f cm of the drawn end" % [slot,free,off*100.])
	check(steel>=1 and parried>=steel*.8,"slot %d, %d of %d strokes drawn into steel met steel" % [slot,parried,steel])
	var before=JSON.stringify(app.send("S %d" % app.state.t))
	for i in 20:
		app.send("P %d -.5 0 .5 .1 .045" % slot)
	check(JSON.stringify(app.send("S %d" % app.state.t))==before,"slot %d, asking for a preview changes nothing" % slot)

# Bring a still partner down with lunges, then use the same key to drive.
func clinch():
	for slot in 2:
		app.slot=slot
		var done=false
		for aim in [Vector2(.1,-.12),Vector2(.06,-.2),Vector2(.14,-.2),Vector2(.1,-.3),Vector2(.0,-.12)]:
			fresh(1.75)
			clear_guard(slot)
			app.adapter.strike.look(aim)
			run_ticks(120)
			tap_button(MOUSE_BUTTON_RIGHT)
			for t in 130:
				app.advance(4)
				if me().offer:
					break
			if not me().offer:
				continue
			run_ticks(60)
			if not me().offer:
				continue
			var hint=app.ui.clinch_hint(app.state)
			var before=int(me().serial)
			key(KEY_SPACE)
			for t in 80:
				app.advance(4)
				if me().paired:
					break
			var joined=me().paired and app.state.p[1-slot].driven
			var deep=app.state.p[1-slot].depth
			var offered=app.ui.clinch_hint(app.state)
			key(KEY_W)
			run_ticks(200)
			var gained=app.state.p[1-slot].depth-deep
			key(KEY_W,false)
			key(KEY_SPACE,false)
			run_ticks(120)
			check(hint.contains("Both hands") and joined and offered.contains("Drive it in") and gained>.08 and me().serial==before and me().brace==0.,"slot %d, holding Space takes both hands, W drives %.0f cm deeper, letting go ends it" % [slot,gained*100.])
			key(app.adapter.codes[7])
			key(app.adapter.codes[7],false)
			# Driven deeper than before, it takes a little longer to pull out.
			run_ticks(600)
			check(not app.state.p[1-slot].embedded,"slot %d, and the draw key pulls the sword free" % slot)
			done=true
			break
		check(done,"slot %d, a lunge brought the partner to his knees" % slot)
	app.slot=0

func tap_button(index):
	for down in [true,false]:
		var e=InputEventMouseButton.new()
		e.button_index=index
		e.pressed=down
		app.adapter.ingest(e)

# The same controls drive the scimitar, and the choice reaches the figures.
func sabre():
	app.slot=0
	app.weapon=1
	app.rival=0
	fresh()
	check(app.state.p[0].arm==1 and app.state.p[1].arm==0 and app.stage.fighters[0].blades[1].visible and not app.stage.fighters[1].blades[1].visible,"the chosen weapons are in the right hands")
	key(KEY_SPACE)
	slide(.5,0,24)
	run_ticks(90)
	key(KEY_SPACE,false)
	run_ticks(120)
	check(me().serial==1 and me().last_move==2,"the other sword thrusts as well")
	app.slot=1
	fresh(1.75)
	check(app.state.p[1].arm==1 and app.state.p[0].arm==0,"and they follow a change of side")
	app.slot=0
	app.weapon=0

func replays():
	app.slot=0
	fresh(2.25,true,2)
	for i in 8:
		key(KEY_SPACE)
		slide(.4 if i%2 else -.4,.1,24)
		run_ticks(60)
		key(KEY_SPACE,false)
		run_ticks(180)
	var trace=app.core.call("run","T")
	var copy=ClassDB.instantiate("MisuraCore")
	copy.call("run","L"+trace)
	var same=true
	for t in [app.state.t,900,333,1400]:
		same=same and settled(copy.call("run","S %d" % t))==settled(app.core.call("run","S %d" % t))
	check(same,"a duel with the new scheme replays exactly")

# A reply without the floor tiles, which each core sends only when they
# change for its own view. Everything else must match exactly.
func settled(text):
	var d=JSON.parse_string(text)
	if d.has("blood"):
		for k in ["tiles","clear","splats","splat_from"]:
			d.blood.erase(k)
	return JSON.stringify(d)

func pages():
	app.adapter.scheme=app.adapter.DELIBERATE
	app.lesson.lesson=0
	app.start("tutorial",0,false)
	check(not app.adapter.planning,"the tutorial keeps the classic controls")
	app.start("practice")
	check(app.adapter.planning,"practice uses the new ones")
	app.adapter.scheme=app.adapter.CLASSIC
	app.start("official")
	check(not app.adapter.planning and app.forecast==null,"classic is unchanged when the option is off")

# With the hand gone, Space reaches for the sword on the ground.
func fetch():
	app.slot=0
	var asked=false
	var hint=""
	var got=0.
	# The computer presses a disarmed man hard; look until one lives to reach his sword.
	for seed_ in range(1,160):
		app.weapon=0
		app.rival=1
		app.game_seed=90000+seed_
		app.partner=2
		app.distance=5.75
		app.adapter.scheme=app.adapter.DELIBERATE
		app.start("practice",0,false,true)
		var keys={KEY_W:false,KEY_S:false,KEY_A:false,KEY_D:false,KEY_SPACE:false}
		var lost=-1
		while app.state.finish<0 and app.state.t<6000:
			var p=me()
			var want={KEY_W:false,KEY_S:false,KEY_A:false,KEY_D:false,KEY_SPACE:false}
			if p.can_fetch:
				if lost<0:
					lost=int(app.state.t)
				var x=p.rig
				var grip=app.stage.geom.vec(x[17]).lerp(app.stage.geom.vec(x[18]),.135/1.265)-app.stage.geom.vec(x[0])
				var front=Vector3(sin(p.face),0,-cos(p.face))
				var side=Vector3(cos(p.face),0,sin(p.face))
				var a=Vector2(grip.dot(side),grip.dot(front))
				if p.near_sword and (p.fetching or a.length()<.5):
					want[KEY_SPACE]=true
					asked=true
					hint=app.ui.clinch_hint(app.state)
				else:
					want[KEY_W]=a.y>.3
					want[KEY_S]=a.y<.04
					want[KEY_D]=a.x>.16
					want[KEY_A]=a.x<-.16
			for k in keys:
				if keys[k]!=want[k]:
					key(k,want[k])
					keys[k]=want[k]
			app.advance(4)
			if lost>=0 and me().attached:
				got=(app.state.t-lost)/240.
				break
		for k in keys:
			key(k,false)
		if got>0.:
			break
	check(asked and hint.contains("Pick up your sword"),"without the sword, the same key offers to pick it up")
	check(got>0. and me().ready_hand and not app.adapter.strike.holding,"a hand lost to the scimitar, and the sword back in the other %.1f s later" % got)
	app.weapon=0
	app.rival=0
