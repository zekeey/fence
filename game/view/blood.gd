extends Node3D
const Style=preload("res://art/style.gd")
# Blood that has left the body: drops falling from wounds, and where they
# land, a liquid that lies on the paving and runs into its joints and channels. For the eye only; how
# much runs is decided by the simulation.
const CELLS=384
const HALF=6.
const MOST=700
var drops=[]
var image
var texture
var dirty=false
var held=0.
var since=0.
var multi
var rng=RandomNumberGenerator.new()
var paving

func setup(material):
	Style.declare(self,"effect","blood")
	paving=material
	# (It works out the stone once, now and not in the middle of a duel.)
	if core!=null: core.run("floor 0")
	clear()
	multi=MultiMeshInstance3D.new()
	var m=MultiMesh.new()
	m.transform_format=MultiMesh.TRANSFORM_3D
	var s=SphereMesh.new()
	s.radial_segments=6
	s.rings=3
	s.radius=.5
	s.height=1.
	s.material=Style.plain(Color(.27,.009,.008),.12)
	m.mesh=s
	m.instance_count=MOST
	m.visible_instance_count=0
	multi.multimesh=m
	multi.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(multi)

func clear():
	drops=[]
	fallen.clear()
	quiet=99
	image=Image.create(CELLS,CELLS,false,Image.FORMAT_RGBAH)
	image.fill(Color(0,0,0,-1))
	texture=ImageTexture.create_from_image(image)
	paving.set_shader_parameter("spill",texture)
	dirty=false

# (`ml` is how much there is in it.)
func throw(at,velocity,size,ml=.05):
	if drops.size()<MOST:
		drops.append([at,velocity,size,ml])

# From a wound that loses so much, over so long.
func bleed(at,out,rate,dt,artery=false,pressed=false):
	var many=rate*dt*1300.
	var n=int(many)+(1 if rng.randf()<many-int(many) else 0)
	# (Of all his blood a man in a duel loses the half, and what is lost of it here is some 900 ml.)
	var each=0.
	held+=rate*dt*1600.
	for i in mini(n,12):
		each=held/(mini(n,12)-i)
		held-=each
		if pressed:
			# Round the edge of the hand, and down.
			var aside=out.cross(Vector3.UP).normalized() if absf(out.y)<.95 else Vector3.RIGHT
			throw(at+out*.034+aside*rng.randf_range(-.045,.045)+Vector3.DOWN*rng.randf_range(.01,.05),out*rng.randf_range(.02,.16)+aside*rng.randfn(0.,.10)+Vector3.DOWN*.1,rng.randf_range(.0045,.0085),each)
			continue
		var spurt=clampf(rate*42.,.15,2.6)
		if artery: spurt=clampf(rate*95.,.3,4.2)
		throw(at+out*.012,out*spurt*rng.randf_range(.7 if artery else .5,1.1)+Vector3(rng.randfn(0.,.18),rng.randfn(.35 if artery else .1,.18),rng.randfn(0.,.18)),rng.randf_range(.0045,.0095),each)

func splash(at,way,strength):
	for i in int(clampf(strength*30.,4.,46.)):
		throw(at,way*rng.randf_range(.4,2.4)+Vector3(rng.randfn(0.,.7),rng.randfn(.5,.6),rng.randfn(0.,.7)),rng.randf_range(.0035,.0085),.35)

# What falls is given to the floor, which is the simulation library's (bridge/spill.hpp), and flows there.
var fallen=PackedStringArray()
var core
var owed=0.
func land(d):
	fallen.append("%.3f %.3f %.4f %.2f" % [d[0].x,d[0].z,d[3],d[1].length()])

func flow(dt):
	owed=minf(owed+dt*30.,6.)
	var steps=int(owed)
	if steps<1 or core==null: return
	owed-=steps
	if fallen.is_empty() and quiet>60: return
	var tiles=JSON.parse_string(core.run("floor %d %s" % [steps," ".join(fallen)]))
	quiet=quiet+1 if fallen.is_empty() and tiles.is_empty() else 0
	fallen.clear()
	for t in tiles:
		var im=Image.create_from_data(16,16,false,Image.FORMAT_RGBAH,Marshalls.base64_to_raw(t[2]))
		image.blit_rect(im,Rect2i(0,0,16,16),Vector2i(int(t[0]),int(t[1])))
		dirty=true
var quiet=99             # How often running nothing on the floor has changed enough to be told: then it rests.
var flows=true

func advance(dt):
	var left=[]
	for d in drops:
		d[1].y-=9.81*dt
		d[0]+=d[1]*dt
		if d[0].y<=.004:
			land(d)
		else:
			left.append(d)
	drops=left
	if flows: flow(dt)
	since+=dt
	if dirty and since>.045:
		since=0.
		dirty=false
		texture.update(image)
	var m=multi.multimesh
	m.visible_instance_count=drops.size()
	for i in drops.size():
		var d=drops[i]
		var v=d[1]
		var long=clampf(1.+v.length()*.35,1.,3.)
		var up=v.normalized() if v.length()>.1 else Vector3.UP
		var side=up.cross(Vector3.RIGHT if absf(up.x)<.9 else Vector3.FORWARD).normalized()
		m.set_instance_transform(i,Transform3D(Basis(side*d[2],up*d[2]*long,side.cross(up)*d[2]),d[0]))
