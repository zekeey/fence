extends RefCounted
# A cape that hangs from the left shoulder, swings with him and lies over what is under it. It is five cords of
# seven knots, held apart by the cloth between them; the mesh hangs on the knots as on more parts of his body. For
# the eye only: it changes nothing in the duel. The other man's blade brushes it aside.
const CORDS=5
const KNOTS=7
const FIRST=29           # The knots come after the parts of the body among the bones.
# Where each cord is sewn on and how it hangs when he stands, in the reference pose, from the spine outward.
const TOP=[Vector3(.000,1.385,.114),Vector3(-.066,1.420,.112),Vector3(-.142,1.420,.088),Vector3(-.204,1.400,.050),Vector3(-.238,1.365,.004)]
const HEM=[Vector3(.025,.290,.180),Vector3(-.130,.400,.260),Vector3(-.295,.535,.280),Vector3(-.440,.680,.230),Vector3(-.520,.800,.110)]
const STEP=1./90.
const PASSES=3
# What it lies on: from which part's centre to which, how stout. (The arm, or it would hang through it.)
const BODY=[[0,2,.118],[21,22,.088],[22,23,.066],[25,26,.088],[26,27,.066],[14,15,.066],[15,16,.058]]
const OFF=.024           # How far the middle of the cloth stays from it, for the folds.

static func rest(j,i):
	var v=float(i)/(KNOTS-1)
	return TOP[j].lerp(HEM[j],v)+Vector3(-.018*j/4.,0,.030)*sin(PI*v)

# A knot as a bone: where it is, and which way the cloth lies there.
static func lie(at,j,i):
	var down=at[j*KNOTS+mini(i+1,KNOTS-1)]-at[j*KNOTS+maxi(i-1,0)]
	var along=at[mini(j+1,CORDS-1)*KNOTS+i]-at[maxi(j-1,0)*KNOTS+i]
	var y=-down.normalized() if down.length_squared()>1e-10 else Vector3.UP
	var x=along-y*along.dot(y)
	x=x.normalized() if x.length_squared()>1e-10 else y.cross(Vector3.FORWARD).normalized()
	return Transform3D(Basis(x,y,x.cross(y)),at[j*KNOTS+i])

static func rests():
	var at=PackedVector3Array()
	for j in CORDS:
		for i in KNOTS: at.append(rest(j,i))
	return at

# ---- The cloth itself, cut once (view/duellist.gd). ----
const WIDE=20
const LONG=14
static func cut(t,picture,outer,lining,_trim):
	var knots=rests()
	var frames=[]
	for j in CORDS:
		for i in KNOTS: frames.append(lie(knots,j,i))
	var rows=[]
	for a in LONG+1:
		var v=float(a)/LONG*(KNOTS-1)
		var i=mini(int(v),KNOTS-2)
		var fv=v-i
		var row=[]
		for b in WIDE+1:
			var u=float(b)/WIDE*(CORDS-1)
			var j=mini(int(u),CORDS-2)
			var fu=u-j
			var hold=[]
			var p=Vector3.ZERO
			var n=Vector3.ZERO
			for c in [[j,i,(1.-fu)*(1.-fv)],[j+1,i,fu*(1.-fv)],[j,i+1,(1.-fu)*fv],[j+1,i+1,fu*fv]]:
				if c[2]<=.0001: continue
				var k=c[0]*KNOTS+c[1]
				hold.append_array([FIRST+k,c[2]])
				p+=knots[k]*c[2]
				n+=frames[k].basis.z*c[2]
			# Folds, shallow at the shoulder and deep at the hem.
			var deep=lerpf(.004,.026,smoothstep(.05,.9,v/(KNOTS-1)))
			p-=n.normalized()*deep*cos(float(b)/WIDE*TAU*4.)
			row.append([p,picture.position+picture.size*Vector2(1.-float(b)/WIDE,float(a)/LONG),hold,n.normalized()])
		rows.append(row)
	t.panel("cape",rows,outer,func(a,b): return rows[a][b][3]*.005,lining)

# ---- How it hangs. ----
var at=PackedVector3Array()
var was=PackedVector3Array()
var down=[]              # How long each cord is between two knots,
var apart=[]             # and how far the cords lie from each other at each height.
var owed=0.
var blade=null           # The other man's: from its cross to its point, or null.
const BRUSH=.040

