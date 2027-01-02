extends RefCounted
# The caped duellist: shirt and cravat, a cape over the left shoulder, knee breeches, stockings, buckled shoes, a
# steel gauntlet on the sword hand, and a smooth head without a face. This is only the model: its measures, how it
# is cut, and its colours. view/figure.gd moves it, view/cape.gd lets the cape hang. Another model is another
# file like this one, with the same functions: DRESS, build(), rows_of().
const Tailor=preload("res://view/tailor.gd")
const Cape=preload("res://view/cape.gd")
const Grasp=preload("res://view/grasp.gd")
const FINGER=29+Cape.CORDS*Cape.KNOTS      # The first bone of the fingers that hold the sword: after his parts and the knots of his cape.
enum {PELVIS,ABDOMEN,THORAX,NECK,HEAD,CLAV_R,UPPER_R,FORE_R,HAND_R,FINGERS_R,TIPS_R,THUMB_R,THUMBTIP_R,CLAV_L,UPPER_L,FORE_L,HAND_L,FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L,THIGH_R,SHIN_R,FOOT_R,TOES_R,THIGH_L,SHIN_L,FOOT_L,TOES_L}

# ---- Its colours: what each dye is, and how rough. The shader knows them by their place (art/body.gdshader). ----
enum {SKIN,SHIRT,BREECHES,CAPE,LINING,STOCKING,SHOE,SASH,SILVER,STEEL,GEM}
# Cloth does not turn with a bone all at once. Where an arm is turned about its own length, or folds, parts stand between that are
# nowhere in the sums (figure.gd, between()): of each arm the shoulder half way, the upper arm not turned, by a third and by two,
# the elbow half way, the forearm likewise; of each leg the knee half way.
const BETWEEN=FINGER+Grasp.BONES
const EACH=8
const KNEE=BETWEEN+2*EACH
const SPARE=2*EACH+2
# Who holds the cloth of a limb that is turned so far of the way (0 at its root, 1 as its end is): `from` and the two after, and its own part.
static func turned(f,from,own):
	var k=clampf(f,0.,1.)*3.
	var i=mini(int(k),2)
	var b=own if i==2 else from+i+1
	return [from+i,1.-(k-i),b,k-i]

const DYES=["skin","shirt","breeches","cape","lining","stocking","shoe","sash","silver","steel","gem"]
const ROUGH=[.62,.92,.88,.86,.90,.90,.42,.70,.28,.30,.12]
const DRESS=[
	{"skin":"a8917f","shirt":"a59e93","breeches":"1f2438","cape":"2c2549","lining":"434c61","stocking":"9495a4","shoe":"1b1e2b","sash":"22284a","silver":"a9adb8","steel":"8f949e","gem":"86a6d2"},
	{"skin":"9d7a63","shirt":"a89d8a","breeches":"2c1c1a","cape":"5a1a23","lining":"62483f","stocking":"9d9280","shoe":"231917","sash":"431b1f","silver":"b48c4e","steel":"857d74","gem":"c98557"},
]
const PICTURE="res://art/duellist.svg"

