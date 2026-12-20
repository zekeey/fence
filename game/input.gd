extends RefCounted
const Strike=preload("res://strike.gd")
const LABELS=["Aim","Advance","Retreat / check","Move left","Move right","Fine steering","Thrust","Draw / pull free","Lunge","Camera","Reset","Slow motion","Single tick","Review","Show HUD","Pause","Inspect","Swap sides","Retry","Next lesson","Previous lesson","Lean left","Lean right"]
const DEFAULTS=[0,KEY_W,KEY_S,KEY_A,KEY_D,-1,KEY_F,KEY_R,-2,KEY_C,KEY_BACKSPACE,KEY_T,KEY_PERIOD,KEY_V,KEY_H,KEY_ESCAPE,KEY_I,KEY_X,KEY_Z,KEY_RIGHT,KEY_LEFT,KEY_Q,KEY_E]
var codes=DEFAULTS.duplicate()
# Lean left and right are actions 21 and 22, commands 11 and 12.
const LEAN=21
var queue=[]
var sensitivity=1.0
var flip=false
# Classic sends the mouse to the simulation as it comes. Deliberate and Point
# go through `strike.gd`. Tutorials always use the classic controls.
const CLASSIC=0
const DELIBERATE=1
const POINT=2
var scheme=POINT
# How far the point travels for a movement of the mouse or finger, so that a
# small trackpad can still make a full stroke.
var travel=1.0
var planning=false
var strike=Strike.new()
var seq=0
var down={}
var slot=0
var start=0
var needs_release={}

# Profiles saved before leaning had Q and E on thrust and draw. Move those to
# the new keys if they were never changed, and add the two lean keys.
func upgrade():
	if codes.size()>=DEFAULTS.size():
		return
	var old=[KEY_E,KEY_Q,KEY_R,KEY_F]
	var now=[KEY_F,KEY_R,KEY_BACKSPACE,KEY_I]
	if [codes[6],codes[7],codes[10],codes[16]]==old:
		for k in 4:
			codes[[6,7,10,16][k]]=now[k]
	for i in range(codes.size(),DEFAULTS.size()):
		codes.append(DEFAULTS[i] if codes.find(DEFAULTS[i])<0 else KEY_NONE)

# The scheme in force for a page. Tutorials teach the classic controls.
func choose(tutorial):
	planning=scheme!=CLASSIC and not tutorial
	strike.use(planning and scheme==POINT)

func label(i):
	if codes[i]==0:
		return "Mouse" if i==0 else "None"
	if codes[i]<0:
		return {1:"LMB",2:"RMB",3:"MMB",8:"Mouse 4",9:"Mouse 5"}.get(-codes[i],"Mouse %d" % -codes[i])
	return OS.get_keycode_string(codes[i])

func code(e):
	if e is InputEventKey:
		return e.keycode
	if e is InputEventMouseButton:
		return -e.button_index
	return 0

func action(e):
	if e is InputEventMouseMotion:
		return 0
	if e is InputEventKey and e.echo:
		return -1
	var k=code(e)
	if k in [-4,-5]:
		return 6 if (k==-4)!=flip else 7
	return codes.find(k) if k else -1

func send(k,x=1.,y=0.,wheel=0):
	seq+=1
	queue.append([Time.get_ticks_usec(),slot,seq,k,x,y,wheel])

func release_body(who):
	seq+=1
	queue.append([Time.get_ticks_usec(),who,seq,10,1.,0.,0])

func released(e):
	needs_release.erase(5 if is_strike(e) else action(e))

func is_strike(e):
	return action(e)==5 or (e is InputEventKey and e.keycode==KEY_SPACE and codes.find(KEY_SPACE)<0)

func strike_label():
	return "%s or Space" % ("left click" if codes[5]==-1 else label(5)) if codes.find(KEY_SPACE)<0 else label(5)

func ingest(e):
	if planning:
		if e is InputEventKey and e.echo:
			return -1
		if e is InputEventMouseMotion:
			strike.move(Vector2(e.screen_relative.x,-e.screen_relative.y)*.004*sensitivity*(travel if strike.point else 1.))
			return -1
		if is_strike(e):
			if e.pressed:
				if not needs_release.has(5):
					strike.press()
			else:
				needs_release.erase(5)
				# Shift held as it is let go makes a strong cut instead, in
				# the deliberate scheme.
				strike.release(e is InputEventWithModifiers and e.shift_pressed)
			return -1
		# Drawing back while a cut is planned calls it off.
		if action(e)==7 and e.pressed and strike.cancel():
			return -1
	var a=action(e)
	if a==0:
		send(0,e.screen_relative.x*.004*sensitivity,-e.screen_relative.y*.004*sensitivity)
	elif (a>0 and a<=8) or a>=LEAN:
		var k=a if a<=8 else a-LEAN+11
		if code(e) in [-4,-5]:
			if e.pressed:
				send(k,1.,0.,1)
		elif e.pressed:
			if not down.has(a) and not needs_release.has(a):
				down[a]=true
				send(k)
		else:
			down.erase(a)
			needs_release.erase(a)
			send(k,0.)
	elif a>8 and e.pressed:
		return a
	return -1

func flush():
	if planning and strike.holding:
		needs_release[5]=true
	strike.reset()
	for a in down:
		needs_release[a]=true
	down.clear()
	queue.clear()
	start=Time.get_ticks_usec()
	send(9)

func pack(steps):
	var now=Time.get_ticks_usec()
	var extra=strike.commands(steps) if planning else []
	var msg="A %d %d" % [steps,queue.size()+extra.size()]
	for c in queue:
		# A reset always comes first, whatever the clock says. Anything sent
		# after it must not be wiped by it.
		var ofs=0 if c[3]==9 else clampi(int(steps*float(c[0]-start)/maxi(1,now-start)),0,steps-1)
		msg+=" %d %d %d %d %.9f %.9f %d" % [ofs,c[1],c[2],c[3],c[4],c[5],c[6]]
	for c in extra:
		seq+=1
		msg+=" %d %d %d %d %.9f %.9f 0" % [c[0],slot,seq,c[1],c[2],c[3]]
	queue.clear()
	start=now
	return msg
