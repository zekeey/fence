extends Node3D
const G=preload("res://view/mesh.gd")
var g=G.new()
var actors=[]
var camera

func _ready():
	var env=WorldEnvironment.new()
	env.environment=Environment.new()
	env.environment.background_mode=Environment.BG_COLOR
	env.environment.background_color=Color("aab7c0")
	env.environment.ambient_light_source=Environment.AMBIENT_SOURCE_COLOR
	env.environment.ambient_light_color=Color("d9e6f0")
	env.environment.ambient_light_energy=.48
	add_child(env)
	var sun=DirectionalLight3D.new()
	add_child(sun)
	sun.rotation_degrees=Vector3(-48,-25,12)
	sun.shadow_enabled=true
	sun.light_energy=.76
	g.box(self,Vector3(0,-.04,0),Vector3(18,.08,18),"5a6168")
	for i in range(-7,8):
		g.box(self,Vector3(i,.001,0),Vector3(.009,.002,14),"4b5158")
		g.box(self,Vector3(0,.001,i),Vector3(14,.002,.009),"4b5158")
	for color in ["264663","d2ab70"]:
		var n=g.node(self)
		g.oval(n,Vector3(0,1.195,0),Vector3(.43,.642,.38),color)
		g.oval(n,Vector3(0,1.65,0),Vector3(.26,.33,.26),color)
		for k in [-1,1]:
			g.rod(n,Vector3(.10*k,1,0),Vector3(.16*k,.11,-.25*k),.088,color)
			g.oval(n,Vector3(.16*k,.08,-.25*k),Vector3(.14,.16,.28),color)
		g.rod(n,Vector3(-.18,1.4,0),Vector3(-.26,1.02,.22),.068,color)
		var arm=g.rod(self,Vector3.ZERO,Vector3.UP,.06,color)
		actors.append([n,g.sword(self),arm])
	camera=Camera3D.new()
	add_child(camera)
	camera.fov=39

func show_frame(state):
	for i in 2:
		var p=state.p[i]
		var a=actors[i]
		a[0].position=g.vec(p.pos)
		a[0].rotation.y=-p.face
		g.place_sword(a[1],p)
		g.align(a[2],a[0].to_global(Vector3(.18,1.4,0)),g.vec(p.hand))
	var centre=(actors[0][0].position+actors[1][0].position)*.5
	camera.position=centre+Vector3(maxf(4.2,actors[0][0].position.distance_to(actors[1][0].position)*1.03),2.3,1.1)
	camera.look_at(centre+Vector3.UP)