# ---- Its measures. ----
# Rings from the top down: height, half width, half depth, how far back its middle lies.
const TRUNK=[[1.530,.058,.056,.006],[1.508,.098,.074,.006],[1.478,.150,.094,.004],[1.430,.177,.112,0],[1.360,.184,.128,0],[1.285,.170,.122,0],[1.240,.158,.116,0],[1.190,.149,.111,0],[1.120,.150,.114,0],[1.084,.155,.117,0],[1.056,.144,.105,.002],[1.040,.138,.100,.002]]
const HIPS=[[1.060,.139,.102,.002],[1.000,.156,.112,.004],[.950,.156,.110,.008],[.905,.128,.098,.010],[.872,.078,.080,.010]]
const LEG=[[1.000,.070,.100,.004],[.955,.086,.112,.006],[.900,.092,.107,.005],[.820,.092,.099,.002],[.700,.082,.088,0],[.590,.073,.078,0],[.530,.071,.076,-.002],[.490,.071,.076,-.001],[.458,.068,.073,.004],[.438,.058,.062,.006]]
const CALF=[[.428,.054,.059,.008],[.380,.057,.064,.013],[.310,.052,.058,.014],[.210,.040,.045,.007],[.120,.035,.041,.004],[.075,.034,.042,.002]]
const SLEEVE=[[1.395,.063,.068],[1.320,.062,.067],[1.220,.057,.061],[1.160,.055,.058],[1.110,.056,.059],[1.050,.062,.064],[.990,.066,.068],[.945,.060,.062],[.915,.040,.043]]
const SKULL=[[1.801,.020,.026,.006],[1.794,.038,.049,.005],[1.779,.056,.072,.004],[1.756,.069,.089,.003],[1.725,.077,.099,.002],[1.690,.077,.099,-.001],[1.658,.072,.094,-.006],[1.626,.062,.083,-.013],[1.598,.048,.066,-.021],[1.576,.031,.042,-.029]]
const THROAT=[[1.625,.050,.056,.006],[1.560,.052,.057,.005],[1.500,.058,.060,.006]]
const PALM=[[.900,.028,.031,0],[.872,.024,.030,0],[.845,.020,.038,-.002],[.812,.018,.043,-.002],[.784,.015,.041,-.002]]

# Of that part, as it is where linen would be wound round it (view/figure.gd).
static func rows_of(seg):
	match seg:
		PELVIS: return HIPS
		ABDOMEN: return TRUNK.slice(6,10)
		THORAX: return TRUNK.slice(1,7)
		NECK: return [[1.590,.052,.057,.005],[1.540,.066,.068,.005],[1.500,.068,.070,.006]]
		HEAD: return SKULL
		UPPER_R,UPPER_L: return four(SLEEVE.slice(0,5))
		FORE_R,FORE_L: return four(SLEEVE.slice(4))
		HAND_R,HAND_L: return PALM
		THIGH_R,THIGH_L: return LEG.slice(2,8)
		SHIN_R,SHIN_L: return CALF
	return []
static func four(rows):
	return rows.map(func(r): return [r[0],r[1],r[2],0.])

# ---- Where in the picture of marks each thing is (px of 1024). ----
static func region(x,y,w,h):
	return Rect2(x/1024.,y/1024.,w/1024.,h/1024.)

# What is sewn together, and the parts whose wounds are seen in each. The first is the one it belongs to.
const COVERS={
	"pelvis":[PELVIS],"belly":[ABDOMEN],"chest":[THORAX],"head":[HEAD,NECK],
	"shoulder_r":[CLAV_R],"upper_r":[UPPER_R],"fore_r":[FORE_R],"hand_r":[HAND_R,FINGERS_R,TIPS_R,THUMB_R,THUMBTIP_R],
	"shoulder_l":[CLAV_L],"upper_l":[UPPER_L],"fore_l":[FORE_L],"hand_l":[HAND_L,FINGERS_L,TIPS_L,THUMB_L,THUMBTIP_L],
	"thigh_r":[THIGH_R],"shin_r":[SHIN_R],"foot_r":[FOOT_R,TOES_R],"thigh_l":[THIGH_L],"shin_l":[SHIN_L],"foot_l":[FOOT_L,TOES_L],
	"drape":[THORAX,CLAV_L,UPPER_L],"cape":[],
}

static var made              # It is cut once; every man who wears it wears the same meshes in his own dyes.
static func build():
	if made==null: made=new().cut()
	return made

var t=Tailor.new()
func cut():
	trunk()
	head()
	for s in [1.,-1.]:
		arm(s)
		hand(s)
		leg(s)
		shoe(s)
	t.loose=true
	cravat()
	drape()
	brooch()
	Cape.cut(t,region(0,0,512,768),CAPE,LINING,SILVER)
	t.loose=false
	return t.finish()

