extends RefCounted
# The blood on a man himself, beside his wounds: where it has spattered him, and the way it ran from each wound. Both
# stay where they are on him, however he moves. (The figures hold one each: view/figure.gd, view/uniformed.gd.)
const MOST=16
var spots=[]             # [the part, where on it, how wide, how thick]
var ways={}              # Of each wound: which way it runs, as the part lies.

func clear():
	spots=[]
	ways={}

func spot(seg:int,frame:Transform3D,at:Vector3,wide:float,much:float):
	var local=frame.affine_inverse()*at
	# What falls where there is some already makes that more, and wider.
	for s in spots:
		if s[0]==seg and s[1].distance_to(local)<maxf(s[2]*.5,.045):
			s[1]=s[1].lerp(local,.15)
			s[2]=minf(s[2]+wide*.12,.20)
			s[3]=minf(s[3]+much*.28,.95)
			return
	if spots.size()>=MOST:
		var least=0
		for i in MOST:
			if spots[i][2]*spots[i][3]<spots[least][2]*spots[least][3]: least=i
		if spots[least][2]*spots[least][3]>wide*much: return
		spots.remove_at(least)
	spots.append([seg,local,wide,much])

# For the shader: where they all are, on him as he is at rest. (So an arm that passes before the chest does not take them on.)
func told(man):
	var at=PackedVector4Array()
	var much=PackedFloat32Array()
	for s in spots:
		var p=man.centres[s[0]]+s[1]
		at.append(Vector4(p.x,p.y,p.z,s[2]))
		much.append(s[3])
	while at.size()<MOST:
		at.append(Vector4(0,-99,0,.01))
		much.append(0.)
	return [at,much]

func send(m,now_told):
	m.set_shader_parameter("spots",spots.size())
	if spots.is_empty(): return
	m.set_shader_parameter("spot_at",now_told[0])
	m.set_shader_parameter("spot_much",now_told[1])

# Which way it runs from that wound: down, as he stood when he got it, and after that only slowly another way.
func way(wound:int,frame:Transform3D,wet:float):
	var down=(frame.basis.inverse()*Vector3.DOWN).normalized()
	ways[wound]=ways[wound].lerp(down,.006*wet).normalized() if ways.has(wound) else down
	return (frame.basis*ways[wound]).normalized()
