shader_type spatial;
render_mode cull_disabled;
// Plain shell with open wound channels. Each channel is a segment in world
// space with a radius in w. Everything inside it is removed, so a blade that
// went right through leaves a hole that can be seen through.
const int MOST = 16;
uniform vec3 tint : source_color = vec3(.5);
uniform vec3 drained : source_color = vec3(.4, .28, .3);
uniform float drain = 0.0;
uniform float rough = .5;
uniform float metal = .08;
uniform float fade = 1.0;
uniform int holes = 0;
uniform float hole_bottom = 1.0;
uniform vec4 hole_from[16];
uniform vec4 hole_to[16];
varying vec3 world;

void vertex() {
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
}

void fragment() {
	if (fade < 1.0) {
		float grain = fract(52.9829189 * fract(dot(floor(FRAGCOORD.xy), vec2(.06711056, .00583715))));
		if (grain >= fade) {
			discard;
		}
	}
	float rim = 1e3;
	float inner = 0.0;
	for (int i = 0; i < min(holes, MOST); i++) {
		vec3 a = hole_from[i].xyz;
		vec3 line = hole_to[i].xyz - a;
		float reach = length(line);
		float raw_t = dot(world - a, line) / max(reach * reach, 1e-8);
		float t = clamp(raw_t, 0.0, 1.0);
		// The bottom of a channel that stops inside the body stays dark.
		float past = (raw_t - 1.0) * reach;
		if (past > 0.0 && past < .30 && distance(world, a + line * raw_t) < hole_from[i].w * 1.3) {
			inner = max(inner, 1.0 - smoothstep(.24, .30, past));
		}
		float d = distance(world, a + line * t) / hole_from[i].w;
		if (d < 1.0) {
			discard;
		}
		rim = min(rim, d);
	}
	ALBEDO = mix(tint, drained, drain * .8);
	ROUGHNESS = rough;
	METALLIC = metal;
	float raw = 1.0 - smoothstep(1.0, 1.75, rim);
	ALBEDO = mix(ALBEDO, vec3(.30, .022, .018), raw * .92);
	ROUGHNESS = mix(ROUGHNESS, .3, raw);
	ALBEDO = mix(ALBEDO, vec3(.13, .014, .012), hole_bottom * inner);
	if (!FRONT_FACING) {
		ALBEDO = vec3(.11, .016, .014);
		ROUGHNESS = .7;
		METALLIC = 0.0;
	}
}
