extends Node
var channels=[]
var volume=.63
var seen=0
var last_impact=0
var last_touch=0
var last_opening=-1
var last_action=[-1,-1]
var muted=false

func waveform(which):
	var wave=AudioStreamWAV.new()
	wave.format=AudioStreamWAV.FORMAT_16_BITS
	wave.mix_rate=24000
	var frames=[13200,4700,8300,6400,4100][which]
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
			0:
				value=(.23*sin(8390*t)+.17*sin(15403*t)+.11*sin(22264*t)+.18*sin(6608*t))*exp(-10*t)+.42*high*exp(-74*t)
			1:
				value=(.36*high+.23*sin(t*12650.))*sin(i*PI/frames)*(.48+.14*sin(t*135.))
			2:
				value=(.81*noise+.4*sin(653.*t-460.*t*t))*exp(-17.*t)
			3:
				value=noise*.47*pow(sin(i*PI/frames),3)
			4:
				value=(.47*noise+.1*sin(t*544.))*exp(-21.*t)
		data.encode_s16(i*2,int(clampf(value,-1.,1.)*31000))
	wave.data=data
	if which==1:
		wave.loop_mode=AudioStreamWAV.LOOP_FORWARD
		wave.loop_end=frames
	return wave

func _ready():
	for i in 5:
		var a=AudioStreamPlayer.new()
		add_child(a)
		a.stream=waveform(i)
		channels.append(a)

func hush():
	for a in channels:
		a.stop()

func tone(i,gain):
	if volume>.001 and not muted:
		channels[i].volume_db=linear_to_db(volume*gain)
		channels[i].play()

func update(s):
	if int(s.cues)>seen:
		tone(0,.68)
	seen=s.cues
	var count=s.marks.size()
	var opened=maxi(int(s.p[0].opened),int(s.p[1].opened))
	if count>last_impact:
		if s.marks[-1].injury==1:
			tone(4,.46)
		else:
			tone(2,.84)
	elif opened>last_opening and s.t-opened<24:
		tone(4,.54)
	elif s.touch_count>last_touch and s.t-s.touch<60:
		tone(4,.32)
	last_opening=opened
	last_touch=s.touch_count
	last_impact=count
	if s.bind and s.slide>.028 and s.pause==0 and s.finish<0 and volume>0 and not muted:
		if not channels[1].playing:
			tone(1,.2)
		channels[1].volume_db=linear_to_db(volume*minf(.24,s.slide*.14))
	else:
		channels[1].stop()
	for i in 2:
		if s.p[i].launch!=last_action[i] and s.p[i].launch>0:
			tone(3,.41)
		last_action[i]=s.p[i].launch
