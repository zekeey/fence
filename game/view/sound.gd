extends Node
# Sounds made from nothing but arithmetic: steel, flesh, a swing, a fall.
const RATE=24000
var channels=[]
var volume=.6
var bank={}              # The richer sounds, by name,
var voices               # and the one player they all go through, each voice as loud as it is told.
var offs={}              # The tap between two beats, by how long it waits, in steps of 5 ms.
var off_beat             # The tap itself, before any wait is put in front of it.

func waveform(which):
	var wave=AudioStreamWAV.new()
	wave.format=AudioStreamWAV.FORMAT_16_BITS
	wave.mix_rate=24000
	var frames=[13200,7200,8300,7000,5200,1500,9600][which]
	var data=PackedByteArray()
	data.resize(2*frames)
	var rng=RandomNumberGenerator.new()
	rng.seed=6231+which
	var noise=0.
	for i in frames:
		var t=i/24000.
		var r=rng.randf_range(-1,1)
		var high=r-noise
		noise=lerpf(noise,r,.28)
		var value=0.
		match which:
			0: value=(.23*sin(8390*t)+.17*sin(15403*t)+.11*sin(22264*t)+.18*sin(6608*t))*exp(-10*t)+.42*high*exp(-74*t)
			1: value=noise*.5*pow(sin(i*PI/frames),2)
			2: value=(.81*noise+.4*sin(653.*t-460.*t*t))*exp(-17.*t)
			3: value=(.7*noise+.5*sin(300.*t))*exp(-14.*t)
			# A drum, a rattle and a bell: the beat, and a hit that was aimed.
			4: value=.95*sin(330.*t+34.*(1.-exp(-26.*t)))*exp(-15.*t)
			5: value=.5*high*exp(-90.*t)
			6: value=(.42*sin(8294.*t)+.26*sin(16588.*t)+.14*sin(22890.*t))*exp(-9.*t)
		data.encode_s16(i*2,int(clampf(value,-1.,1.)*31000))
	wave.data=data
	return wave

func _ready():
	for i in 7:
		var a=AudioStreamPlayer.new()
		a.stream=waveform(i)
		a.max_polyphony=4
		add_child(a)
		channels.append(a)
	voices=AudioStreamPlayer.new()
	voices.stream=AudioStreamPolyphonic.new()
	voices.stream.polyphony=40
	add_child(voices)
	voices.play()
	make()

func stop():
	voices.stop()
	for channel in channels: channel.stop()

func tone(i,gain,pitch=1.):
	if volume>.001 and gain>.01:
		channels[i].volume_db=linear_to_db(volume*gain)
		channels[i].pitch_scale=(randf_range(.92,1.08) if i<4 else 1.)*pitch
		channels[i].play()

# ---- What the fight sounds like. ----
# One voice, as loud and as high as told.
func say(name,gain,pitch=1.):
	if volume>.001 and gain>.004:
		voices.get_stream_playback().play_stream(bank[name] if name is String else name,0.,linear_to_db(volume*gain),pitch)

func near(pitch,by=.05):
	return pitch*randf_range(1.-by,1.+by)

# The air, loudest .15 s after it is called. kind: 0 sabre, 1 epee, 2 rapier; hard: 0 .. 1, or a little more.
func swing(kind:int,hard:float):
	hard=clampf(hard,0.,1.6)
	say(["swing0","swing1","swing2"][kind],.20+.42*hard,near(.95+.06*hard,.03))
	# Thrown with the whole body there is weight under it.
	say("gust",.42*smoothstep(.6,1.4,hard)*(.5 if kind==1 else 1.),near(1.,.03))

# Steel on steel. strength: under 1 a touch, 1.4 blocked, 2.6 a perfect parry.
func clash(kind_a:int,kind_b:int,strength:float):
	var full=minf(pow(maxf(strength,0.)/2.6,.8),1.12)
	say("bite",.10+.46*full,near(1.))
	say("ring%d" % kind_a,.08+.40*full,near(1.,.025))
	say("ring%d" % kind_b,.06+.28*full,near(1.06 if kind_a==kind_b else 1.,.025))
	say("knock",.26*smoothstep(.3,.9,full),near(1.))

# A blow that goes home. strength: 0 .. 1, or a little more.
func hit(point:bool,strength:float):
	var full=clampf(strength,0.,1.3)
	say("stab" if point else "chop",.26+.44*full,near(1.08-.10*full))
	say("weight",.42*smoothstep(.15,1.,full)*(.7 if point else 1.),near(1.))

# Blood that comes under pressure: a short wet hiss. strength: 0 .. 1.5.
func spurt(strength:float):
	say("spurt",.05+.13*clampf(strength,0.,1.5),near(1.08-.12*strength,.08))