func _init():
	for j in CORDS: down.append(rest(j,0).distance_to(rest(j,KNOTS-1))/(KNOTS-1))
	for j in CORDS-1:
		for i in KNOTS: apart.append(rest(j,i).distance_to(rest(j+1,i)))

# parts: his parts as they are; centres: where they are in the reference pose. dt 0: he is only looked at.
func advance(parts,centres,dt):
	var chest=parts[2].transform*Transform3D(Basis.IDENTITY,-centres[2])
	var clav=parts[13].transform*Transform3D(Basis.IDENTITY,-centres[13])
	var pinned=[]
	for j in CORDS:
		for i in 2:
			var p=rest(j,i)
			pinned.append((chest*p).lerp(clav*p,[0.,.1,.5,.8,.9][j]))
	# (Set down anew, or gone a long way at once: it hangs as he does.)
	if at.is_empty() or at[0].distance_to(pinned[0])>.6:
		at=PackedVector3Array()
		for j in CORDS:
			for i in KNOTS: at.append(chest*rest(j,i))
		was=at.duplicate()
		owed=0.
	owed=minf(owed+dt,STEP*4.)
	var bars=[]
	for b in BODY: bars.append([parts[b[0]].position,parts[b[1]].position,b[2]])
	while owed>=STEP:
		owed-=STEP
		tick(pinned,bars,parts[2].transform.basis.z)
		if blade!=null: brushed()
	for j in CORDS: at[j*KNOTS]=pinned[j*2]

# What of the cloth the blade is in gives way to it.
func brushed():
	var a=blade[0]
	var b=blade[1]
	var near_=at[2*KNOTS+3]
	if Geometry3D.get_closest_point_to_segment(near_,a,b).distance_squared_to(near_)>.5: return
	for j in CORDS:
		for i in range(1,KNOTS-1):
			var k=j*KNOTS+i
			var on=Geometry3D.get_closest_points_between_segments(a,b,at[k],at[k+1])
			var d=on[1]-on[0]
			var l=d.length()
			if l>=BRUSH or l<1e-5: continue
			var u=clampf(at[k].distance_to(on[1])/maxf(at[k].distance_to(at[k+1]),1e-5),0.,1.)
			d*=(BRUSH-l)/l
			if i>1: at[k]+=d*(1.-u)
			at[k+1]+=d*u

func tick(pinned,bars,back):
	var fall=Vector3.DOWN*9.81*STEP*STEP
	for j in CORDS:
		for i in range(1,KNOTS):
			var k=j*KNOTS+i
			var p=at[k]
			at[k]=p+((p-was[k])*.965).limit_length(.09)+fall
			was[k]=p
		at[j*KNOTS]=pinned[j*2]
		# It is sewn to the collar some way down, and stands off from there.
		at[j*KNOTS+1]=at[j*KNOTS+1].lerp(pinned[j*2+1],.45)
	for turn in PASSES:
		for j in CORDS:
			var long=down[j]
			for i in range(1,KNOTS):
				var k=j*KNOTS+i
				var d=at[k]-at[k-1]
				var l=d.length()
				if l<1e-6: continue
				var give=d*((l-long)/l)
				if i==1: at[k]-=give
				else:
					at[k]-=give*.5
					at[k-1]+=give*.5
		for j in CORDS-1:
			for i in range(1,KNOTS):
				var k=j*KNOTS+i
				var d=at[k+KNOTS]-at[k]
				var l=d.length()
				# Cloth falls together easily, but not altogether, and never stretches.
				var want=apart[j*KNOTS+i]
				var give=l-want if l>want else (l-want*.78)*.6 if l<want*.78 else 0.
				if give==0. or l<1e-6: continue
				d*=give*.5/l
				at[k]+=d
				at[k+KNOTS]-=d
	for j in CORDS:
		for i in range(1,KNOTS):
			var k=j*KNOTS+i
			var p=at[k]
			for b in bars:
				var l=b[1]-b[0]
				var on=b[0]+l*clampf((p-b[0]).dot(l)/maxf(l.length_squared(),1e-6),0.,1.)
				var d=p-on
				var r=b[2]+OFF
				if d.length_squared()<r*r:
					# (Out by the back, if it has got to the middle of him.)
					var out=d.normalized() if d.length_squared()>1e-4 else back
					p=on+out*r
			if p.y<.02: p.y=.02
			if p!=at[k]:
				# Where it lies on him it drags.
				was[k]=was[k].lerp(p,.35)
				at[k]=p
