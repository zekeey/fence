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

func trial(i,phase=0):
	app.lesson.lesson=i
	app.start("tutorial",phase,false)
	app.advance(1)

func finish_lesson(id,phase,seed_value):
	app.game_seed=seed_value
	app.lesson.lesson=id
	app.start("tutorial",phase,false,true)
	for tick in 5200:
		if app.lesson.done or app.lesson.phase!=phase or app.state.finish>=0:
			break
		if app.state.age==1:
			key(1)
			key(5)
			steer(.275,-.3)
			key(5,false)
		if int(app.state.age)%300==100:
			tap(7)
		if int(app.state.age)%300==202:
			tap(6)
		app.advance(1)
		if app.state.pause>0:
			key(1,false)
			app.advance(mini(235,int(app.state.pause)))
	key(1,false)
	check(app.lesson.done or app.lesson.phase!=phase,"lesson %d trial %d seed %d" % [id+1,phase+1,seed_value])

func begin():
	app=load("res://main.tscn").instantiate()
	root.add_child(app)
	app.set_process(false)
	app.test=self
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
			steer(.003,.009)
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
		run_ticks(145)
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
		key(5)
		steer(-.7875,0)
		key(5,false)
		run_ticks(430)
		check(app.lesson.done,"intercept prepared attempt")
		trial(5)
		key(5)
		steer(-.7875,0)
		key(5,false)
		run_ticks(325)
		print("manual phase ",app.lesson.phase)
		key(5)
		steer(.1625,0)
		key(5,false)
		tap(6)
		run_ticks(905)
		check(app.lesson.done,"manual answer and second interception")
		finish_lesson(6,0,1310+slot)
		finish_lesson(6,1,1310)
		finish_lesson(7,0,1310)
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
