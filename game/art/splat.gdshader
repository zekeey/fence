shader_type spatial;
render_mode skip_vertex_transform, cull_disabled, depth_draw_never;
#include "res://art/style.gdshaderinc"
// The mark that blood leaves where it strikes the stone: round if it fell, a long tear with fine points before it if
// it flew, and small drops thrown on ahead. What is too much for a mark makes the pools (art/paving.gdshader).
uniform float now = 0.0;
uniform float gore = 1.0;
varying vec2 on;
varying flat vec3 along;           // Its own two axes on the floor.
varying flat vec3 across;
// Which marks are the next to go, of the two lots there are (view/blood.gd): these shrink away before they do.
uniform ivec2 next = ivec2(0);
uniform ivec2 lots = ivec2(1, 1);
varying flat vec3 info;            // When it fell, its seed, and how long it is drawn out: 1 round.
float hash(float n){ return fract(sin(n * 78.233) * 43758.5453); }
void vertex(){
	vec3 at = MODEL_MATRIX[3].xyz;
	info = MODEL_MATRIX[1].xyz;
	on = vec2(VERTEX.x, VERTEX.y);
	along = normalize(MODEL_MATRIX[0].xyz + vec3(1e-9, 0.0, 0.0));
	across = normalize(MODEL_MATRIX[2].xyz + vec3(0.0, 0.0, 1e-9));
	int lot = INSTANCE_ID < lots.x ? 0 : 1;
	int of = lot == 0 ? lots.x : lots.y;
	int left = ((INSTANCE_ID - lot * lots.x - next[lot]) % of + of) % of;
	float stays = smoothstep(0.0, 260.0, float(left));
	at += (MODEL_MATRIX[0].xyz * on.x + MODEL_MATRIX[2].xyz * on.y) * stays;
	VERTEX = now < info.x || gore < .5 ? vec3(0.0, 0.0, 9.0) : (VIEW_MATRIX * vec4(at, 1.0)).xyz;
	NORMAL = (VIEW_MATRIX * vec4(0.0, 1.0, 0.0, 0.0)).xyz;
}
// (All of it reckoned where round is round: x goes the way it flew, in breadths of the quad.)
void fragment(){
	float seed = info.y * 97.0;
	float drawn = info.z;
	vec2 p = vec2(on.x * drawn, on.y);
	// It spreads in a moment, not at once.
	float grown = .55 + .45 * smoothstep(0.0, .07, now - info.x);
	float r0 = .36 * grown;
	vec2 middle = vec2(-.42 * drawn + .05, 0.0);
	// The body: blunt where it struck, drawn to a point the way it went.
	vec2 b = p - middle;
	float far = mix(1.0, drawn * 1.5, step(0.0, b.x));
	vec2 e = vec2(b.x / far, b.y);
	float a = atan(e.y, e.x);
	float crown = .07 * sin(a * 5.0 + seed) + .06 * sin(a * 9.0 + seed * 2.3) + .05 * sin(a * 17.0 + seed * 1.7);
	float d = (length(e) - r0 * (1.0 + crown)) ;
	// Fine points all round, longest ahead.
	for (int i = 0; i < 6; i++) {
		float k = float(i);
		float way = (hash(seed + k * 3.1) - .5) * mix(6.28, 1.0, smoothstep(1.0, 2.2, drawn));
		vec2 to = vec2(cos(way), sin(way));
		float reach = r0 * (1.25 + 1.3 * hash(seed + k * 7.7)) * (1.0 + (drawn - 1.0) * .55 * max(to.x, 0.0));
		float t = clamp(dot(b, to) / reach, 0.0, 1.0);
		d = min(d, length(b - to * reach * t) - r0 * .30 * (1.0 - t) * (1.0 - t * .5) - .006);
	}
	// And what was thrown off.
	for (int i = 0; i < 7; i++) {
		float k = float(i);
		vec2 c = vec2(mix(-.9, .95, hash(seed + k * 1.7)) * drawn, (hash(seed + k * 5.3) - .5) * 1.7);
		float size = .020 + .075 * pow(hash(seed + k * 9.1), 2.5);
		d = min(d, length((p - c) / vec2(1.0 + (drawn - 1.0) * .5, 1.0)) - size);
	}
	float soft = clamp(fwidth(d), .004, .25);
	float cover = 1.0 - smoothstep(-soft, soft * .4, d);
	if (cover < .02) discard;
	float age = now - info.x;
	float dry = smoothstep(14.0, 150.0, age);
	// It stands highest within its rim, so the light catches it there.
	float rim = smoothstep(-.10, -.02, d);
	// (What is but a few dots wide throws no light: it would flicker.)
	float fine = smoothstep(.035, .11, fwidth(d));
	vec2 lean = normalize(e + vec2(1e-4)) * rim * .55 * (1.0 - dry) * (1.0 - fine);
	NORMAL = normalize((VIEW_MATRIX * vec4(normalize(vec3(0.0, 1.0, 0.0) + along * lean.x + across * lean.y), 0.0)).xyz);
	ALBEDO = mix(mix(vec3(.19, .004, .004), vec3(.31, .009, .008), rim), vec3(.115, .014, .010), dry);
	ROUGHNESS = mix(mix(.12, .62, dry), .72, fine);
	SPECULAR = mix(.6, .3, dry);
	ALPHA = cover * mix(.96, .88, dry);
}
