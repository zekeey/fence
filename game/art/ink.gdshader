shader_type spatial;
render_mode unshaded, cull_front, shadows_disabled;
// The ink line round whoever fights and what he holds: the same mesh once more, a little fatter, seen from within.
// It keeps about the same width on the screen, near or far.
#include "res://art/carried.gdshaderinc"
uniform vec3 ink : source_color = vec3(.075, .070, .095);
uniform float width = 1.0;            // 1 for a man; less for what is fine.
void vertex() {
	if (carried) carry(VERTEX, NORMAL, CUSTOM0, CUSTOM1);
	float far = length((MODELVIEW_MATRIX * vec4(VERTEX, 1.0)).xyz);
	VERTEX += NORMAL * width * clamp(far * .00125, .0009, .0055);
}
void fragment() {
	ALBEDO = ink;
}