func ring(row,x,name,slot,hold,v=-1.):
	var r={"at":Vector3(x,row[0],row[3] if row.size()>3 else 0.),"way":Vector3.DOWN,"front":Vector3.FORWARD,"wide":row[1],"deep":row[2],"piece":name,"dye":slot,"hold":hold}
	if v>=0.: r.v=v
	return r

# How much of the lower of two parts holds what is so high, about their joint.
func bend(y,joint,half,above,below):
	var k=1.-smoothstep(joint-half,joint+half,y)
	return [above,1.-k,below,k] if k>0. and k<1. else [below if k>=1. else above,1.]

# ---- The shirt, and the breeches to the fork. ----
func trunk():
	var rings=[]
	for r in TRUNK:
		var y=r[0]
		var hold=bend(y,1.240,.060,THORAX,ABDOMEN) if y>1.13 else bend(y,1.050,.035,ABDOMEN,PELVIS)
		rings.append(ring(r,0.,"chest" if y>1.245 else "belly",SHIRT,hold,(1.530-y)/.49))
	t.tube(rings,20,region(512,0,512,320))
	rings=[]
	for r in HIPS: rings.append(ring(r,0.,"pelvis",BREECHES,[PELVIS,1.]))
	t.tube(rings,18,Tailor.PLAIN,[false,true])
	# The sash, wound twice round.
	rings=[]
	for r in [[1.070,.146,.107,.002],[1.066,.153,.114,.002],[1.034,.158,.117,.003],[1.000,.166,.122,.004],[.996,.158,.114,.004]]: rings.append(ring(r,0.,"pelvis",SASH,[PELVIS,1.],clampf((1.066-r[0])/.066,0.,1.)))
	t.tube(rings,20,region(512,640,512,64))

func head():
	var rings=[]
	for r in SKULL: rings.append(ring(r,0.,"head",SKIN,[HEAD,1.]))
	t.tube(rings,18,Tailor.PLAIN,[true,true])
	rings=[]
	for r in THROAT: rings.append(ring(r,0.,"head",SKIN,bend(r[0],1.600,.030,HEAD,NECK) if r[0]>1.55 else [NECK,.6,THORAX,.4]))
	t.tube(rings,12)
	for s in [-1.,1.]: t.egg("head",Vector3(.079*s,1.684,.012),Vector3(.018,.058,.036),[HEAD,1.],SKIN,6,4)

# ---- The high collar, and the cravat falling from it. ----
func cravat():
	var lace=region(512,960,96,64)
	var hold=[NECK,.55,THORAX,.45]
	var rings=[]
	for r in [[1.572,.054,.059,.005],[1.578,.061,.066,.005],[1.560,.064,.069,.005],[1.548,.062,.067,.005],[1.530,.068,.073,.005],[1.500,.078,.078,.006]]: rings.append(ring(r,0.,"head",SHIRT,hold if r[0]>1.51 else [THORAX,1.]))
	t.tube(rings,14)
	t.egg("chest",Vector3(0,1.512,-.078),Vector3(.036,.032,.026),[THORAX,.8,NECK,.2],SHIRT,8,4)
	# Two falls of lace, the upper over the lower, their hems in folds.
	for fall in [[1.508,1.358,.018,.048,.016,.007],[1.508,1.412,.014,.038,.026,.008]]:
		var rows=[]
		for i in 5:
			var v=i/4.
			var row=[]
			for k in 11:
				var u=k/5.-1.
				var x=u*lerpf(fall[2],fall[3],sqrt(v))
				var y=lerpf(fall[0],fall[1]+.022*absf(u),v)-.007*v*cos(u*PI*2.5)
				var p=on_trunk(x,y,fall[4]+.024*smoothstep(.1,.7,v)+fall[5]*(.3+v)*cos(u*PI*2.5)-.006*absf(u))
				row.append([p,lace.position+lace.size*Vector2(k/10.,v),[THORAX,1.]])
			rows.append(row)
		t.panel("chest",rows,SHIRT,func(_i,_k): return Vector3(0,0,.022))

