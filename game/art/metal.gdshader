shader_type spatial;
render_mode cull_disabled;
#include "res://art/style.gdshaderinc"
// Hilts and fittings: bright metal, that mirrors a court which is told to it.
uniform vec3 tint : source_color = vec3(.80, .82, .85);
uniform float rough = .25;
uniform float mirror = 1.0;
void fragment() {
	vec3 n = normalize(NORMAL);
	vec3 r = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, n), 0.0)).xyz;
	float edge = pow(1.0 - clamp(dot(n, VIEW), 0.0, 1.0), 4.0);
	// The inside, by the hand, lies in its own shade.
	float shade = FRONT_FACING ? 1.0 : .30;
	ALBEDO = tint * .55 * shade;
	METALLIC = .75;
	ROUGHNESS = rough;
	EMISSION = mix(tint, vec3(1.0), edge * .6) * style_mirror(r, rough) * mirror * shade * .62;
}
