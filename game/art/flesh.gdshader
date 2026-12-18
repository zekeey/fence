shader_type spatial;
render_mode cull_disabled;
// The face of a cut. Skin at the rim, then a pale layer, then muscle.
uniform vec3 skin : source_color = vec3(.5);
uniform bool plain = false;
uniform bool clipped = false; // Keep only the side a wedge opens towards.
uniform vec3 root = vec3(0.0);
uniform vec3 open = vec3(0.0, 1.0, 0.0);
varying vec3 world;
varying vec3 at;

void vertex() {
	at = VERTEX;
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	if (clipped && dot(world - root, open) < -.003) {
		discard;
	}
	float r = length(at.xz);
	float grain = .5 + .5 * sin(at.x * 9.0 + 2.5 * sin(at.z * 6.0) + 1.3 * sin(at.x * 5.0 + at.z * 11.0));
	vec3 meat = mix(vec3(.30, .028, .024), vec3(.40, .050, .038), grain);
	vec3 c = mix(meat, vec3(.80, .60, .40), smoothstep(.925, .945, r));
	c = mix(c, skin, smoothstep(.975, .988, r));
	ALBEDO = plain ? skin * .55 : c;
	ROUGHNESS = plain ? .7 : mix(.38, .6, smoothstep(.925, .945, r));
}
