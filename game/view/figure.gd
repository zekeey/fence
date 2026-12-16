extends Node3D
const Geo=preload("res://view/mesh.gd")
var g=Geo.new()
var who=0
var skin
var hair
var linen
var coat
var trim
var wool
var leather
var gold
var glove
var root
var chest
var head
var blade
var guard
var arms=[]
var legs=[]
var anchors=[]
var rng=RandomNumberGenerator.new()
var shad=[]
var outfit=[]

# A tailored stack of elliptical sections. Each row sets the height,
# half-width, depth and centre offset, plus the optional fold amplitude.
func profile(parent,rows,color,sides=24,folds=7):
	var st=SurfaceTool.new()
	st.begin(Mesh.PRIMITIVE_TRIANGLES)
	var rings=[]
	for row in rows:
		var ring=[]
		for i in sides:
			var a=TAU*i/sides
			var r=1.0
			if row.size()>4:
				r+=row[4]*(sin(a*folds+row[0]*3)+.32*cos(a*3.))
			ring.append(Vector3(sin(a)*row[1]*r,row[0],row[3]-cos(a)*row[2]*r))
		rings.append(ring)
	for j in range(1,rings.size()):
		for i in sides:
			var k=(i+1)%sides
			for p in [rings[j-1][i],rings[j-1][k],rings[j][i],rings[j][i],rings[j-1][k],rings[j][k]]:
				st.add_vertex(p)
	for i in range(1,sides-1):
		for p in [rings[0][0],rings[0][i+1],rings[0][i],rings[-1][0],rings[-1][i],rings[-1][i+1]]:
			st.add_vertex(p)
	st.index()
	st.generate_normals()
	return g.mesh(parent,st.commit(),Vector3.ZERO,Vector3.ONE,color)

func o(n,x,y,z,w,h,d,c,sides=14):
	return g.oval(n,Vector3(x,y,z),Vector3(w,h,d),c,sides)

func line(n,a,b,r,c):
	return g.rod(n,a,b,r,c,8)

func make_head():
	head=g.node(chest,Vector3(0,.607,-.024))
	var jaw=.077 if who==0 else .067
	var skull=profile(head,[[-.113,.026,.046,-.049],[-.103,.048,.068,-.030],[-.070,jaw,.086,-.014],[-.032,.081,.093,-.008],[-.014,.085,.095,-.008],[.009,.084,.092,-.002],[.026,.085,.100,-.003],[.072,.087,.098,.004],[.107,.079,.083,.010],[.135,.047,.053,.012],[.142,.015,.02,.013]],skin,28)
	skull.scale.x=1.0 if who==0 else .975
	profile(head,[[-.039,.012,.012,-.108],[-.032,.016,.017,-.113],[-.019,.012,.024,-.111],[.022,.007,.009,-.098]],skin,14)
	var dark="714735" if who==0 else "83583c"
	for sign_x in [-1,1]:
		var x=sign_x*.036
		o(head,.085*sign_x,-.011,.0,.031,.059,.032,skin)
		o(head,.093*sign_x,-.01,-.007,.016,.036,.019,dark)
		var brow=o(head,x,.023,-.096,.058,.011,.012,hair)
		brow.rotation.z=sign_x*.105
		brow.rotation.y=-sign_x*.33
		var socket=o(head,x,.007,-.089,.043,.014,.012,dark)
		socket.rotation.y=-sign_x*.36
		var eye=o(head,x,.006,-.093,.028,.008,.007,"bfab8f")
		eye.rotation.y=-sign_x*.36
		o(head,x*.90,.006,-.098,.010,.010,.005,"342820")
		o(head,x*.83,.008,-.100,.002,.002,.002,"e6dcca",8)
		o(head,sign_x*.012,-.032,-.117,.011,.005,.011,dark)
		o(head,sign_x*.078,.031,-.023,.021,.091,.039,hair)
	o(head,0,-.062,-.098,.065,.006,.008,"613931")
	o(head,0,-.067,-.098,.04,.006,.007,"965b4b")
	var shades=["30241f","392820","291e1c","473127"] if who==0 else ["513425","4c3021","654635","40291e"]
	o(head,0,.078,.012,.195,.156,.215,hair,22)
	o(head,0,.013,.055,.181,.2,.137,hair,18)
	for i in 18:
		var a=1.56+i*.184
		o(head,.087*sin(a),.024+.01*cos(i),.025-.081*cos(a),.043,.132,.047,shades[i%4],10).rotation.x=.26
	for ring in 3:
		for i in 15:
			var a=i*TAU/15.+ring*.16
			var k=cos(a)
			var h=.075-(1.-k)*.029+ring*.026
			var r=.092-ring*.012
			if k<.42:
				h-=.023
			var m=o(head,r*sin(a),h+rng.randf_range(-.012,.012),.01-r*cos(a),.049,.059 if who else .067,.047,shades[(i+ring)%4],10)
			m.rotation=Vector3(-.48*sin(a),-a,.36*cos(a)+.22)
	for i in 9:
		var a=(i-4)*.017
		var curl=o(head,a,.124-abs(a)*.45,-.052,.04,.052,.107,shades[i%4],10)
		curl.rotation=Vector3(.36,.24,-.28)
	if who==0:
		profile(head,[[-.127,.033,.042,-.056],[-.107,.056,.073,-.033],[-.073,.077,.082,-.014],[-.059,.079,.088,-.011]],hair,24)
		for i in [-1,1]:
			o(head,i*.065,-.061,-.05,.029,.078,.041,hair).rotation.z=-i*.32
			o(head,i*.023,-.052,-.102,.052,.014,.011,hair).rotation.z=-.17*i
	else:
		for i in [-1,1]:
			o(head,i*.019,-.052,-.103,.043,.010,.009,hair).rotation.z=-.21*i

