extends Node3D
# Blood that has left the body: drops falling from wounds, and where they
# land, a stain on the paving. For the eye only; how much runs is decided by
# the simulation. (It does not flow along the channels yet.)
const CELLS=384
const HALF=6.
const MOST=700
var drops=[]
var field
var texture
var dirty=false
var since=0.
var multi
var rng=RandomNumberGenerator.new()
var paving

func setup(material):
	paving=material
	field=PackedFloat32Array()
	field.resize(CELLS*CELLS*4)
	clear()
	multi=MultiMeshInstance3D.new()
	var m=MultiMesh.new()
	m.transform_format=MultiMesh.TRANSFORM_3D
	var s=SphereMesh.new()
	s.radial_segments=8
	s.rings=4
	s.radius=.5
	s.height=1.
	var c=StandardMaterial3D.new()
	c.albedo_color=Color(.36,.012,.010)
	c.roughness=.12
	s.material=c
	m.mesh=s
	m.instance_count=MOST
	m.visible_instance_count=0
	multi.multimesh=m
	multi.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	add_child(multi)

func clear():
	drops=[]
	field.fill(0.)
	for i in range(3,field.size(),4):
		field[i]=-1.
	var image=Image.create_from_data(CELLS,CELLS,false,Image.FORMAT_RGBAF,field.to_byte_array())
	texture=ImageTexture.create_from_image(image)
	paving.set_shader_parameter("spill",texture)
	dirty=false

func throw(at,velocity,size):
	if drops.size()<MOST:
		drops.append([at,velocity,size])

# From a wound that loses so much, over so long.
func bleed(at,out,rate,dt):
	var many=rate*dt*1300.
	var n=int(many)+(1 if rng.randf()<many-int(many) else 0)
	for i in mini(n,12):
		var spurt=clampf(rate*42.,.15,2.6)
		throw(at+out*.012,out*spurt*rng.randf_range(.5,1.1)+Vector3(rng.randfn(0.,.18),rng.randfn(.1,.18),rng.randfn(0.,.18)),rng.randf_range(.006,.013))

func splash(at,way,strength):
	for i in int(clampf(strength*30.,4.,46.)):
		throw(at,way*rng.randf_range(.4,2.4)+Vector3(rng.randfn(0.,.7),rng.randfn(.5,.6),rng.randfn(0.,.7)),rng.randf_range(.004,.012))

func land(p,size,speed):
	var g=(Vector2(p.x,p.z)+Vector2(HALF,HALF))/(2.*HALF)*CELLS
	var reach=clampf(size*150.+speed*.12,.6,2.6)
	for y in range(int(g.y-reach),int(g.y+reach)+1):
		for x in range(int(g.x-reach),int(g.x+reach)+1):
			if x<0 or y<0 or x>=CELLS or y>=CELLS:
				continue
			var d=Vector2(x+.5,y+.5).distance_to(g)/reach
			if d<1.:
				var k=(y*CELLS+x)*4+2
				field[k]=minf(field[k]+(1.-d*d)*size*9.,1.2)
	dirty=true

func advance(dt):
	var left=[]
	for d in drops:
		d[1].y-=9.81*dt
		d[0]+=d[1]*dt
		if d[0].y<=.004:
			land(d[0],d[2],d[1].length())
		else:
			left.append(d)
	drops=left
	since+=dt
	if dirty and since>.08:
		since=0.
		dirty=false
		texture.update(Image.create_from_data(CELLS,CELLS,false,Image.FORMAT_RGBAF,field.to_byte_array()))
	var m=multi.multimesh
	m.visible_instance_count=drops.size()
	for i in drops.size():
		var d=drops[i]
		var v=d[1]
		var long=clampf(1.+v.length()*.35,1.,3.)
		var up=v.normalized() if v.length()>.1 else Vector3.UP
		var side=up.cross(Vector3.RIGHT if absf(up.x)<.9 else Vector3.FORWARD).normalized()
		m.set_instance_transform(i,Transform3D(Basis(side*d[2],up*d[2]*long,side.cross(up)*d[2]),d[0]))
