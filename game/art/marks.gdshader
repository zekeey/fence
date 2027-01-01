shader_type canvas_item;
render_mode unshaded;
// Every mark of the fight. One quad a mark, from (-1,-1) to (1,1), recorded once; afterwards only its transform and
// these uniforms change. Lengths are in units of the canvas, directions are unit vectors on the screen (y down).
uniform int kind = 0;                    // 0 ring, 1 aim, 2 bars, 3 opening, 4 dust.
uniform vec2 half_size = vec2(100.0);    // Half the quad: the same as the node's scale.
uniform float u = 1.0;                   // Canvas height / 800.
uniform float show = 1.0;
uniform vec4 ink : source_color = vec4(0.953, 0.929, 0.878, 1.0);
uniform vec4 edge : source_color = vec4(0.071, 0.059, 0.071, 0.60);
uniform vec4 red : source_color = vec4(1.0, 0.353, 0.20, 1.0);
uniform vec4 blue : source_color = vec4(0.561, 0.757, 0.941, 1.0);
uniform vec4 gold : source_color = vec4(0.949, 0.784, 0.404, 1.0);
uniform vec4 blood : source_color = vec4(0.702, 0.125, 0.18, 1.0);
uniform vec4 earth : source_color = vec4(0.612, 0.478, 0.306, 1.0);
// The ring.
uniform float R = 60.0;
uniform float w = 12.0;
uniform vec4 his = vec4(0.0);            // dir, fill 0..1, alpha: a cut.
uniform vec4 his_thrust = vec4(0.0);     // fill, alpha, -, -
uniform vec4 his_look = vec4(0.0);       // met 0..1 (turns blue), lit 0..1 (a feint), now 0..1, -
uniform vec4 ward = vec4(0.0);           // dir, alpha for a cut, alpha for a thrust: my parry.
uniform vec4 swing = vec4(0.0);          // dir, fill 0..1, alpha: my cut.
uniform float drawn = 0.0;               // 0 only pointing .. 1 drawn back.
uniform vec4 turn = vec4(0.0);           // time left 0..1, alpha, alpha of the perfect parry, alpha of the thin line.
uniform vec4 hint = vec4(0.0);           // dir, alpha for a side, alpha for the middle.
// The aim.
uniform vec4 aim = vec4(0.0);            // gap, alpha of the strokes, on the opening 0..1, armed 0..1
uniform vec4 meter = vec4(0.0);          // what: 1 parry again, 2 held cut, 3 lunge; value (0..1, lunge 0..3); alpha; -
// Bars.
uniform vec4 bar = vec4(1.0, 1.0, 1.0, 0.0);   // blood, blood a moment ago, breath, artery 0..1
uniform vec4 bar_form = vec4(110.0, 6.0, 2.0, 0.0); // length, height of blood, height of breath (times u), dust in hand 0..1
// The opening: half width, solid 0..1. Dust: how much, 0..1.
uniform vec2 diamond = vec2(8.0, 0.0);
uniform float dust = 0.0;
varying vec2 p;

void vertex() {
	p = VERTEX * half_size;
}