func make_coat():
	profile(chest,[[.31,.078,.075,0],[.51,.066,.065,-.014],[.588,.071,.069,-.03]],skin,16)
	profile(chest,[[-.139,.184,.136,0,.052],[-.103,.193,.14,0,.04],[.032,.15,.116,.005,.019],[.12,.158,.116,0,.026],[.224,.185,.135,-.003,.017],[.297,.213,.144,-.008,.009],[.371,.235,.128,-.006],[.422,.204,.121,-.004],[.445,.151,.097,-.003],[.454,.094,.083,-.002]],coat)
	profile(chest,[[.41,.105,.096,0,.05],[.452,.101,.091,-.004,.043],[.493,.087,.081,-.009,.034],[.509,.093,.087,-.010,.05]],linen,28,14)
	profile(chest,[[.398,.111,.102,0],[.416,.112,.103,0],[.472,.094,.086,-.005]],trim)
	for i in 10:
		var y=.067+i*.037
		var depth=.126+.025*sin((y-.07)*8.)
		o(chest,.012,y,-depth,.016,.016,.013,gold,10)
	for k in [-1,1]:
		var x=k*.03
		for a in [[.06,.13,.15,.133],[.15,.133,.29,.154],[.29,.154,.371,.134],[.371,.134,.416,.114]]:
			line(chest,Vector3(x,a[0],-a[1]),Vector3(x,a[2],-a[3]),.004,trim)
		line(chest,Vector3(k*.078,.41,.103),Vector3(k*.070,.29,.13),.003,trim)
		line(chest,Vector3(k*.07,.29,.13),Vector3(k*.045,.062,.117),.003,trim)
		o(chest,k*.19,.346,.004,.135,.126,.209,coat)
		o(chest,k*.187,.329,.004,.132,.116,.206,coat)
	profile(chest,[[-.019,.172,.135,0],[.038,.164,.133,0],[.049,.163,.129,0]],leather)
	g.box(chest,Vector3(0,.015,-.136),Vector3(.071,.057,.013),gold)
	g.box(chest,Vector3(0,.015,-.146),Vector3(.051,.036,.01),leather)
	if who==1:
		for i in 9:
			var y=.041+i*.041
			var p=Vector3(.124-y*.644,y,-.147+.39*pow(y-.25,2)+.013*cos(y*16))
			g.box(chest,p,Vector3(.061,.055,.019),leather).rotation.z=.548
	else:
		profile(chest,[[-.14,.187,.139,0,.052],[-.128,.19,.141,0,.052]],trim)
	guard=profile(chest,[[.155,.17,.13,0],[.23,.207,.152,-.005],[.33,.224,.163,0],[.396,.209,.14,0],[.428,.101,.106,-.003]],g.mat("615a49",.42,.52))

