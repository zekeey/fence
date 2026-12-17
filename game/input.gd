extends RefCounted
const LABELS=["Aim","Advance","Retreat / check","Move left","Move right","Fine steering","Thrust","Draw / pull free","Lunge","Camera","Reset","Slow motion","Single tick","Review","Show HUD","Pause","Inspect","Swap sides","Retry","Next lesson","Previous lesson"]
var codes=[0,KEY_W,KEY_S,KEY_A,KEY_D,-1,KEY_E,KEY_Q,-2,KEY_C,KEY_R,KEY_T,KEY_PERIOD,KEY_V,KEY_H,KEY_ESCAPE,KEY_F,KEY_X,KEY_Z,KEY_RIGHT,KEY_LEFT]
var queue=[]
var sensitivity=1.0
var flip=false
var seq=0
var down={}
var slot=0
var start=0
var needs_release={}

func label(i):
	if codes[i]==0:
		return "Mouse"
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

func ingest(e):
	var a=action(e)
	if a==0:
		send(0,e.screen_relative.x*.004*sensitivity,-e.screen_relative.y*.004*sensitivity)
	elif a>0 and a<=8:
		if code(e) in [-4,-5]:
			if e.pressed:
				send(a,1.,0.,1)
		elif e.pressed:
			if not down.has(a) and not needs_release.has(a):
				down[a]=true
				send(a)
		else:
			down.erase(a)
			needs_release.erase(a)
			send(a,0.)
	elif a>8 and e.pressed:
		return a
	return -1

func flush():
	for a in down:
		needs_release[a]=true
	down.clear()
	queue.clear()
	start=Time.get_ticks_usec()
	send(9)

func pack(steps):
	var now=Time.get_ticks_usec()
	var msg="A %d %d" % [steps,queue.size()]
	for c in queue:
		var ofs=clampi(int(steps*float(c[0]-start)/maxi(1,now-start)),0,steps-1)
		msg+=" %d %d %d %d %.9f %.9f %d" % [ofs,c[1],c[2],c[3],c[4],c[5],c[6]]
	queue.clear()
	start=now
	return msg
