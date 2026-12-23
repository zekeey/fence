extends Node
# Sounds made from nothing but arithmetic: steel, flesh, a swing, a fall.
var channels=[]
var volume=.6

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

func tone(i,gain,pitch=1.):
	if volume>.001 and gain>.01:
		channels[i].volume_db=linear_to_db(volume*gain)
		channels[i].pitch_scale=(randf_range(.92,1.08) if i<4 else 1.)*pitch
		channels[i].play()