// Lays a colour over what is there. (Premultiplied till the end.)
void lay(inout vec4 c, vec3 col, float a) {
	c = vec4(col * a, a) + c * (1.0 - a);
}
// A shape of which `s` is how far inside its border one is; with a dark edge round it.
void shape(inout vec4 c, float s, vec3 col, float a, float px) {
	lay(c, edge.rgb, edge.a * a * clamp((s + 1.75 * u) / px + 0.5, 0.0, 1.0));
	lay(c, col, a * clamp(s / px + 0.5, 0.0, 1.0));
}
void plain(inout vec4 c, float s, vec3 col, float a, float px) {
	lay(c, col, a * clamp(s / px + 0.5, 0.0, 1.0));
}
float ring_at(vec2 q, float r, float thick) {
	return thick * 0.5 - abs(length(q) - r);
}
// The crescent on a circle of radius r: it meets the circle half an angle `a` to either side and is h high in the middle.
float crescent(vec2 q, vec2 dir, float r, float a, float h) {
	float k = r + h;
	float x = (r * r - k * k) / (2.0 * (r * cos(a) - k));
	return min(length(q) - r, abs(k - x) - length(q - dir * x));
}
// A piece of a band, half an angle `a` to either side.
float band(vec2 q, vec2 dir, float a, float r0, float r1) {
	float along = dot(q, dir), off = abs(dot(q, vec2(-dir.y, dir.x))), d = length(q);
	return min(min(d - r0, r1 - d), along * sin(a) - off * cos(a));
}
// A dart from the circle inward: its tail at r, l long, b half as broad there.
float dart(vec2 q, vec2 dir, float r, float l, float b) {
	float along = dot(q, dir), off = abs(dot(q, vec2(-dir.y, dir.x)));
	return min(r - along, ((along - (r - l)) * b - off * l) / sqrt(b * b + l * l));
}
float box(vec2 q, vec2 from, vec2 to) {
	return min(min(q.x - from.x, to.x - q.x), min(q.y - from.y, to.y - q.y));
}
float hash(vec2 q) {
	return fract(sin(dot(q, vec2(127.1, 311.7))) * 43758.5453);
}
float noise(vec2 q) {
	vec2 i = floor(q), f = fract(q);
	f = f * f * (3.0 - 2.0 * f);
	return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

void ring_marks(inout vec4 c, float px) {
	const float wide = 0.384;            // 22 degrees: as far to either side as a parry is accepted.
	plain(c, ring_at(p, R, 1.5 * u), ink.rgb, 0.30 * turn.w, px);
	// What a lesson wants.
	if (hint.z > 0.0) {
		float s = crescent(p, hint.xy, R * 1.34, wide, w);
		shape(c, min(s, 2.5 * u - s), ink.rgb, 0.85 * hint.z, px);
	}
	if (hint.w > 0.0) shape(c, ring_at(p, R * 0.44, 2.5 * u), ink.rgb, 0.85 * hint.w, px);
	// My turn: the gold ring runs out from the bottom up to the top.
	if (turn.y > 0.0) {
		float s = ring_at(p, R, 5.0 * u);
		if (turn.x < 0.999) s = min(s, (PI * turn.x - atan(abs(p.x), -p.y)) * R);
		shape(c, s, gold.rgb, turn.y, px);
	}
	if (turn.z > 0.0) shape(c, ring_at(p, R, 7.0 * u), blue.rgb, turn.z, px);
	// My cut, inside the ring.
	if (swing.w > 0.0) {
		float l = mix(8.0 * u, w * 1.7, drawn);
		float b = mix(5.0 * u, w * 0.75, drawn);
		float s = dart(p, swing.xy, R - 2.0 * u, l, b);
		shape(c, s, gold.rgb, swing.w * mix(0.55, 0.30, drawn), px);
		if (drawn > 0.0) plain(c, min(s, dot(p, swing.xy) - (R - 2.0 * u - l * swing.z)), gold.rgb, swing.w * drawn, px);
	}
	// My parry, inside the ring too.
	if (ward.z > 0.0) shape(c, band(p, ward.xy, wide, R - w * 0.6, R), blue.rgb, ward.z, px);
	if (ward.w > 0.0) shape(c, ring_at(p, R * 0.17, 4.0 * u), blue.rgb, ward.w, px);
	// His stroke, outside it; a thrust in the middle.
	vec3 col = mix(red.rgb, blue.rgb, his_look.x);
	if (his.w > 0.0) {
		float h = w * 1.5, grow = 2.5 * u * his_look.z;
		float s = crescent(p, his.xy, R + 1.0 * u, wide, h) + grow;
		if (his_look.y > 0.0) plain(c, s + 4.0 * u, ink.rgb, his.w * his_look.y, px);
		shape(c, s, col, 0.34 * his.w, px);
		if (his.z > 0.01) plain(c, crescent(p, his.xy, R + 1.0 * u, wide, h * his.z) + grow, col, his.w, px);
		shape(c, 3.0 * u - length(p - his.xy * R * 1.05), ink.rgb, his.w, px);
	}
	if (his_thrust.y > 0.0) {
		float s = ring_at(p, R * 0.30, 6.0 * u);
		if (his_look.y > 0.0) plain(c, s + 4.0 * u, ink.rgb, his_thrust.y * his_look.y, px);
		shape(c, s, col, 0.34 * his_thrust.y, px);
		if (his_thrust.x < 0.999) s = min(s, (PI * his_thrust.x - atan(abs(p.x), p.y)) * R * 0.30);
		plain(c, s, col, his_thrust.y, px);
		if (his_look.z > 0.0) plain(c, ring_at(p, R * 0.30, 11.0 * u), col, his_thrust.y * his_look.z, px);
		shape(c, 3.0 * u - length(p), ink.rgb, his_thrust.y, px);
	}
}

void aim_marks(inout vec4 c, float px) {
	vec3 col = mix(ink.rgb, gold.rgb, aim.z);
	vec2 q = abs(p);
	float far = max(q.x, q.y), off = min(q.x, q.y);
	float s = min(min(far - aim.x, aim.x + 8.0 * u - far), 1.25 * u - off);
	if (aim.w > 0.5) shape(c, s, col, aim.y, px);
	// (Without a sword it is only an empty circle.)
	if (aim.w > 0.5) shape(c, 1.75 * u - length(p), col, 1.0, px);
	else shape(c, ring_at(p, 5.0 * u, 2.0 * u), ink.rgb, 0.7, px);
	if (meter.x < 0.5 || meter.z <= 0.0) return;
	float r = 28.0 * u;
	float way = atan(p.x, -p.y);
	if (way < 0.0) way += TAU;
	if (meter.x < 2.5) {
		vec3 tint = meter.x < 1.5 ? blue.rgb : gold.rgb;
		float full = step(0.999, meter.y);
		shape(c, ring_at(p, r, 3.0 * u), edge.rgb, 0.35 * meter.z, px);
		s = ring_at(p, r, mix(3.0, 5.0, full) * u);
		if (full < 0.5) s = min(s, min(way, TAU * meter.y - way) * r);
		plain(c, s, tint, meter.z, px);
	} else {
		float third = TAU / 3.0;
		float k = min(floor(way / third), 2.0);
		float gap = 0.11, len = third - 2.0 * gap, at = way - k * third - gap;
		float has = clamp(meter.y - k, 0.0, 1.0);
		float thick = (has >= 0.999 ? 4.5 + 1.5 * k : 3.0) * u;
		shape(c, min(ring_at(p, r, 3.0 * u), min(at, len - at) * r), ink.rgb, 0.30 * meter.z, px);
		if (has > 0.0) plain(c, min(ring_at(p, r, thick), min(at, len * has - at) * r), gold.rgb, meter.z, px);
	}
}

void bar_marks(inout vec4 c, float px) {
	float l = bar_form.x, h = bar_form.y, b = bar_form.z;
	float gap = 5.0 * u, top = -(h + gap + b) * 0.5, x = -l * 0.5;
	vec2 at = vec2(x, top), low = vec2(x, top + h + gap);
	float s = box(p, at, at + vec2(l, h));
	if (bar.w > 0.0) plain(c, s + 3.5 * u, ink.rgb, bar.w, px);
	plain(c, s + 1.75 * u, edge.rgb, mix(edge.a, 1.0, bar.w), px);
	plain(c, box(p, at, at + vec2(l * bar.y, h)), ink.rgb, 0.85, px);
	plain(c, box(p, at, at + vec2(l * bar.x, h)), blood.rgb, 1.0, px);
	shape(c, box(p, low, low + vec2(l, b)), edge.rgb, 0.5, px);
	plain(c, box(p, low, low + vec2(l * bar.z, b)), ink.rgb, 0.9, px);
	if (bar_form.w > 0.0) shape(c, 3.5 * u - length(p - vec2(x - 13.0 * u, top + h * 0.5)), earth.rgb, bar_form.w, px);
}

void fragment() {
	float px = max(fwidth(p.x), 0.0001);
	vec4 c = vec4(0.0);
	if (kind == 0) ring_marks(c, px);
	else if (kind == 1) aim_marks(c, px);
	else if (kind == 2) bar_marks(c, px);
	else if (kind == 3) {
		float s = (diamond.x - abs(p.x) - abs(p.y)) * 0.7071;
		shape(c, min(s, 2.0 * u - s), gold.rgb, 1.0, px);
		plain(c, s, gold.rgb, 0.85 * diamond.y, px);
	} else {
		vec2 q = p / half_size.y;
		float n = noise(q * 3.0 + 7.0) * 0.6 + noise(q * 8.0) * 0.4;
		float a = smoothstep(1.0 - dust, 1.5 - dust, n + 0.22 * length(q) + 0.25 * dust);
		lay(c, earth.rgb * (0.50 + 0.25 * n), a * 0.85 * min(1.0, dust * 3.0));
	}
	COLOR = vec4(c.rgb / max(c.a, 0.0001), c.a * show);
}
