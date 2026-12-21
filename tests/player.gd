extends SceneTree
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

func key(index,press=true):
	var ev=InputEventKey.new()
	ev.keycode=app.adapter.codes[index]
	ev.pressed=press
	app.adapter.ingest(ev)

func tap(index):
	key(index)
	key(index,false)

func steer(x,y):
	var motion=InputEventMouseMotion.new()
	motion.screen_relative=Vector2(x,-y)/(.004*app.adapter.sensitivity)
	app.adapter.ingest(motion)

func run_ticks(n):
	for i in ceili(n/4.):
		app.advance(mini(4,n-4*i))

# Deliver queued input on tick 1 so a simulated long frame has repeatable
# timing, independent of how long the test runner spends inside ingest().
func long_frame(ticks):
	app.adapter.start=Time.get_ticks_usec()
	app.advance(ticks)

func trial(i,phase=0):
	app.lesson.lesson=i
	app.start("tutorial",phase,false)
	app.advance(1)

func finish_lesson(id,phase,seed_value,action_tick):
	app.game_seed=seed_value
	app.lesson.lesson=id
	app.start("tutorial",phase,false,true)
	for tick in 14000:
		if app.lesson.done or app.lesson.phase!=phase or app.state.finish>=0:
			break
		if app.state.age==1:
			key(1)
			key(5)
			steer(.275,-.3)
			key(5,false)
		if int(app.state.age)%300==100:
			tap(7)
		if int(app.state.age)%300==action_tick:
			tap(6)
		# Nothing turns a player to face the other now. Carry the aim out to
		# the side he has gone, under fine steering so it is never a flick,
		# and back once facing him again.
		if int(app.state.age)%4==0 and app.state.age>1:
			var me=app.state.p[app.slot]
			var o=app.state.p[1-app.slot]
			var want=atan2(o.pos[0]-me.pos[0],-(o.pos[2]-me.pos[2]))
			var diff=wrapf(want-float(me.face),-PI,PI)
			var target=.11 if absf(diff)<.12 else signf(diff)*.95
			var dx=target-float(me.x)
			if absf(dx)>.01:
				key(5)
				steer(dx/.4,0)
				key(5,false)
		app.advance(1)
	key(1,false)
	check(app.state.finish>=0 and app.lesson.done==(app.state.winner==app.slot),"final lesson tracks the duel result at input tick %d" % action_tick)
	return app.lesson.done

