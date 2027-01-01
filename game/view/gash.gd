extends RefCounted
# How big a wound is to the eye: no bigger than what it has done to him. What only parts skin and flesh is a narrow slit; a
# point leaves a hole as wide as the blade; only what lays the trunk open (Wound::opens) is so wide that one sees what lies
# within; and a skull is cut to the bone, or through it, and then he is dead of it.
const TRUNK=[0,1,2]
const HEAD=4
const NECK=3

# Half as long as it is, and half as wide as it gapes, m. `w` as the simulation tells it: bridge/session.hpp, wounds.
static func size(w,age,held):
	var seg=int(w[0])
	if int(w[1])!=1: return [.0095,.0036*smoothstep(-.02,.12,age)]
	var trunk=seg in TRUNK
	var half=minf(.5*w[3],.046 if trunk else .032 if seg==HEAD else .030 if seg==NECK else .036)+.004
	var gape=clampf(.0028+w[2]*.07,.0030,.0068)
	if seg==HEAD: gape=.0085 if w[2]>.015 else .0034
	gape*=smoothstep(-.02,.12,age)
	if int(w[16])==1:
		var t=clampf(age/.9,0.,1.)
		t=t*t*(3.-2.*t)
		half=lerpf(half,.064 if seg!=2 else .060,t)
		gape=lerpf(gape,.027 if seg!=2 else .021,t)*(.55 if held else 1.)
	return [half,gape]
