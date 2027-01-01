shader_type spatial;
render_mode skip_vertex_transform, cull_disabled, depth_draw_never;
#include "res://art/style.gdshaderinc"
// Blood in the air. Each bit of it is told once, as it leaves the wound (view/blood.gd): from where, how fast and when.
// Where it is now is worked out here, so that hundreds of them cost the game nothing while they fly. A bit is drawn from
// where it is back to where the one behind it is: so a jet hangs together as one cord, which thins and breaks into drops.
uniform float now = 0.0;
uniform float gore = 1.0;
varying flat vec4 info;            // Half its length and its radius, m; its seed; 1 if it is mist, and below 0, as far as it still hangs together.
varying vec2 on;                   // The place on it, m.
varying flat float seen;
varying flat float gleams;          // Whether it is thick enough, seen from there, to catch the light.
varying flat vec3 ahead;
varying flat vec3 aside;
varying flat vec3 toward;
float hash(float n){ return fract(sin(n * 91.17) * 43758.5453); }
float hash2(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p){
	vec2 i = floor(p), f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash2(i), hash2(i + vec2(1, 0)), f.x), mix(hash2(i + vec2(0, 1)), hash2(i + vec2(1, 1)), f.x), f.y);
}
// Thrown so, and held back by the air (view/blood.gd, at_time, is the same).
vec3 flown(vec3 from, vec3 fast, float held, float t){
	vec3 sinks = vec3(0.0, -9.81 / held, 0.0);
	return from + (fast - sinks) * (1.0 - exp(-held * t)) / held + sinks * t;
}
void vertex(){
	vec3 from = MODEL_MATRIX[3].xyz;
	vec3 fast = MODEL_MATRIX[0].xyz;
	vec3 when = MODEL_MATRIX[1].xyz;       // When it left, how long it lasts, how thick it is.
	vec3 kind = MODEL_MATRIX[2].xyz;       // How the air holds it, how far behind the next one is, and its seed: over 1, mist.
	float age = now - when.x;
	float fresh = age / max(when.y, .001);
	vec3 eye = CAMERA_POSITION_WORLD;
	seen = gore;
	gleams = 0.0;
	if (age <= 0.0 || fresh >= 1.0 || gore < .5) {
		VERTEX = vec3(0.0, 0.0, 9.0);
	} else if (kind.z >= 1.0) {
		vec3 at = flown(from, fast, kind.x, age);
		float big = when.z * (1.0 + kind.y * (1.0 - exp(-5.0 * age)));
		info = vec4(big, big, kind.z - 1.0, 1.0);
		toward = normalize(eye - at);
		aside = normalize(cross(vec3(0.0, 1.0, 0.0), toward));
		ahead = cross(toward, aside);
		on = VERTEX.xy * big;
		// (Nothing of it hangs before the eye itself.)
		seen *= min(1.0, age * 30.0) * pow(1.0 - fresh, 1.4) * smoothstep(.35, 1.1, distance(eye, at));
		VERTEX = (VIEW_MATRIX * vec4(at + aside * on.x + ahead * on.y, 1.0)).xyz;
	} else {
		vec3 head = flown(from, fast, kind.x, age);
		vec3 tail = kind.y >= 0.0 ? flown(from, fast, kind.x, max(0.0, age - kind.y)) : flown(from, fast * (1.0 + kind.y), kind.x, age);
		// By and by what held together draws up into drops.
		float whole = 1.0 - smoothstep(.12 + .20 * kind.z, .30 + .34 * kind.z, age);
		tail = mix(head - (head - tail) * .16, tail, whole);
		// (And each then goes a little way of its own.)
		vec3 strays = (vec3(hash(kind.z + .1), hash(kind.z + .4), hash(kind.z + .7)) - .5) * .34 * (1.0 - whole) * age * smoothstep(0.0, .35, when.y - age + .05);
		head += strays;
		tail += strays;
		vec3 middle = (head + tail) * .5;
		vec3 along = head - tail;
		float reach = length(along);
		vec3 flies = (fast + vec3(0.0, 9.81 / kind.x, 0.0)) * exp(-kind.x * age) - vec3(0.0, 9.81 / kind.x, 0.0);
		ahead = reach > .0004 ? along / reach : normalize(flies + vec3(0.0, -1e-4, 0.0));
		toward = normalize(eye - middle);
		aside = cross(ahead, toward);
		aside = length(aside) > .05 ? normalize(aside) : normalize(cross(toward, vec3(0.0, 1.0, .01)));
		toward = normalize(cross(aside, ahead) * sign(dot(cross(aside, ahead), toward) + 1e-6));
		// Drawn out it is thinner; and never finer than can be seen.
		float thick = when.z * mix(.62 + .5 * hash(kind.z * 3.0), mix(1.0, .60, smoothstep(.02, .16, reach)), whole);
		// (What flies right at the eye is not to fill it.)
		thick *= smoothstep(.10, 1.5, distance(eye, middle));
		float least = distance(eye, middle) * .00085;
		seen *= clamp(thick / least, .35, 1.0);
		gleams = smoothstep(4.0, 10.0, thick / least);
		thick = max(thick, least);
		info = vec4(reach * .5, thick, kind.z, -whole);
		on = VERTEX.xy * vec2(reach * .5 + thick * 1.3, thick * 1.3);
		VERTEX = (VIEW_MATRIX * vec4(middle + ahead * on.x + aside * on.y, 1.0)).xyz;
	}
	NORMAL = (VIEW_MATRIX * vec4(0.0, 1.0, 0.0, 0.0)).xyz;
}
void fragment(){
	if (info.w > .5) {
		vec2 q = on / info.x;
		float r = length(q);
		float cloud = noise(q * 2.3 + info.z * 71.0) * .6 + noise(q * 5.9 + info.z * 37.0) * .3 + noise(q * 15.0 + info.z * 13.0) * .18;
		float thick = smoothstep(.0, .75, (1.0 - r) * 1.15 + (cloud - .54) * 1.5) * (1.0 - smoothstep(.72, 1.0, r));
		ALBEDO = vec3(.30, .006, .007);
		EMISSION = ALBEDO * .16;
		ALPHA = thick * seen * .58;
		ROUGHNESS = 1.0;
		SPECULAR = 0.0;
		NORMAL = (VIEW_MATRIX * vec4(0.0, 1.0, 0.0, 0.0)).xyz;
	} else {
		float h = info.x, r = info.y;
		float u = on.x / max(h + r, 1e-5);
		// A head, and a neck behind it that is uneven.
		float whole = -info.w;
		float w = r * mix(mix(.28, 1.0, smoothstep(-1.0, .45, u)), .92, whole) * (.74 + .52 * noise(vec2(on.x / r * .40 + info.z * 50.0, info.z * 9.0)));
		vec2 q = vec2(sign(on.x) * max(abs(on.x) - h, 0.0), on.y) / max(w, 1e-5);
		float d = length(q);
		float soft = clamp(fwidth(d), .02, .6);
		float cover = 1.0 - smoothstep(1.0 - soft, 1.0 + soft * .5, d);
		if (cover < .02) discard;
		vec3 n = aside * q.y + ahead * q.x * (1.0 - whole) + toward * sqrt(max(0.0, 1.0 - min(d * d, 1.0)));
		NORMAL = normalize((VIEW_MATRIX * vec4(normalize(n), 0.0)).xyz);
		// Thin at its rim, where light comes through it, and dark in the thick of it.
		ALBEDO = mix(vec3(.24, .004, .005), vec3(.44, .013, .011), smoothstep(.30, 1.0, mix(d, abs(q.y), whole)) * .8);
		EMISSION = ALBEDO * .20;
		// (What is as rough as .72 throws no gleam: art/style.gdshaderinc.)
		ROUGHNESS = mix(.72, .12, gleams);
		ALPHA = cover * seen;
	}
}
