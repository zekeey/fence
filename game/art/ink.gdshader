shader_type spatial;
render_mode unshaded, cull_front, shadows_disabled;
// The ink line round whoever fights and what he holds: the same mesh once more, a little fatter, seen from within.
// It keeps about the same width on the screen, near or far.
#include "res://art/carried.gdshaderinc"
uniform vec3 ink : source_color = vec3(.075, .070, .095);
uniform float width = 1.0;            // 1 for a man; less for what is fine.
// Where he is cut open (art/body.gdshader): through a hole in his cape the line of what lies under it would be a black patch.
uniform int holes = 0;
uniform vec4 hole_from[16];
uniform vec4 hole_to[16];
uniform vec4 hole_edge[16];
varying vec3 world;
void vertex() {
	if (carried) carry(VERTEX, NORMAL, CUSTOM0, CUSTOM1);
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	float far = length((MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz);
	VERTEX += NORMAL * width * clamp(far * .00125, .0009, .0055);
}
void fragment() {
	for (int i = 0; i < min(holes, 16); i++) {
		vec3 line = hole_to[i].xyz - hole_from[i].xyz;
		vec3 along = normalize(line + vec3(1e-6));
		vec3 d = world - hole_from[i].xyz;
		float s = dot(d, along);
		vec3 off = d - along * s;
		float e = dot(off, hole_edge[i].xyz), f = dot(off, cross(along, hole_edge[i].xyz));
		if (abs(e) < hole_edge[i].w + .006 && abs(f) < hole_from[i].w + .008 && s > -.06 && s < .06) discard;
	}
	ALBEDO = ink;
}
