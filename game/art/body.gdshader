shader_type spatial;
render_mode cull_disabled;
// Plain shell with open wounds. Each wound is a flat channel in world space,
// as wide and thin as the blade that made it. Everything inside it is
// removed, so one that goes right through can be seen through.
uniform vec3 tint : source_color = vec3(.5);
uniform vec3 drained : source_color = vec3(.4, .28, .3);
uniform float drain = 0.0;
uniform float rough = .5;
uniform float metal = .08;
uniform float fade = 1.0;
uniform int holes = 0;
// Start and half thickness, end and how raw it is, edge direction and half width.
uniform vec4 hole_from[16];
uniform vec4 hole_to[16];
uniform vec4 hole_edge[16];
// A clean cut. Everything in front of the plane has gone.
uniform bool severed = false;
uniform vec4 plane = vec4(0.0, 1.0, 0.0, 1000.0);
uniform vec3 inside : source_color = vec3(.30, .030, .026);
// Wedges left by chops: the deepest edge, the way out with how wide it gapes,
// and the line of the blade with how far the cut reaches.
uniform int wedges = 0;
uniform vec4 wedge_root[6];
uniform vec4 wedge_open[6];
uniform vec4 wedge_line[6];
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
	if (severed && dot(world, plane.xyz) > plane.w) {
		discard;
	}
	float raw = 0.0;
	for (int i = 0; i < min(wedges, 6); i++) {
		vec3 q = world - wedge_root[i].xyz;
		float y = dot(q, wedge_open[i].xyz);
		float l = dot(q, wedge_line[i].xyz);
		float s = abs(dot(q, cross(wedge_open[i].xyz, wedge_line[i].xyz)));
		if (y > -.004 && y < wedge_root[i].w && abs(l) < wedge_line[i].w) {
			float gape = max(y, 0.0) * wedge_open[i].w + .0012;
			if (s < gape) {
				discard;
			}
			raw = max(raw, 1.0 - smoothstep(0.0, .006, s - gape));
		}
	}
	float inner = 0.0;
	for (int i = 0; i < min(holes, 16); i++) {
		vec3 a = hole_from[i].xyz;
		vec3 line = hole_to[i].xyz - a;
		float reach = max(length(line), 1e-5);
		vec3 along = line / reach;
		float s = dot(world - a, along);
		vec3 off = world - a - along * s;
		float e = dot(off, hole_edge[i].xyz);
		float f = length(off - hole_edge[i].xyz * e);
		float past = max(s - reach, -s);
		vec2 size = vec2(hole_edge[i].w, hole_from[i].w);
		float d = length(vec2(e, f) / size);
		if (d < 1.0 && past <= 0.0) {
			discard;
		}
		if (past < .004) {
			// A few millimetres of raw skin around the opening.
			float skin = length(vec2(e, f) / (size + vec2(.0042, .0034)));
			raw = max(raw, (1.0 - smoothstep(.62, 1.0, skin)) * hole_to[i].w);
		} else if (s > reach && past < .30 && d < 1.5) {
			inner = max(inner, 1.0 - smoothstep(.24, .30, past));
		}
	}
	ALBEDO = mix(tint, drained, drain * .8);
	ROUGHNESS = rough;
	METALLIC = metal;
	ALBEDO = mix(ALBEDO, vec3(.27, .020, .017), raw);
	ROUGHNESS = mix(ROUGHNESS, .32, raw);
	ALBEDO = mix(ALBEDO, vec3(.10, .012, .010), inner);
	if (!FRONT_FACING) {
		// Through a clean cut the far wall stands in for the cut face.
		ALBEDO = severed ? inside : vec3(.10, .014, .012);
		ROUGHNESS = .7;
		METALLIC = 0.0;
	}
}