func make_hand(k):
	# Local -Z follows the grip. The index finger is forward, with the
	# thumb on the inside and the knuckles on the outside of each hand.
	var palm=g.node(self)
	o(palm,k*.022,.006,.004,.062,.088,.118,glove,18)
	o(palm,k*.016,.012,.042,.070,.080,.075,glove)
	o(palm,k*.042,.009,.002,.022,.064,.098,leather)
	for j in 4:
		var z=-.042+j*.027
		var w=1.-.045*j
		o(palm,k*.032,-.022,z,.046*w,.048*w,.030,glove,12)
		o(palm,k*.001,-.033,z,.071*w,.029*w,.027,glove,12).rotation.z=k*.12
		o(palm,-k*.026,-.014,z,.029*w,.052*w,.027,glove,12).rotation.z=-k*.35
		line(palm,Vector3(.052*k,-.011,z),Vector3(.051*k,.021,z+.003),.0014,"b68a57")
	o(palm,-k*.005,.031,.01,.067,.043,.093,glove,16).rotation.y=k*.43
	o(palm,-k*.027,.026,-.025,.039,.045,.076,glove,16).rotation.x=-.29
	o(palm,-k*.039,.012,-.048,.032,.044,.039,glove,14)
	return palm

func make_limbs(k):
	var hip=g.node(self)
	profile(hip,[[-.53,.069,.069,0,.03],[-.39,.098,.097,0,.024],[.06,.126,.118,0,.026],[.36,.119,.119,0,.05],[.49,.092,.102,0,.05],[.57,.091,.087,0]],wool,18)
	var shin=g.node(self)
	profile(shin,[[-.48,.057,.067,0],[-.42,.068,.073,0],[-.3,.054,.062,0],[-.28,.069,.073,0],[.11,.078,.09,-.001],[.33,.089,.09,0],[.38,.081,.088,0],[.56,.075,.08,0]],leather,16)
	profile(shin,[[.27,.092,.097,0],[.40,.099,.096,0]],glove,16)
	var foot=g.node(self)
	# The native ankle sits 54 mm above the paving when planted.
	o(foot,0,.018,-.049,.145,.140,.295,leather)
	o(foot,0,-.0285,-.055,.149,.051,.305,"281f1a")
	legs.append([hip,shin,foot])
	var sleeve=g.node(self)
	profile(sleeve,[[-.761,.015,.015,0],[-.69,.065,.065,0],[-.59,.072,.069,0,.028],[-.44,.085,.081,0,.05],[-.38,.093,.083,0,.041],[-.19,.091,.085,0,.05],[.08,.102,.10,0,.049],[.32,.117,.108,0,.044],[.39,.117,.117,0,.050],[.49,.084,.08,0,.023]],linen if who==0 else coat,20)
	profile(sleeve,[[.16,.115,.107,0,.045],[.24,.121,.113,0,.048],[.45,.123,.122,0,.05],[.56,.107,.105,0],[.67,.078,.078,0],[.735,.047,.047,0],[.77,.008,.008,0]],coat,22)
	profile(sleeve,[[.12,.113,.108,0,.04],[.17,.117,.111,0,.044]],trim,22)
	var fore=g.node(self)
	profile(fore,[[-.404,.039,.040,0],[-.32,.052,.057,0,.012],[-.04,.071,.075,0,.048],[.21,.082,.078,0,.068],[.3,.084,.084,0,.055],[.36,.072,.075,0,.042],[.43,.091,.088,0,.052],[.56,.070,.069,0]],linen,18)
	profile(fore,[[-.436,.056,.06,0],[-.25,.068,.073,0],[-.13,.078,.081,0]],glove,20)
	profile(fore,[[-.17,.081,.083,0],[-.115,.081,.084,0]],trim,20)
	for i in 15:
		var a=i*TAU/15.
		var b=a+.17
		var v=Vector3(.08*sin(a),-.15+rng.randf_range(-.008,.008),.086*cos(a))
		line(fore,v,Vector3(.08*sin(b),-.138,.086*cos(b)),.0024,"ceab73" if k==1 else glove)
	arms.append([sleeve,fore,make_hand(k)])

func shadow():
	var m=StandardMaterial3D.new()
	m.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
	m.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	m.albedo_color=Color(0.032,0.023,.017,.74)
	var grad=GradientTexture2D.new()
	grad.gradient=Gradient.new()
	grad.gradient.colors=PackedColorArray([Color.WHITE,Color(1,1,1,0)])
	grad.fill=GradientTexture2D.FILL_RADIAL
	grad.fill_from=Vector2(.5,.5)
	grad.fill_to=Vector2(.5,0)
	m.albedo_texture=grad
	var model=PlaneMesh.new()
	model.size=Vector2(.52,.61)
	var n=g.mesh(self,model,Vector3.ZERO,Vector3.ONE,m)
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return n

