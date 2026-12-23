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
// Blood running from wounds: place and length of the run, outward
// direction and how wet it is, and the way it ran. That was down when the
// wound was made and turns with the body, so the run stays on the skin.
uniform int bleeds = 0;
uniform vec4 bleed_at[12];
uniform vec4 bleed_out[12];
uniform vec3 bleed_way[12];
uniform float gore = 1.0;
varying vec3 world;
float wave(float x){ return fract(sin(x)*43758.5453); }
float lane(float x){ float i=floor(x); float f=fract(x); f=f*f*(3.-2.*f); return mix(wave(i),wave(i+1.),f); }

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
	float blood = 0.0;
	float fresh = 0.0;
	for (int i = 0; i < min(bleeds, 12); i++) {
		vec3 d = world - bleed_at[i].xyz;
		float reach = bleed_at[i].w;
		// Only on the side the wound faces.
		if (dot(d, bleed_out[i].xyz) < -.035) continue;
		float near = 1.0 - smoothstep(.012, .028 + reach * .06, length(d));
		vec3 way = bleed_way[i];
		vec3 outward = bleed_out[i].xyz;
		// Down the skin: the way it ran, without any part into the body.
		way = normalize(way - outward * dot(way, outward) + vec3(1e-5));
		vec3 side = normalize(cross(way, outward) + vec3(1e-5));
		float below = dot(d, way);
		float run = 0.0;
		for (int k = 0; k < 3; k++) {
			float seed = float(i * 3 + k) * 7.13;
			float offset = (float(k) - 1.0) * .011 + (wave(seed) - .5) * .008;
			float wiggle = (lane(below * 38.0 + seed) - .5) * .009;
			float across = abs(dot(d, side) - offset - wiggle);
			float long = reach * (.55 + .45 * wave(seed + 2.0));
			// Thinner as it runs, ending in a bead where it has stopped.
			float width = (.003 + .0025 * wave(seed + 1.0)) * (1.15 - .55 * clamp(below / max(long, .01), 0.0, 1.0));
			float head = 1.0 - smoothstep(long * .9, long, below);
			float bead = 1.0 - smoothstep(width * 1.3, width * 2.0, length(vec2(across, below - long * .92)));
			run = max(run, max((1.0 - smoothstep(width * .6, width, across)) * step(-.01, below) * head, bead * step(.02, long)));
		}
		float here = max(near, run);
		blood = max(blood, here);
		fresh = max(fresh, here * bleed_out[i].w);
	}
	blood *= gore;
	ALBEDO = mix(ALBEDO, mix(vec3(.16, .022, .016), vec3(.28, .012, .010), fresh), blood);
	ROUGHNESS = mix(ROUGHNESS, mix(.5, .12, fresh), blood);
	METALLIC = mix(METALLIC, 0.0, blood);
	if (!FRONT_FACING) {
		// Through a clean cut the far wall stands in for the cut face.
		ALBEDO = severed ? inside : vec3(.24, .035, .03);
		ROUGHNESS = .7;
		METALLIC = 0.0;
	}
}