# The place on his front (or back) at that height, so far out from the shirt.
func on_trunk(x,y,out,front=true):
	var r=girth(y)
	var w=r[1]+out
	var d=r[2]+out
	var z=d*sqrt(maxf(1.-x*x/(w*w),0.))
	return Vector3(x,y,r[3]+(-z if front else z))

func girth(y):
	for i in TRUNK.size()-1:
		if y<=TRUNK[i][0] and y>=TRUNK[i+1][0]:
			var k=(TRUNK[i][0]-y)/(TRUNK[i][0]-TRUNK[i+1][0])
			var r=[]
			for j in 4: r.append(lerpf(TRUNK[i][j],TRUNK[i+1][j],k))
			return r
	return TRUNK[0] if y>TRUNK[0][0] else TRUNK[-1]

# ---- A sleeve, full below the elbow and gathered in; at the left a frill, at the right the gauntlet over it. ----
func wide_at(rows,y):
	for i in rows.size()-1:
		if y<=rows[i][0] and y>=rows[i+1][0]:
			var t=(rows[i][0]-y)/(rows[i][0]-rows[i+1][0])
			return [lerpf(rows[i][1],rows[i+1][1],t),lerpf(rows[i][2],rows[i+1][2],t)]
	return [rows[-1][1],rows[-1][2]]

func arm(s):
	var clav=CLAV_R if s>0. else CLAV_L
	var upper=UPPER_R if s>0. else UPPER_L
	var fore=FORE_R if s>0. else FORE_L
	var palm=HAND_R if s>0. else HAND_L
	var side="_r" if s>0. else "_l"
	var rings=[]
	var from=BETWEEN+(0 if s>0. else EACH)
	var half=from                # The shoulder half way,
	var elbow=from+4             # the elbow.
	for r in [[.070,1.448,1.,-.05,.050,.066,[clav,.6,THORAX,.4]],[.118,1.447,1.,-.22,.058,.070,[clav,.88,half,.12]],[.156,1.432,.80,-.62,.062,.071,[clav,.45,half,.45,from+1,.10]],[.178,1.410,.38,-.92,.063,.070,[clav,.10,half,.45,from+1,.45]]]:
		rings.append({"at":Vector3(r[0]*s,r[1],.004),"way":Vector3(r[2]*s,r[3],0),"front":Vector3.FORWARD,"wide":r[4],"deep":r[5],"piece":"shoulder"+side,"dye":SHIRT,"hold":r[6],"v":(1.47-r[1])*.4})
	for y in [1.395,1.325,1.255,1.190,1.160,1.130,1.100,1.070,1.030,.990,.945,.915]:
		var r=[y]+wide_at(SLEEVE,y)
		# (Under the cuff of the gauntlet it is tucked in.)
		if s>0. and y<.985: r=[y,minf(r[1],.032+(y-.915)*.28),minf(r[2],.034+(y-.915)*.28)]
		var hold
		if y>=1.390: hold=[half,.20,from+1,.80]
		elif y>=1.180: hold=turned((1.390-y)/.200,from+1,upper)
		elif y>1.130: hold=[upper,(y-1.130)/.050,elbow,1.-(y-1.130)/.050]
		elif y>1.080: hold=[elbow,(y-1.080)/.050,from+5,1.-(y-1.080)/.050]
		else: hold=turned((1.080-y)/.120,from+5,fore)
		rings.append(ring(r,.185*s,"upper"+side if y>1.135 else "fore"+side,SHIRT,hold,(1.47-y)/.57))
	t.tube(rings,14,region(768,704,256,256),[false,false],s<0.)
	if s<0.:
		# The band at the wrist, and the frill that falls over the hand.
		rings=[]
		for r in [[.918,.041,.044,.1],[.914,.043,.046,.1],[.894,.040,.043,.2],[.886,.036,.040,.3]]: rings.append(ring([r[0],r[1],r[2]],-.185,"fore_l",SHIRT,[fore,1.-r[3],palm,r[3]]))
		t.tube(rings,12)
		rings=[]
		for r in [[.893,.034,.038,.3,0.],[.872,.050,.056,.45,.10],[.836,.063,.072,.65,.17],[.841,.056,.065,.65,.17],[.880,.032,.036,.4,0.]]:
			var a=ring([r[0],r[1],r[2]],-.185,"fore_l",SHIRT,[fore,1.-r[3],palm,r[3]])
			var deep=r[4]
			var at=a.at
			a.form=func(b,p): return at+(p-at)*(1.+deep*cos(b*5.))+Vector3(0,deep*.030*sin(b*5.),0)
			rings.append(a)
		t.tube(rings,20)
		return
	# The gauntlet's cuff: steel, flaring up over the sleeve, a rolled rim, chased with silver.
	rings=[]
	for r in [[.992,.064,.068,0.],[1.000,.072,.076,0.],[.992,.075,.079,0.],[.984,.071,.075,.05],[.940,.056,.061,.15],[.900,.040,.045,.35],[.880,.036,.041,.55]]: rings.append(ring([r[0],r[1],r[2]],.185,"fore_r",SILVER if r[0]>=.985 else STEEL,[fore,1.-r[3],palm,r[3]] if r[3]>0. else [fore,1.],clampf((.984-r[0])/.104,0.,1.)))
	t.tube(rings,14,region(256,960,256,64))

