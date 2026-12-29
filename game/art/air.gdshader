shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled, depth_draw_never;
// Dust, and the air a blade has torn: only its own colour, and one sees through it.
void fragment() {
	ALBEDO = COLOR.rgb;
	ALPHA = COLOR.a;
}