func begin():
	app=load("res://main.tscn").instantiate()
	# Before it enters the tree, so a player's saved preferences stay out of it.
	app.test=self
	root.add_child(app)
	app.set_process(false)
	app.adapter.codes[5]=KEY_F1
	app.adapter.codes[6]=KEY_J
	app.adapter.codes[7]=KEY_K
	app.adapter.codes[8]=KEY_L
	app.sounds.muted=true
	for slot in 2:
		app.slot=slot
		for i in 8:
			trial(i)
			run_ticks(28)
			app.live_action(18)
			check(not app.lesson.done and app.lesson.phase==0 and app.state.t==0,"trial %d slot %d idle attempt and retry" % [i+1,slot])
		trial(0)
		key(5)
		for j in 10:
			steer(.075,.015)
			run_ticks(6)
		key(5,false)
		for delta in [Vector2(-.42,0),Vector2(.39,0),Vector2(-.41,.18)]:
			steer(delta.x,delta.y)
			run_ticks(86)
		check(app.lesson.done,"remapped fine steering and three flicks")
		trial(1)
		run_ticks(175)
		key(1)
		run_ticks(18)
		key(1,false)
		run_ticks(580)
		print("hold diagnostic ",app.state.bind," phase ",app.lesson.phase)
		key(2)
		run_ticks(211)
		key(2,false)
		check(app.lesson.done,"moving partner hold and separation")
		trial(2)
		run_ticks(154)
		key(4)
		run_ticks(81)
		key(4,false)
		run_ticks(70)
		key(5)
		for j in 31:
			steer(.006,.018)
			run_ticks(4)
		key(5,false)
		check(app.lesson.done,"move the crossing with feet and fine steering")
		trial(3)
		tap(6)
		run_ticks(91)
		tap(6)
		run_ticks(13)
		tap(7)
		run_ticks(95)
		tap(8)
		run_ticks(170)
		tap(8)
		run_ticks(20)
		key(2)
		run_ticks(47)
		key(2,false)
		check(app.lesson.done,"wheel-free quick, retract, step and check")
		trial(4)
		tap(7)
		run_ticks(45)
		tap(6)
		run_ticks(90)
		tap(7)
		run_ticks(95)
		tap(6)
		run_ticks(146)
		tap(7)
		run_ticks(31)
		tap(7)
		run_ticks(7)
		check(app.lesson.phase==3,"wheel-free early release, full release and feint")
		# With nothing holding blades together, a parry has to move into the
		# thrust firmly enough to turn it aside.
		key(5)
		steer(-.35,0)
		key(5,false)
		run_ticks(430)
		check(app.lesson.done,"intercept prepared attempt")
		# A body hit during the return used to count as the next block.
		trial(5)
		key(5)
		steer(-.7875,0)
		key(5,false)
		run_ticks(413)
		key(5)
		steer(.1625,0)
		key(5,false)
		tap(6)
		run_ticks(905)
		check(not app.lesson.done and app.state.p[slot].hp<100,"taking a hit never passes the next interception")
		trial(5)
		key(5)
		steer(-.2625,0)
		key(5,false)
		long_frame(1)
		run_ticks(412)
		var first_catch=app.state.p[1-slot].intercepted
		check(app.lesson.phase==1 and first_catch>0,"first interception completes before manual answer")
		key(5)
		steer(.05,0)
		key(5,false)
		tap(6)
		long_frame(1)
		run_ticks(254)
		check(app.lesson.phase==2 and app.state.p[slot].launch>first_catch,"manual answer before partner repeats")
		# From profile 22 the wrist turns the edge into a quick move and back,
		# which slides a blade off one it lies on. So parry his next thrust
		# when it comes, rather than leave the blade on his from before.
		var waited=0
		while app.state.p[1-slot].act!=3 and waited<600:
			run_ticks(1)
			waited+=1
		key(5)
		steer(-.1625,0)
		key(5,false)
		long_frame(1)
		run_ticks(maxi(649-waited,300))
		check(app.lesson.done and app.state.p[1-slot].intercepted>first_catch and app.state.p[slot].hp==100,"two separate interceptions without being hit")
		trial(0,1)
		steer(-.42,0)
		steer(.48,0)
		long_frame(80)
		check(app.lesson.phase==2,"flick retains its direction after reversal and recovery in one frame")
		trial(3)
		tap(6)
		long_frame(90)
		check(app.lesson.phase==1,"peak extension between rendered frames")
		tap(6)
		tap(7)
		long_frame(60)
		check(app.lesson.phase==2,"early retract in the same frame")
		trial(3,1)
		tap(6)
		long_frame(35)
		tap(7)
		long_frame(64)
		check(app.lesson.phase==2,"retract still accepted late in the slower extension")
		trial(3,2)
		tap(8)
		long_frame(65)
		check(app.lesson.phase==2,"slower step stays open to a late check")
		tap(2)
		long_frame(125)
		check(app.lesson.phase==2 and app.state.p[slot].check>=app.state.p[slot].launch,"a late check cannot count as a completed step")
		trial(4)
		tap(7)
		tap(6)
		long_frame(60)
		check(app.lesson.phase==1,"short draw and release in one frame")
		trial(4,2)
		tap(7)
		tap(7)
		long_frame(40)
		check(app.lesson.phase==3,"feint does not need a rendered draw")
		trial(3,1)
		tap(6)
		run_ticks(90)
		app.open_review()
		app.seek(48)
		app.click("take")
		run_ticks(52)
		check(app.lesson.phase==1 and app.lesson.entry==48,"takeover ignores actions from before the branch")
		for actor in app.stage.fighters:
			var q=app.state.p[actor.who]
			var free=actor.arms[1][2]
			var real_hand=app.stage.geom.vec(q.rig[4])
			check(actor.arms[0][2].position.distance_to(real_hand)<.00001 and actor.blade.position.distance_to(real_hand)<.006,"hand follows the physical grip")
			check(free.position.distance_to(app.stage.geom.vec(q.rig[10]))<.00001,"free hand follows the simulated arm")
			var forward=-actor.root.basis.z
			check((free.position-actor.chest.global_position).dot(forward)>.09,"free hand in front of the chest")
		app.stage.view(app.state,4,slot)
		var me=app.stage.fighters[slot]
		check(me.arms[0][2].is_visible_in_tree() and me.arms[1][2].is_visible_in_tree(),"both hands present in first person")
		trial(6)
		key(5)
		steer(.245,-.3175)
		key(5,false)
		tap(7)
		run_ticks(120)
		tap(6)
		run_ticks(84)
		check(app.lesson.phase==1 and app.state.finish<0 and app.state.t>200 and not app.state.pause and app.state.marks.size()>0,"surviving a hit keeps the duel running")
		if app.state.marks.size():
			var event=app.state.marks[0]
			app.open_review()
			app.seek(0)
			app.seek(event.t)
			var mark=app.stage.injuries.active[event.id].patch
			# The marker sits where the blade's line meets the drawn skin, a few
			# centimetres at most from the simulation's capsule.
			check(mark.global_position.distance_to(app.stage.geom.vec(event.pos))<.06,"impact marker after reverse seek")
			app.back()
			run_ticks(196)
			check(app.lesson.phase==1 and app.state.t>390 and app.state.p[1-slot].hp<100,"damage persists through recovery")
		# Let the partner finish getting up before trying the next action.
		for t in 350:
			if not app.state.p[1-slot].down:
				break
			run_ticks(4)
		var standing=app.state.p[1-slot]
		# Back on loaded feet, or held up on his knees if it was that bad.
		check(((not standing.down and standing.support>0 and standing.sole_load>0) or standing.kneel>.9) and standing.hp<100 and not app.lesson.done,"lesson 7 recovery to the feet or the knees")
		# Nothing ends on a single blow. Keep pressing until the loss does.
		var blows=app.state.marks.size()
		for t in 60:
			if app.state.finish>=0:
				break
			key(1)
			run_ticks(60)
			key(1,false)
			tap(8 if t%2 else 6)
			run_ticks(90)
			tap(7)
			run_ticks(90)
			tap(7)
			run_ticks(20)
		check(app.lesson.done and app.state.winner==slot and app.state.reason==6 and app.state.marks.size()>=blows,"lesson 7 continues in place until the partner bleeds out")
		run_ticks(660)
		check(app.state.p[1-slot].limp and not app.state.p[1-slot].attached and app.state.p[1-slot].rig[1][1]<.58,"defeated character falls and releases the grip")
		# Never thrusting loses the duel. Then retry and win it.
		var lost=not finish_lesson(7,0,1300,324) and app.state.winner==1-slot
		app.live_action(10)
		check(lost and not app.lesson.done and app.state.t==0 and app.state.finish<0 and app.game_seed==1300,"lesson 8 loss and retry in slot %d" % slot)
		# Thrusting 60 ticks into each cycle wins from either side. From profile
		# 22, 120 lost in slot 1.
		var win=finish_lesson(7,0,1300,60)
		check(win,"lesson 8 win in slot %d" % slot)
		app.start("practice")
		run_ticks(297)
		app.open_review()
		app.seek(222)
		var before=JSON.stringify(app.state)
		app.seek(124)
		app.seek(222)
		check(JSON.stringify(app.state)==before,"reverse seek")
		app.click("take")
		run_ticks(3)
		check(app.state.t==225 and app.state.end==225,"practice takeover")
	print("Checks ",count," failed ",failed)
	quit(int(failed>0))