# ---- A hand: the palm, four fingers in two joints, a thumb. The right is in steel, in plates that lap. ----
func hand(s):
	var o=0 if s>0. else 8
	var side="hand_r" if s>0. else "hand_l"
	var slot=STEEL if s>0. else SKIN
	var more=.0022 if s>0. else 0.
	var x=.185*s
	var rings=[]
	for r in PALM: rings.append(ring([r[0],r[1]+more,r[2]+more,r[3]],x,side,slot,[HAND_R+o,1.] if r[0]<.88 else [HAND_R+o,.7,FORE_R+o,.3]))
	t.tube(rings,10,Tailor.PLAIN,[false,true])
	if s>0.:
		# A plate over the back of the hand, and one over the knuckles.
		rings=[]
		for r in [[.862,.0232,.036],[.858,.0252,.039],[.826,.0238,.0455],[.822,.0212,.044]]: rings.append(ring([r[0],r[1],r[2],-.002],x,side,STEEL,[HAND_R,1.]))
		t.tube(rings,10)
		rings=[]
		for r in [[.804,.0200,.044],[.801,.0222,.0465],[.784,.0202,.0465],[.780,.0170,.044]]: rings.append(ring([r[0],r[1],r[2],-.002],x,side,SILVER,[HAND_R,1.]))
		t.tube(rings,10)
	# (The fingers of the right, that has the sword, have bones of their own: view/grasp.gd.)
	for k in 4:
		var z=Grasp.beside(k)
		var end=Grasp.ENDS[k]
		var r=.0092+more*.6
		rings=[]
		var held=[HAND_R+o,FINGERS_R+o,TIPS_R+o,TIPS_R+o] if s<0. else [HAND_R,FINGER+k*3,FINGER+k*3+1,FINGER+k*3+2]
		for q in [[.794,1.,0,.45],[.779,1.02,1,0.],[.760,.97,1,0.],[.751,.99,1,.35],[.744,.98,2,-.35],[.730,.93,2,0.],[.725,.94,2,.35],[.719,.92,3,-.35],[end+.010,.84,3,0.],[end+.002,.52,3,0.]]:
			# (Near a joint the next bone, or the last, has its share.)
			var by=held[q[2]]
			var other=held[clampi(q[2]+(1 if q[3]>0. else -1),0,3)]
			rings.append(ring([q[0],r*q[1],r*q[1],z],x,side,slot,[by,1.-absf(q[3]),other,absf(q[3])] if q[3]!=0. and other!=by else [by,1.]))
		t.tube(rings,6,Tailor.PLAIN,[false,true])
	rings=[]
	var thumb=[HAND_R+o,THUMB_R+o,THUMBTIP_R+o] if s<0. else [FINGER+12,FINGER+13,FINGER+14]
	for q in [[.182,.868,-.020,.013,[HAND_R+o,1.]],[.179,.848,-.038,.0128,[thumb[0],.5,thumb[1],.5]],[.177,.833,-.047,.0120,[thumb[1],1.]],[.175,.817,-.056,.0118,[thumb[1],.5,thumb[2],.5]],[.1735,.800,-.064,.0108,[thumb[2],1.]],[.172,.786,-.070,.0062,[thumb[2],1.]]]:
		rings.append({"at":Vector3(q[0]*s,q[1],q[2]),"way":Vector3(-.12*s,-.85,-.52),"front":Vector3.FORWARD,"wide":q[3]+more*.5,"deep":q[3]+more*.5,"piece":side,"dye":slot,"hold":q[4]})
	t.tube(rings,7,Tailor.PLAIN,[true,true])