func build(i):
	who=i
	rng.seed=982+i
	skin=g.mat("ba805e" if i==0 else "d19b76",.95)
	hair=g.mat("33241f" if i==0 else "523521")
	linen=g.mat("c7b599")
	coat=g.mat("344961" if i==0 else "b39b75")
	trim=g.mat("172a42" if i==0 else "84623d")
	wool=g.mat("353540" if i==0 else "635042")
	leather=g.mat("38231b",.65)
	glove=g.mat("633d27",.65)
	gold=g.mat("c29551",.48,.55)
	root=g.node(self)
	chest=g.node(root)
	make_head()
	make_coat()
	blade=g.sword(self)
	for k in [1,-1]:
		make_limbs(k)
		shad.append(shadow())
	anchors=[chest,head,arms[0][0],arms[0][1],arms[1][0],arms[1][1],legs[0][0],legs[1][0],legs[0][1],legs[1][1],arms[0][2],arms[1][2]]

func solve(a,b,length_a,length_b,pole):
	var d=a.direction_to(b)
	var r=clampf(a.distance_to(b),.01,length_a+length_b-.0001)
	var t=(r*r+length_a*length_a-length_b*length_b)/(2*r)
	return a+d*t+(pole-d*pole.dot(d)).normalized()*sqrt(maxf(0,length_a*length_a-t*t))

func animate(s,first=false,reduced=false):
	var p=s.p[who]
	var dead=p.hp<=0
	var fall=clampf((s.t-s.finish)/204.,0.,1.) if dead else 0.
	var f=smoothstep(0.,1.,fall)
	var hit=0.
	for m in s.marks:
		if m.who!=who and s.t-m.t<80:
			hit=sin(PI*(s.t-m.t)/80.)
	# Live limbs and contacts use the same resolved joints in every camera.
	# The fall is a presentation-only pose after the final result.
	var joints=p.rig
	var origin=g.vec(joints[0])
	var angles=g.vec(joints[1])
	root.position=g.vec(p.pos)
	root.rotation.y=-p.face
	chest.global_position=origin+root.basis*Vector3(0,-.88*f,.56*f)
	chest.rotation=angles+Vector3(f*1.64,0,fall*.13)
	var breath=sin(s.t*.018+who*1.4)*(.001 if reduced else .005)
	head.rotation=Vector3(.047+p.ext*.22-.14*hit+breath,-chest.rotation.y,.015)
	chest.visible=not first
	head.visible=not first
	guard.visible=bool(p.armour)
	g.place_sword(blade,p)
	for i in 2:
		var k=1 if i==0 else -1
		var j=2+6*i
		var hip=g.vec(joints[j+3]).lerp(chest.to_global(Vector3(k*.105,-.08,0)),f)
		var foot=g.vec(joints[j+5]).lerp(root.to_global(Vector3(.282*k,.084,-.438 if i==0 else -.307)),f)
		var knee=g.vec(joints[j+4]).lerp(root.to_global(Vector3(.302*k,.219 if i==0 else .248,.025)),f)
		g.align(legs[i][0],knee,hip)
		g.align(legs[i][1],foot,knee)
		legs[i][2].transform=Transform3D(root.basis*Basis(Vector3.UP,-k*(.19+f*.58))*Basis(Vector3.RIGHT,f*.36),foot)
		shad[i].position=Vector3(foot.x,.002,foot.z)
		var shoulder=g.vec(joints[j]).lerp(chest.to_global(Vector3(.204*k,.35,0)),f)
		var grip=clampf(1.35+2.65*k*p.grip,0,1)
		var hand=g.vec(joints[j+2])
		if grip>=.999:
			var shift=(1.-smoothstep(0.,1.,absf(p.grip)*2.4))*.038
			hand=blade.transform*Vector3(0,0,-k*shift)
		var elbow=g.vec(joints[j+1])
		if s.finish>=0 and (s.p[0].hp<=0 or s.p[1].hp<=0):
			hand=hand.lerp(chest.to_global(Vector3(k*.225,.205,-.18)),f)
			hand=hand.lerp(blade.position,grip)
			elbow=solve(shoulder,hand,.364,.348,root.basis*Vector3(k*.68,-1,.28))
		arms[i][0].visible=not first
		arms[i][1].visible=true
		arms[i][2].visible=true
		g.align(arms[i][0],elbow,shoulder)
		g.align(arms[i][1],hand,elbow)
		# Keep the free glove continuous with its wrist instead of pointing
		# it back along the sleeve. Rotate the gripping palm around local Z.
		var direction=elbow.direction_to(hand)
		var up=Vector3.UP if absf(direction.y)<.98 else root.basis.z
		var free_basis=Basis.looking_at(direction,up)*Basis(Vector3.FORWARD,k*.31)
		var hold_basis=blade.basis*Basis(Vector3.BACK,k*.40)
		arms[i][2].transform=Transform3D(free_basis.slerp(hold_basis,grip).orthonormalized(),hand)
