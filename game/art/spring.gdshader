shader_type spatial;
render_mode cull_disabled, shadows_disabled;
// Tempered steel. The hilt holds one end, the point is wherever the physics
// has it, and the blade runs in one smooth curve between them.
uniform vec3 bend = vec3(0.0);   // From where a straight blade would end.
uniform vec3 bow = vec3(0.0);    // Arch of a blade pushed end on.
uniform vec3 quiver = vec3(0.0); // Shiver after a knock.
const float GUARD = .0904;
const float POINT = .9826;

void vertex() {
	float s = clamp((-VERTEX.z - GUARD) / (POINT - GUARD), 0.0, 1.0);
	VERTEX.xy += bend.xy * (2.0 * s * s - s * s * s);
	VERTEX.z += bend.z * s;
	VERTEX += bow * sin(PI * s) * s * 1.2 + quiver * sin(2.0 * PI * s) * s;
}

void fragment() {
	ALBEDO = vec3(.80, .835, .86);
	METALLIC = .62;
	ROUGHNESS = .17;
	if (!FRONT_FACING) {
		NORMAL = -NORMAL;
	}
}