# A foot on the stones: 0 set down .. 1 stamped.
func foot(strength:float):
	var full=clampf(strength,0.,1.3)
	say("tap",.11+.22*full,near(1.1-.12*full,.08))
	say("stamp",.55*smoothstep(.25,1.,full),near(1.,.05))

# The pulse of the fight, called on each beat. heat: 0 .. 1; period: from this beat to the next, s.
# A heart alone; at .3 a skin drum with it; at .6 a dry tap between the beats; at .85 a low string.
func beat(heat:float,count:int,period:float=.55):
	heat=clampf(heat,0.,1.)
	var first=posmod(count,4)==0
	var loud=1.3 if first else .92
	say("heart",(.12+.06*heat)*loud)
	var drum=smoothstep(.14,.36,heat)
	say("drum",(.09+.10*heat)*drum*loud,.90 if first else 1.)
	var between=smoothstep(.44,.66,heat)
	if between>0.: say(waiting(period*.5),(.05+.06*heat)*between)
	var low=smoothstep(.70,.88,heat)
	if first:
		say("deep",.11*smoothstep(.3,.8,heat))
		say("string",.13*low)

# The tap with a silence before it, so that it comes on the sample and not on the frame.
func waiting(wait):
	var step=clampi(roundi(wait*200.),20,80)
	if not offs.has(step):
		var data=PackedByteArray()
		data.resize(step*RATE/200*2)
		data.append_array(off_beat)
		offs[step]=wave(data)
	return offs[step]

# ---- How they are made. ----
func wave(data):
	var w=AudioStreamWAV.new()
	w.format=AudioStreamWAV.FORMAT_16_BITS
	w.mix_rate=RATE
	w.data=data
	return w

# As bytes: brought to full height, and let down softly at the end.
func bytes(s:PackedFloat32Array):
	var top:float=.0001
	for v in s: top=maxf(top,absf(v))
	var data=PackedByteArray()
	var n:int=s.size()
	data.resize(2*n)
	var up:float=30000./top
	for i in n:
		data.encode_s16(i*2,int(s[i]*up*minf(1.,(n-i)/480.)))
	return data

func keep(name,s):
	bank[name]=wave(bytes(s))

func make():
	# How wide the air is torn, where its pitch lies at rest and at full speed, how quickly it comes and goes.
	keep("swing0",air(.42,320.,1250.,.85,.055,.075,.35))
	keep("swing1",air(.27,1500.,4300.,.34,.036,.034,.10))
	keep("swing2",air(.48,190.,640.,.55,.062,.095,.55))
	keep("gust",air(.44,70.,230.,.70,.060,.085,.0))
	# Blades ring in tones that do not agree: [Hz, how loud, how fast it dies, 1/s].
	keep("ring0",ring(.80,[[1180.,.8,9.],[2630.,1.,11.],[4170.,.7,16.],[6150.,.45,24.],[8300.,.25,36.]]))
	keep("ring1",ring(.60,[[1910.,.6,12.],[3720.,1.,13.],[5480.,.8,18.],[7650.,.5,27.],[9900.,.3,40.]]))
	keep("ring2",ring(1.05,[[765.,.9,6.5],[1740.,1.,7.5],[3080.,.7,10.],[4890.,.45,16.],[7120.,.3,26.]]))
	keep("bite",bite())
	# A blow: how long; its pitch as it lands, where that falls to, how fast; how fast it dies;
	# then what is rough in it: how much, how dull (0..1), how fast that dies; and how soon it is there, s.
	keep("knock",thump(.16,420.,170.,60.,34.,.35,.35,60.,.0008))
	keep("chop",thump(.30,210.,86.,34.,20.,3.2,.42,27.,.003))
	keep("stab",thump(.22,330.,120.,55.,30.,2.1,.62,58.,.0012))
	keep("weight",thump(.34,120.,46.,22.,12.,.22,.06,26.,.004))
	keep("tap",thump(.10,260.,150.,60.,60.,2.4,.55,85.,.0008))
	keep("stamp",thump(.26,150.,62.,40.,20.,2.2,.34,42.,.0015))
	keep("spurt",spray(.62))
	var heart=thump(.36,104.,64.,20.,16.,.25,.05,30.,.008)
	var second=thump(.20,122.,78.,20.,26.,.2,.05,30.,.008)
	var after=int(.135*RATE)
	for i in second.size(): heart[after+i]+=.5*second[i]
	keep("heart",heart)
	keep("drum",thump(.34,190.,104.,38.,16.,.9,.16,44.,.002))
	keep("deep",thump(.60,100.,52.,14.,7.,.5,.07,20.,.004))
	off_beat=bytes(thump(.12,420.,300.,60.,52.,.9,.40,90.,.001))
	keep("string",string(1.9,73.4))

