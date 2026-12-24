extends "res://view/sword.gd"
# The dagger each wears behind his left hip, and the sheath it leaves there. The middle of its grip
# is its own middle, and its blade goes up +Y from the cross, as in the simulation (core/clinch.cpp).
const LONG=.235
const GRIP=.052          # From the middle of the grip to the cross.
var sheath
var stained=0.

func make(figure):
	for c in get_children(): c.queue_free()
	if sheath!=null and is_instance_valid(sheath): sheath.queue_free()
	coat=0.
	bloody_at=-1.
	length=LONG
	var up=Vector3(0,-GRIP,0)
	var m=ShaderMaterial.new()
	m.shader=preload("res://art/steel.gdshader")
	m.set_shader_parameter("tip",LONG+GRIP)
	steel=m
	parts={}
	var bright=metal("c3c8ce",.26)
	put(blade({"name":"rapier","blade":LONG,"width0":.0125,"width1":.0055,"thick":.0036,"curve":0.}),m,up)
	# Short quillons bent a little to the blade, a corded grip, a ball.
	put(tube([Vector3(0,.012,-.050),Vector3(0,.002,-.026),Vector3(0,0,0),Vector3(0,.002,.026),Vector3(0,.012,.050)],.0040),bright,up)
	put(turned([[.0105,-.006],[.0125,0.],[.0105,.007],[.006,.010]]),bright,up)
	put(grip({"grip_r":.0135},-.096,.0009,16.),dull("231a17",.6),up)
	put(turned([[0.,-.124],[.009,-.122],[.0150,-.114],[.0150,-.106],[.010,-.098],[.008,-.094]]),bright,up)
	for mat in parts:
		var n=MeshInstance3D.new()
		n.mesh=parts[mat].commit()
		n.material_override=mat
		add_child(n)
	# The sheath stays at his belt.
	sheath=Node3D.new()
	var s=MeshInstance3D.new()
	s.mesh=turned([[0.,GRIP+LONG+.012],[.005,GRIP+LONG+.008],[.0085,GRIP+LONG-.02],[.0145,GRIP+.05],[.0165,GRIP+.006],[.0165,GRIP+.003]],14)
	s.material_override=dull("2a1c15",.55)
	s.scale=Vector3(.62,1,1)
	sheath.add_child(s)
	sheath.transform=Transform3D(Basis(Vector3(0,0,1),-.35)*Basis(Vector3(1,0,0),PI-.62),Vector3(-.155,.050,.055))
	figure.parts[figure.PELVIS].add_child(sheath)

func set_at(d):
	transform=Transform3D(Basis(Quaternion(d[4],d[5],d[6],d[7]).normalized()),Vector3(d[1],d[2],d[3]))
