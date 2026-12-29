shader_type spatial;
render_mode cull_disabled;
#include "res://art/style.gdshaderinc"
// Anything of one colour that is neither stone, steel nor a man: iron, leather, wood, a drop of blood.
uniform vec3 tint : source_color = vec3(.5);
uniform float rough = .8;
uniform float metal = 0.0;
void fragment() {
	ALBEDO = tint;
	ROUGHNESS = rough;
	METALLIC = metal;
}