# ---- Breeches to below the knee, a buckled band, the stocking. ----
func leg(s):
	var o=0 if s>0. else 4
	var side="_r" if s>0. else "_l"
	var x=.090*s
	var rings=[]
	for r in LEG:
		var y=r[0]
		var hold=[PELVIS,1.] if y>.98 else [PELVIS,.55,THIGH_R+o,.45] if y>.93 else [PELVIS,.12,THIGH_R+o,.88] if y>.88 else [THIGH_R+o,1.] if y>=.545 else [THIGH_R+o,(y-.490)/.055,KNEE+(0 if s>0. else 1),1.-(y-.490)/.055] if y>.490 else [KNEE+(0 if s>0. else 1),maxf(0.,(y-.435)/.055),SHIN_R+o,1.-maxf(0.,(y-.435)/.055)]
		rings.append(ring(r,x-(.012*s if y>.98 else .006*s if y>.93 else 0.),("thigh" if y>.52 else "shin")+side,BREECHES,hold,clampf((1.000-y)/.562,0.,1.)))
	t.tube(rings,16,region(512,320,512,320),[false,false],s<0.)
	rings=[]
	for r in [[.446,.055,.059,.006],[.444,.061,.066,.006],[.424,.059,.064,.008],[.421,.053,.058,.008]]: rings.append(ring(r,x,"shin"+side,SILVER,[SHIN_R+o,1.]))
	t.tube(rings,14)
	t.frame("shin"+side,Vector3(x+.0625*s,.434,.007),Vector3(0,0,-s),Vector3.UP,Vector2(.017,.017),.006,.006,[SHIN_R+o,1.],SILVER)
	rings=[]
	for r in CALF: rings.append(ring(r,x,"shin"+side,STOCKING,bend(r[0],.085,.045,SHIN_R+o,FOOT_R+o),(.428-r[0])/.353))
	t.tube(rings,14,region(512,704,256,256),[false,false],s<0.)

func shoe(s):
	var o=0 if s>0. else 4
	var side="foot_r" if s>0. else "foot_l"
	var x=.090*s
	var rings=[]
	# (From the heel forward: how far back, half width, half height, height of its middle, how much the toes hold it.)
	for r in [[.092,.017,.022,.040,0.],[.080,.030,.040,.045,0.],[.050,.037,.050,.049,0.],[.012,.039,.052,.049,0.],[-.030,.041,.045,.043,0.],[-.075,.045,.036,.034,0.],[-.120,.047,.029,.027,.3],[-.152,.045,.025,.0235,.75],[-.190,.036,.021,.020,1.],[-.215,.021,.015,.0155,1.]]:
		var a={"at":Vector3(x-(.006*s*clampf(-r[0]*6.,0.,1.)),r[3],r[0]),"way":Vector3.FORWARD,"front":Vector3.UP,"wide":r[1],"deep":r[2],"piece":side,"dye":SHOE,"hold":[FOOT_R+o,1.-r[4],TOES_R+o,r[4]] if r[4]>0. else [FOOT_R+o,1.],"v":clampf((.10-r[0])/.32,0.,1.)}
		# Flat below, and hollow before the heel.
		var sole=.010 if r[0]<.0 and r[0]>-.09 else .0015
		a.form=func(_b,p): return Vector3(p.x,maxf(p.y,sole),p.z)
		rings.append(a)
	t.tube(rings,12,region(0,960,256,64),[true,true])
	# The tongue stands up before the ankle; the buckle lies on it.
	var tilt=Vector3(0,.80,-.60)
	var lie=Vector3(0,.60,.80)
	t.plate(side,Vector3(x,.092,-.046),Vector3.LEFT,lie,[Vector2(-.024,-.030),Vector2(.024,-.030),Vector2(.029,.018),Vector2(.018,.032),Vector2(-.018,.032),Vector2(-.029,.018)],.006,[FOOT_R+o,1.],SHOE)
	t.frame(side,Vector3(x,.086,-.054)+tilt*.004,Vector3.LEFT,lie,Vector2(.026,.020),.0065,.006,[FOOT_R+o,1.],SILVER)

