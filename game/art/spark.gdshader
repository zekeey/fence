shader_type spatial;
render_mode unshaded, blend_add, cull_disabled, shadows_disabled, depth_draw_never;
// What is hot enough to shine: it only adds light.
void fragment() {
	ALBEDO = COLOR.rgb;
	ALPHA = COLOR.a;
}
