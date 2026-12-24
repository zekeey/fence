extends MeshInstance3D
# The air a blade has just torn: bright along the steel and gone at once behind
# it, wide and clear only as far as the point is really fast. A thrust, which
# goes along itself, leaves no more than a line.
var points=[]            # [near the hand, the point, how fresh, how fast 0..1, how far across itself 0..1]
var band=ImmediateMesh.new()
var weight=1.            # .5 a light cut .. 1.6 all he has.
var was=null             # The point as it was last seen,
var struck=false         # and whether he was striking then.
var pace=0.              # How fast it goes, m/s, eased.
const LASTS=.105
const SLOW=3.            # m/s: below this nothing is seen,
const FAST=16.           # and here all of it;
const THRUST=8.          # going along itself a blade is never so quick, and this is much.
const FINE=5             # Steps drawn between two places seen, so that a quick arc stays round.
const AIR=Color(.90,.95,1.)
const GLINT=Color(1.,.985,.95)

func _ready():
	mesh=band
	cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	var m=StandardMaterial3D.new()
	m.shading_mode=BaseMaterial3D.SHADING_MODE_UNSHADED
	m.transparency=BaseMaterial3D.TRANSPARENCY_ALPHA
	m.vertex_color_use_as_albedo=true
	m.cull_mode=BaseMaterial3D.CULL_DISABLED
	m.no_depth_test=false
	material_override=m

func clear():
	points=[]
	was=null
	struck=false
	pace=0.
	band.clear_surfaces()

func follow(low,high,striking,dt):
	if dt>0.:
		var lasts=LASTS*lerpf(.8,1.25,clampf((weight-.5)/1.1,0.,1.))
		for p in points:
			p[2]-=dt/lasts
		# One spent place is kept, for the tail to run out to.
		while points.size()>1 and points[1][2]<=0.:
			points.pop_front()
		if points.size()==1 and points[0][2]<=0.:
			points.clear()
		var way=high-was if was!=null else Vector3.ZERO
		pace=lerpf(pace,way.length()/dt,1.-exp(-dt*60.))
		if striking:
			if not struck: points.clear()
			var across=0.
			if way.length()>.0005:
				var along=absf(way.normalized().dot((high-low).normalized()))
				across=1.-smoothstep(.72,.95,along)
			points.append([low,high,1.,smoothstep(SLOW*lerpf(.6,1.,across),lerpf(THRUST,FAST,across),pace),across])
		was=high
		struck=striking
	draw()

# A smooth way from b to c, coming from a and going on to d.
func between(a,b,c,d,u):
	return .5*(2.*b+(c-a)*u+(2.*a-5.*b+4.*c-d)*u*u+(3.*b-a-3.*c+d)*u*u*u)

func draw():
	band.clear_surfaces()
	var n=points.size()
	if n<2:
		return
	var rows=[]
	for i in n-1:
		var a=points[maxi(i-1,0)]
		var b=points[i]
		var c=points[i+1]
		var d=points[mini(i+2,n-1)]
		for k in FINE+(1 if i==n-2 else 0):
			var u=float(k)/FINE
			rows.append([between(a[0],b[0],c[0],d[0],u),between(a[1],b[1],c[1],d[1],u),clampf(lerpf(b[2],c[2],u),0.,1.),lerpf(b[3],c[3],u),lerpf(b[4],c[4],u)])
	if rows[-1][3]<.01 and rows[0][3]<.01:
		return
	var much=clampf(weight,.3,1.8)
	# The sheet of air: dense at the point, thin toward the hand, narrowing as it ages.
	band.surface_begin(Mesh.PRIMITIVE_TRIANGLES)
	for i in rows.size()-1:
		var x=sheet(rows[i],much)
		var y=sheet(rows[i+1],much)
		for k in 3:
			for v in [x[k],x[k+1],y[k+1],x[k],y[k+1],y[k]]:
				band.surface_set_color(v[1])
				band.surface_add_vertex(v[0])
	band.surface_end()
	# The line the point itself has drawn, turned to the eye.
	var eye=get_viewport().get_camera_3d()
	if eye==null:
		return
	band.surface_begin(Mesh.PRIMITIVE_TRIANGLE_STRIP)
	for i in rows.size():
		var r=rows[i]
		var way=rows[mini(i+1,rows.size()-1)][1]-rows[maxi(i-1,0)][1]
		var out=way.cross(eye.global_position-r[1])
		out=out.normalized() if out.length_squared()>1e-12 else Vector3.UP
		# (Behind a cut it is gone almost at once, or it would look drawn with a pen.)
		var thick=lerpf(.0036,.0060,r[4])*(.6+.4*much)*r[3]*pow(r[2],.8)
		var c=GLINT
		c.a=clampf(lerpf(.62,.55,r[4])*(.55+.45*much)*r[3]*pow(r[2],lerpf(1.6,3.4,r[4])),0.,.9)
		for s in [-1.,1.]:
			band.surface_set_color(c)
			band.surface_add_vertex(r[1]+out*thick*s)
	band.surface_end()
	# And the steel itself, catching the light where it leads.
	var r=rows[-1]
	var lit=clampf((.35+.5*much)*r[3]*r[4]*r[2]*r[2],0.,.9)
	if lit<.02:
		return
	band.surface_begin(Mesh.PRIMITIVE_TRIANGLE_STRIP)
	var out=(r[1]-r[0]).cross(eye.global_position-r[1]).normalized()
	for v in [[0.,.0010,0.],[.35,.0030,.45],[.8,.0042,1.],[1.,.0012,.8]]:
		for s in [-1.,1.]:
			var c=GLINT
			c.a=lit*v[2]
			band.surface_set_color(c)
			band.surface_add_vertex(r[0].lerp(r[1],v[0])+out*v[1]*s)
	band.surface_end()

# Across the sheet at one moment: four places from the point inward, each with its colour.
func sheet(r,much):
	var fresh=r[2]
	var wide=clampf((.35+.65*r[3])*(.70+.30*much)*pow(fresh,.55),0.,1.15)
	var full=clampf(.70*(.45+.55*much)*r[3]*r[4],0.,.90)
	# Bright against the steel, and falling off quickly behind it.
	var a=full*(.35*fresh*fresh+.65*pow(fresh,5.))
	var res=[]
	for v in [[0.,1.],[.10,.80],[.50,.40],[1.,0.]]:
		var c=AIR
		c.a=a*v[1]
		res.append([r[1].lerp(r[0],v[0]*wide),c])
	return res