# ---- What of the cape lies on him: over the chest and the left shoulder, with a collar down the back. ----
# Its upper and its lower edge, from the right shoulder over the chest and round to the back.
const UPPER_EDGE=[[.178,1.476,-.018],[.130,1.500,-.036],[.085,1.496,-.070],[.030,1.450,-.115],[-.030,1.432,-.120],[-.078,1.470,-.090],[-.092,1.520,-.030],[-.088,1.525,.030],[-.060,1.505,.080],[-.005,1.480,.100]]
const LOWER_EDGE=[[.222,1.440,-.046],[.182,1.416,-.086],[.120,1.398,-.120],[.045,1.352,-.130],[-.050,1.305,-.130],[-.150,1.270,-.110],[-.245,1.262,-.045],[-.250,1.270,.050],[-.150,1.300,.120],[.012,1.262,.130]]
const LAPS=2
func edge(points,k):
	var i=mini(k/LAPS,points.size()-2)
	var u=float(k)/LAPS-i
	var p=[]
	for j in [maxi(i-1,0),i,i+1,mini(i+2,points.size()-1)]: p.append(Vector3(points[j][0],points[j][1],points[j][2]))
	return p[1].cubic_interpolate(p[2],p[0],p[3],u)

# Out of his body, at least so far from the shirt.
static func clear(p,off,self_):
	for turn in 2:
		var r=self_.girth(p.y)
		var q=Vector2(p.x/(r[1]+off),(p.z-r[3])/(r[2]+off))
		if q.length()<1.: q=q.normalized() if q.length()>.01 else Vector2(0,1); p=Vector3(q.x*(r[1]+off),p.y,q.y*(r[2]+off)+r[3])
		for s in [-1.,1.]:
			for bar in [[Vector3(.05*s,1.450,.004),Vector3(.160*s,1.436,.004),.064],[Vector3(.160*s,1.436,.004),Vector3(.185*s,1.390,0),.073],[Vector3(.185*s,1.390,0),Vector3(.185*s,1.150,0),.070]]:
				var l=bar[1]-bar[0]
				var at=bar[0]+l*clampf((p-bar[0]).dot(l)/l.length_squared(),0.,1.)
				var d=p-at
				if d.length()<bar[2]+off: p=at+(d.normalized() if d.length()>.001 else Vector3.UP)*(bar[2]+off)
	return p

# (As the sleeve under it is held, or that would come through.)
static func held(p):
	var x=absf(p.x)
	var left=p.x<0.
	var upper=smoothstep(.125,.250,x+(1.45-p.y))*smoothstep(.125,.185,x)
	var clav=smoothstep(.03,.115,x)*smoothstep(1.20,1.36,p.y)*(1.-upper)
	return [THORAX,maxf(1.-clav-upper,.001),CLAV_L if left else CLAV_R,clav,UPPER_L if left else UPPER_R,upper]

