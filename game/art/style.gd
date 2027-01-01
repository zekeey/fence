extends RefCounted
# The look of the game and what it may cost, in one place. Whatever is drawn is made with the materials from here,
# and says what kind of thing it is with declare(); `tools/art.sh` then counts it and looks it over, and fails if
# it is over its budget or out of style. The rules in words: docs/ART_STYLE.md.

# The most each kind of thing may cost, all of it together, counted as it is drawn (the ink line round it is a second
# drawing of the same mesh, and counts): triangles, and meshes drawn at once. What is "inked" has the line round every
# part of it, and nothing else has one: so whoever fights stands out from where he stands.
const KINDS={
	"fighter":{"tris":16000,"draws":44,"inked":true},
	"sculpted":{"tris":86000,"draws":95,"inked":false},    # The uniform: a sculpted model, for a computer and not for a phone.
	"weapon":{"tris":8000,"draws":12,"inked":true},
	"dressing":{"tris":3000,"draws":20,"inked":false},     # Linen, on all of him that can have it.
	"innards":{"tris":14000,"draws":50,"inked":true},     # Seen only while a man is laid open.
	"prop":{"tris":1500,"draws":4,"inked":false},          # One thing that stands about.
	"place":{"tris":48000,"draws":45,"inked":false},       # All that is built round the fight.
	"effect":{"tris":35000,"draws":2,"inked":false},       # Blood, sparks, dust: at their very most.
}
# And a duel, two men and their swords in the court, whole and before any blood.
const SCENE_TRIS=100000
const SCENE_DRAWS=160

# The shaders there are. Each takes the light by art/style.gdshaderinc, but those that are light or ink themselves.
const SHADERS=["body","ink","metal","organ","paving","plain","steel","stone","air","spark","blood","splat","eye","marks"]
const UNLIT=["ink","air","spark","eye","marks"]

# Colours are those of old cloth, stone and leather: none glaring, none quite black or white. (The court is bright:
# what is to look white has a value of about .65.)
const BRIGHTEST=.90
const DARKEST=.06
const STRONGEST=.45      # Saturation times value.

# Pictures laid on things are drawn marks (thread, ink, folds), no photographs, and no bigger than this.
const PICTURE=1024
const PICTURES=["res://art/duellist.svg","res://art/icon.svg"]

# What kind of thing a node and all under it is. `of`: the thing it is a part of, where it hangs somewhere else.
static func declare(node,kind,name="",of=null):
	assert(KINDS.has(kind),"No such kind of thing: "+kind)
	node.set_meta("kind",kind)
	node.set_meta("called",name if name!="" else kind)
	node.set_meta("of",(of if of!=null else node).get_instance_id())

static func shader(name):
	return load("res://art/%s.gdshader" % name)

static func made(name,values={}):
	var m=ShaderMaterial.new()
	m.shader=shader(name)
	for k in values: m.set_shader_parameter(k,values[k])
	return m

static func plain(color,rough=.8,metal=0.):
	return made("plain",{"tint":Color(color),"rough":rough,"metal":metal})

static func metal(color,rough=.25,mirror=1.):
	return made("metal",{"tint":Color(color),"rough":rough,"mirror":mirror})

# The ink line round a mesh. It throws no shadow of its own.
static func ink(of,width=1.):
	var n=MeshInstance3D.new()
	n.mesh=of.mesh
	n.skin=of.skin
	n.material_override=made("ink",{"width":width})
	n.cast_shadow=GeometryInstance3D.SHADOW_CASTING_SETTING_OFF
	return n

static func fits(color):
	return color.v<=BRIGHTEST and color.v>=DARKEST and color.s*color.v<=STRONGEST
