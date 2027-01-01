extends RefCounted
# A hand that holds a handle. The simulation moves the four fingers as one, and the thumb by itself; where he has his sword
# they are laid round its handle here instead, each joint of each finger closed until it touches, and the thumb along the
# handle toward the guard. All of it is reckoned in the hand's own frame, from the middle of the hand as it hangs at rest.
# (For a figure that is one skin: view/figure.gd. His bones are followed by these: BONES of them.)
const BONES=15           # Three to each finger, from the forefinger to the little one, and three to the thumb.
const KNUCKLE=.785       # How high the joints of the fingers are, at rest,
const MIDDLE=.748
const LAST=.723
const ENDS=[.698,.692,.694,.704]
const THUMB=[Vector3(.182,.868,-.020),Vector3(.179,.848,-.038),Vector3(.175,.817,-.056),Vector3(.172,.786,-.070)]
const ACROSS=.185
const STOUT=.0098        # How thick a finger is, its glove and all: half of it.
# How far each joint closes, rad.
const CLOSES=[1.50,1.85,1.20]

static func beside(k): return -.030+.019*k

# Where each bone hangs at rest, for the skin.
static func rests():
	var r=[]
	for k in 4:
		for y in [KNUCKLE,MIDDLE,LAST]: r.append(Vector3(ACROSS,y,beside(k)))
	for k in 3: r.append(THUMB[k])
	return r

var known={}             # The postures already found, by how the handle lies.
var has=0.               # How far his fingers are closed on it, 0..1.
var turns=[]             # Of each bone, as it is now.

# How near a piece of a finger comes to the handle's middle line.
static func near(a:Vector3,b:Vector3,on:Vector3,way:Vector3):
	var p=a-on
	var d=b-a
	p-=way*p.dot(way)
	d-=way*d.dot(way)
	var t=clampf(-p.dot(d)/maxf(d.length_squared(),1e-9),0.,1.)
	return (p+d*t).length()

# The handle: a place on it, the way toward the point, and how thick it is; in the hand's frame, from its middle at `centre`.
# `guard`: how far before that place the guard begins: nothing of him goes through it.
func closed(centre:Vector3,on:Vector3,way:Vector3,thick:float,guard:float):
	var key=Vector3i(roundi(way.x*50.),roundi(way.y*50.),roundi(way.z*50.))
	if known.has(key): return known[key]
	var res=[]
	var touch=thick+STOUT
	# (The more the handle lies along them, the more they are spread across it, or they would point down the blade.)
	var slants=atan2(-way.z,-way.y)
	var spread=clampf(1.02-slants,0.,.62)
	for k in 4:
		var p=Vector3(ACROSS,KNUCKLE,beside(k))-centre
		var long=[KNUCKLE-MIDDLE,MIDDLE-LAST,LAST-ENDS[k]]
		# (They lie a little aslant over it, as it does in them.)
		var lean=Basis(Vector3.RIGHT,clampf(.10*(1.5-k),-.2,.2)-spread)
		var bent=0.
		for j in 3:
			var end=func(a): return p+lean*Vector3(-sin(a),-cos(a),0)*long[j]
			var from=maxf(bent-.25,0.)
			var to=bent+CLOSES[j]
			var at=to
			var steps=14
			# So far it has to close to stay behind the guard.
			while from<to-.05 and (end.call(from)-on).dot(way)>guard-STOUT: from+=.05
			at=to
			for s in steps+1:
				var a=lerpf(from,to,float(s)/steps)
				if near(p,end.call(a),on,way)<touch:
					# (Here it touches: no farther.)
					var low=maxf(a-(to-from)/steps,from)
					var high=a
					for n in 5:
						var mid=(low+high)*.5
						if near(p,end.call(mid),on,way)<touch: high=mid
						else: low=mid
					at=low
					break
			# (One that closes on nothing is not clenched: it lies beside the rest.)
			if at==to: at=bent+CLOSES[j]*[.90,.95,.60][j]
			res.append(Basis(Quaternion(lean))*Basis(Vector3(0,0,1),-at))
			p=end.call(at)
			bent=at
	# The thumb goes over the handle on the side away from the fingers' ends, and lies along it with its ball.
	var up=(Vector3(0,0,-1)-way*way.dot(Vector3(0,0,-1))).normalized()
	if up.length()<.5: up=Vector3.UP
	var out=(up*.80+Vector3(-.60,0,0)).normalized()
	out=(out-way*out.dot(way)).normalized()
	var joints=[]
	for p in THUMB: joints.append(p-centre)
	var long=[joints[0].distance_to(joints[1]),joints[1].distance_to(joints[2]),joints[2].distance_to(joints[3])]
	var was=[]
	for j in 3: was.append((joints[j+1]-joints[j]).normalized())
	var aim=on+way*minf(.034,guard-.012)+out*(thick+.0085)
	# (Its first joint hardly moves; bent out over the handle to begin with, it does not go through it.)
	joints[1]=joints[0]+(was[0]+out*.25).normalized()*long[0]
	joints[2]=joints[1]+((aim-joints[1]).normalized()+out*.55).normalized()*long[1]
	joints[3]=joints[2]+(aim-joints[2]).normalized()*long[2]
	for n in 10:
		joints[3]=aim
		joints[2]=joints[3]+(joints[2]-joints[3]).normalized()*long[2]
		joints[2]=joints[1]+(joints[2]-joints[1]).normalized()*long[1]
		joints[3]=joints[2]+(aim-joints[2]).normalized()*long[2]
	for j in 3: res.append(Basis(Quaternion(was[j],(joints[j+1]-joints[j]).normalized())))
	if known.size()>400: known.clear()
	known[key]=res
	return res

# Of each bone where it is now, in the world. `parts`: his own, of hand, fingers, tips, thumb and its tip; `handle`: as for
# closed(), in the world, or null when he has nothing in his hand.
func lie(parts:Array,centre:Vector3,handle,dt:float):
	var hand=parts[0].global_transform
	has=move_toward(has,1. if handle!=null else 0.,dt*7.) if dt>0. else 1. if handle!=null else 0.
	var back=hand.basis.inverse()
	var loose=[]
	for k in 4: loose.append_array([back*parts[1].global_transform.basis,back*parts[2].global_transform.basis,back*parts[2].global_transform.basis])
	loose.append_array([Basis.IDENTITY,back*parts[3].global_transform.basis,back*parts[4].global_transform.basis])
	if handle!=null: turns=closed(centre,hand.affine_inverse()*handle[0],(back*handle[1]).normalized(),handle[2],handle[3])
	var res=[]
	var at=rests()
	var h=smoothstep(0.,1.,has)
	for i in BONES:
		var b=loose[i]
		if h>0. and turns.size()==BONES: b=turns[i] if h>=1. else Basis(Quaternion(loose[i].orthonormalized()).slerp(Quaternion(turns[i].orthonormalized()),h))
		var from=at[i]-centre
		if i%3!=0:
			# It hangs on the one before it.
			from=res[i-1][1]+res[i-1][0]*(at[i]-at[i-1])
		res.append([b,from])
	var placed=[]
	for r in res: placed.append(hand*Transform3D(r[0],r[1]))
	return placed