func drape():
	var place=region(0,768,512,192)
	var many=(UPPER_EDGE.size()-1)*LAPS+1
	var rows=[]
	var down=6
	for i in down+1:
		var v=float(i)/down
		var row=[]
		for j in many:
			# (Seen from outside it goes from right to left.)
			var k=many-1-j
			var u=float(k)/(many-1)
			var p=edge(UPPER_EDGE,k).lerp(edge(LOWER_EDGE,k),v)
			# Folds run along it, deepest over the chest; the hem and the neck lie close.
			var fold=.0075*sin(v*TAU*2.+u*3.)*sin(PI*v)*(1.-smoothstep(.62,.80,u))
			# (At the right end it is tucked in; at the back it lies over the hanging part.)
			p=clear(p,lerpf(-.004,.013,smoothstep(.0,.10,u))+.006*sin(PI*v)+fold+.026*smoothstep(.60,.76,u)*smoothstep(.0,.5,v),self)
			row.append([p,place.position+place.size*Vector2(u,v),held(p)])
		rows.append(row)
	t.panel("drape",rows,CAPE,func(i,k): return (Vector3(0,rows[i][k][0].y-.01,0)-rows[i][k][0]).normalized()*.014)
	# The strap, from the collar across the back and under the right arm.
	rows=[[],[]]
	for j in 9:
		# (Seen from behind it goes from right to left.)
		var u=1.-j/8.
		var a=lerpf(.10,-1.72,u)
		var y=lerpf(1.345,1.225,pow(u,.8))
		for i in 2:
			var h=y+(.017 if i==0 else -.017)
			var r=girth(h)
			var p=Vector3(-sin(a)*(r[1]+.007),h,cos(a)*(r[2]+.007)+r[3])
			rows[i].append([p,Tailor.PLAIN.position,[THORAX,1.]])
	t.panel("drape",rows,CAPE,func(i,k): return Vector3(-rows[i][k][0].x,0,-rows[i][k][0].z).normalized()*.010)

# ---- Silver: the clasp on the right, and on the left a stone with a wing, two chains hanging from it. ----
func brooch():
	var hold=[THORAX,1.]
	var out=Vector3(.45,.18,-1.).normalized()
	var x=Vector3.UP.cross(out).normalized()
	var y=out.cross(x)
	var at=clear(Vector3(.108,1.440,-.120),.026,self)
	t.plate("drape",at,x,y,[Vector2(-.026,0),Vector2(0,-.024),Vector2(.026,0),Vector2(0,.024)],.007,hold,SILVER)
	t.egg("drape",at+out*.007,Vector3(.020,.020,.014),hold,GEM,8,4)
	out=Vector3(-.42,.12,-1.).normalized()
	x=Vector3.UP.cross(out).normalized()
	y=out.cross(x)
	at=clear(Vector3(-.088,1.392,-.130),.030,self)
	var round_=[]
	for k in 10: round_.append(Vector2(cos(TAU*k/10.),sin(TAU*k/10.))*.024)
	t.plate("drape",at,x,y,round_,.006,hold,SILVER)
	t.egg("drape",at+out*.008,Vector3(.032,.032,.020),hold,GEM,8,4)
	# The feathers, the longest at the top.
	for k in 5:
		var a=[1.05,.80,.55,.28,.0][k]
		var long=[.092,.086,.074,.060,.046][k]
		var way=x*cos(a)+y*sin(a)
		var side=out.cross(way)
		var root=at+way*.018+side*(.004*(2-k))
		t.plate("drape",root+out*(.004+.0012*k),way,side,[Vector2(0,-.006),Vector2(long*.55,-.0095),Vector2(long*.9,-.005),Vector2(long,.003),Vector2(long*.6,.0075),Vector2(0,.006)],.0035,hold,SILVER)
	for k in 2:
		var p=at-y*.022+x*(.008-.018*k)
		var long=[.085,.062][k]
		t.plate("drape",p+out*.004,x,y,[Vector2(-.0016,-long),Vector2(.0016,-long),Vector2(.0016,0),Vector2(-.0016,0)],.002,hold,SILVER)
		t.egg("drape",p+out*.005-y*(long+.008),Vector3(.010,.022,.010),hold,SILVER,6,4)