# Noise through a gap that opens as the blade gains speed, and closes again.
func air(secs:float,rest:float,fast:float,wide:float,comes:float,goes:float,hum:float) -> PackedFloat32Array:
	var rng=RandomNumberGenerator.new()
	rng.seed=771
	var n:int=int(secs*RATE)
	var out=PackedFloat32Array()
	out.resize(n)
	var low:float=0.
	var mid:float=0.
	var turn:float=0.
	for i in n:
		var t:float=float(i)/RATE-.15
		var far:float=t/(comes if t<0. else goes)
		var speed:float=exp(-far*far)
		var f:float=rest+(fast-rest)*speed
		var k:float=2.*sin(PI*f/RATE)
		low+=k*mid
		mid+=k*(rng.randf_range(-1.,1.)-low-wide*mid)
		turn+=TAU*f*.42/RATE
		out[i]=(mid+hum*.55*sin(turn)*speed)*speed*sqrt(speed)*minf(1.,i/120.)
	return out

func ring(secs:float,tones:Array) -> PackedFloat32Array:
	var n:int=int(secs*RATE)
	var out=PackedFloat32Array()
	out.resize(n)
	for tone_now in tones:
		# Each is two that lie close, and so shimmers.
		for twin in 2:
			var w:float=TAU*tone_now[0]*(1.0047 if twin else 1.)/RATE
			var die:float=exp(-tone_now[2]*(1.2 if twin else 1.)/RATE)
			var a:float=2.*die*cos(w)
			var b:float=die*die
			var one:float=0.
			var two:float=-sin(w)/die*tone_now[1]*(.6 if twin else 1.)
			for i in n:
				var now:float=a*one-b*two
				two=one
				one=now
				out[i]+=now
	return out

# The first instant: a crack, then the edges grating over each other.
func bite() -> PackedFloat32Array:
	var rng=RandomNumberGenerator.new()
	rng.seed=90
	var n:int=int(.17*RATE)
	var out=PackedFloat32Array()
	out.resize(n)
	var dull:float=0.
	for i in n:
		var t:float=float(i)/RATE
		var r:float=rng.randf_range(-1.,1.)
		dull=lerpf(dull,r,.45)
		out[i]=(r-dull)*(exp(-210.*t)+.34*exp(-30.*t)*(.55+.45*sin(TAU*118.*t)))+.6*dull*exp(-120.*t)
	return out

func thump(secs:float,high:float,low:float,falls:float,dies:float,rough:float,dull:float,rough_dies:float,comes:float) -> PackedFloat32Array:
	var rng=RandomNumberGenerator.new()
	rng.seed=int(high*7.+low)
	var n:int=int(secs*RATE)
	var out=PackedFloat32Array()
	out.resize(n)
	var turn:float=0.
	var soft:float=0.
	for i in n:
		var t:float=float(i)/RATE
		turn+=TAU*(low+(high-low)*exp(-falls*t))/RATE
		soft=lerpf(soft,rng.randf_range(-1.,1.),dull)
		# (Pressed a little flat, which gives the low ones overtones a small loudspeaker can play.)
		out[i]=(tanh(1.9*sin(turn)*exp(-dies*t))+rough*soft*exp(-rough_dies*t))*minf(1.,t/comes)
	return out

# Water under pressure against cloth: a hiss that sinks and breaks up into drops.
func spray(secs:float) -> PackedFloat32Array:
	var rng=RandomNumberGenerator.new()
	rng.seed=31
	var n:int=int(secs*RATE)
	var out=PackedFloat32Array()
	out.resize(n)
	var low:float=0.
	var mid:float=0.
	var flutter:float=0.
	for i in n:
		var t:float=float(i)/RATE
		var k:float=2.*sin(PI*(900.+2600.*exp(-5.*t))/RATE)
		low+=k*mid
		mid+=k*(rng.randf_range(-1.,1.)-low-.9*mid)
		if i%160==0: flutter=rng.randf()
		out[i]=mid*minf(1.,t/.012)*exp(-5.5*t)*lerpf(1.,flutter*1.6,clampf(t*3.,0.,.85))
	return out

# One low string under a slow bow.
func string(secs:float,pitch:float) -> PackedFloat32Array:
	var rng=RandomNumberGenerator.new()
	rng.seed=12
	var n:int=int(secs*RATE)
	var out=PackedFloat32Array()
	out.resize(n)
	var a:float=0.
	var b:float=.3
	var one:float=0.
	var two:float=0.
	for i in n:
		var t:float=float(i)/RATE
		a=fposmod(a+pitch/RATE,1.)
		b=fposmod(b+pitch*1.0035/RATE,1.)
		one=lerpf(one,a+b-1.+.25*rng.randf_range(-1.,1.),.11)
		two=lerpf(two,one,.13)
		out[i]=two*minf(1.,t/.09)*exp(-1.7*t)
	return out
