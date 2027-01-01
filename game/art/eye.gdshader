shader_type canvas_item;
render_mode unshaded;
// Blood that runs down into one eye: wet, thick at the brow and at the side, with runs that creep down. What lies
// behind it is seen through its thin places.
uniform float much = 1.0;          // 1 .. 3, as his head is hurt.
uniform float left = 1.0;          // Which eye.
uniform float t = 0.0;
uniform float gore = 1.0;
uniform vec2 size = vec2(1280.0, 800.0);
float hash(vec2 p){ return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }
float noise(vec2 p){
	vec2 i = floor(p), f = fract(p);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1, 0)), f.x), mix(hash(i + vec2(0, 1)), hash(i + vec2(1, 1)), f.x), f.y);
}
// How thick it stands there. (In heights of the screen; x from the side of that eye.)
float thick(vec2 p){
	float wide = .060 + .038 * much;
	float side = 1.0 - p.x / (wide * (.75 + .5 * noise(vec2(p.y * 3.0, 4.0))));
	float brow = 1.0 - p.y / (.030 + .018 * much) - p.x / (wide * 3.6);
	float h = max(side, brow) + (noise(p * vec2(26.0, 7.0)) - .5) * .5 + (noise(p * vec2(70.0, 24.0)) - .5) * .18;
	// Runs: each down a way of its own, with a bead at its end.
	for (int i = 0; i < 9; i++) {
		float k = float(i);
		float a = hash(vec2(k, 1.0)), b = hash(vec2(k, 2.0)), c = hash(vec2(k, 3.0));
		if (k >= 3.0 + 2.0 * much) break;
		float x = wide * 2.9 * a * a + .01;
		x += (noise(vec2(p.y * 9.0, k * 7.0)) - .5) * .018;
		float end = (.16 + .30 * b) * (.7 + .25 * much) + .05 * sin(t * (.10 + .1 * c) + k);
		float w = (.0035 + .0060 * c) * (1.0 + .5 * smoothstep(end - .05, end, p.y));
		float run = 1.0 - length(vec2(p.x - x, max(0.0, p.y - end))) / w;
		h = max(h, run * .8);
	}
	return h;
}
void fragment(){
	vec2 p = UV * size / size.y;
	if (left < .5) p.x = size.x / size.y - p.x;
	if (gore < .5) {
		float wide = (.060 + .038 * much) * 2.2;
		COLOR = vec4(.03, .03, .035, .80 * (1.0 - smoothstep(0.0, wide, p.x)));
	} else {
	float h = thick(p);
	if (h < .01) discard;
	float e = .0022;
	vec2 lean = vec2(thick(p + vec2(e, 0.0)) - h, thick(p + vec2(0.0, e)) - h) / e;
	vec3 n = normalize(vec3(-lean * .030 * (1.0 - smoothstep(.0, .8, h) * .6), 1.0));
	float cover = smoothstep(.02, .10, h);
	vec3 c = mix(vec3(.55, .035, .028), vec3(.27, .010, .012), smoothstep(.05, .65, h));
	c *= .75 + .35 * max(0.0, dot(n, normalize(vec3(-.4, -.7, .6))));
	float gleam = pow(max(0.0, dot(n, normalize(vec3(-.35, -.55, .75)))), 42.0);
	COLOR = vec4(c + vec3(.55, .48, .46) * gleam * .55, cover * mix(.62, .93, smoothstep(.05, .6, h)) * min(1.0, 1.35 - p.x * .7));
	}
}
