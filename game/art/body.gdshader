shader_type spatial;
render_mode cull_disabled;
#include "res://art/style.gdshaderinc"
#include "res://art/carried.gdshaderinc"
// What a man is and wears. The cloth, leather and metal of him are told apart by the dye each corner of the mesh
// carries, and the thread, ink and folds on them are read from a picture of marks (red, green, blue).
// Plain shell with open wounds. Each wound is a slit in world space, as long and deep as the blade made it, and it
// gapes. Where the eye looks into one, the ray is followed in till it meets a wall of it, and what is drawn is what
// lies there, so deep under the skin: cloth, skin, fat, muscle, bone. Where the trunk is laid open the ray goes on
// through the wall of it, and the organs inside are seen (view/organs.gd).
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
// Whether it lays him open, whether it is in the chest, and how long it has been there, s.
uniform vec4 hole_more[16];
// How thick the cloth is, the skin, the fat under it, and all of it down to the hollow of the trunk, m.
uniform vec4 layers = vec4(.0012, .0025, .006, .024);
// The bone in the middle of a limb, or the skull as a shell: from, radius; to, and which (0 none, 1 a limb, 2 the skull).
// Of the chest (3) the ribs: a place, how far apart they are; and which way is up.
uniform vec4 bone_from = vec4(0.0);
uniform vec4 bone_to = vec4(0.0);
uniform vec3 under : source_color = vec3(.62, .42, .32);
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
// And how the cut lies that it comes from, and half its length.
uniform vec4 bleed_edge[12];
uniform float gore = 1.0;
// Whether he is made of parts that are moved one by one, and how this one is brought back to where it is at rest.
uniform bool parted = false;
uniform mat4 unplace = mat4(1.0);
// Where it has spattered him (view/stains.gd): the place, on him as he is at rest, and how wide, and how thick it lies there.
uniform int spots = 0;
uniform vec4 spot_at[16];
uniform float spot_much[16];
uniform float drenched = 0.0;     // A hand that is red all over from a wound it was at.
uniform bool dyed = false;        // Whether the mesh carries dyes, or is all of the one tint (linen).
uniform vec4 dyes[16] : source_color;
uniform float roughs[16];
uniform sampler2D marks : hint_default_black, filter_linear_mipmap, repeat_disable;
uniform sampler2D base_map : source_color, hint_default_white, filter_linear_mipmap;    // A picture somebody has painted on a fighter of his own: docs/FIGHTER.md.
// Dyes that are not cloth: see view/duellist.gd.
const int SKIN = 0;
const int CAPE = 3;                // (And its lining is the next.)
const int SILVER = 8;
const int STEEL = 9;
const int GEM = 10;
varying vec3 world;
varying vec3 rest;                  // The place on him, as he stands at rest: what lies on him does not swim as he moves.
float mottle(vec3 p){ return fract(sin(dot(floor(p),vec3(12.9898,78.233,37.719)))*43758.5453); }
float cloudy(vec3 p){
	vec3 i=floor(p),f=fract(p); f=f*f*(3.-2.*f);
	return mix(mix(mix(mottle(i),mottle(i+vec3(1,0,0)),f.x),mix(mottle(i+vec3(0,1,0)),mottle(i+vec3(1,1,0)),f.x),f.y),
		mix(mix(mottle(i+vec3(0,0,1)),mottle(i+vec3(1,0,1)),f.x),mix(mottle(i+vec3(0,1,1)),mottle(i+vec3(1,1,1)),f.x),f.y),f.z);
}
// The same, but of two sizes and askew: with no squares to be seen in it.
float clouds(vec3 p){
	p = mat3(vec3(.0, .80, .60), vec3(-.80, .36, -.48), vec3(-.60, -.48, .64)) * p;
	return cloudy(p) * .62 + cloudy(p.zxy * 2.13 + 7.0) * .38;
}
// How far outside the slit a place is: less than 0 within it. (It starts .03 before the skin.)
float beside(int i, vec3 p, float before, out vec3 lies){
	vec3 line=hole_to[i].xyz-hole_from[i].xyz;
	float reach=max(length(line),1e-5);
	vec3 along=line/reach;
	vec3 d=p-hole_from[i].xyz;
	float s=dot(d,along);
	vec3 off=d-along*s;
	float e=dot(off,hole_edge[i].xyz);
	float f=dot(off,cross(along,hole_edge[i].xyz));
	lies=vec3(e,f,s-.03);
	float deep=max(reach-.03,.002);
	float left=1.-clamp((s-.03)/deep,0.,1.);
	float half_e=hole_edge[i].w;
	// Widest in the middle and at the lips, closing toward its ends and its bottom.
	float gape=hole_from[i].w*sqrt(left)*sqrt(max(0.,1.-e*e/(half_e*half_e)));
	vec2 o=vec2(abs(f)-gape,abs(e)-half_e);
	return max(length(max(o,vec2(0.)))+min(max(o.x,o.y),0.),max(s-reach,-s-before));
}
float wave(float x){ return fract(sin(x)*43758.5453); }
// How cloth tears: in points, of no one size, along either side of the cut.
float tears(vec3 lies, int i){
	float x = lies.x * 125.0 + (lies.y < 0.0 ? 37.0 : 0.0) + float(i) * 11.0;
	float y = x * 2.7 + 5.0;
	return mix(wave(floor(x)), wave(floor(x) + 1.0), fract(x)) * .0034 + mix(wave(floor(y)), wave(floor(y) + 1.0), fract(y)) * .0012;
}
// Drops that have struck him: round, of every size, the closer together the thicker it lies. How far inside one a place is.
float speckle(vec3 p, float size, float much){
	vec3 i = floor(p / size), f = fract(p / size);
	float h = mottle(i + 3.7);
	vec3 c = vec3(.5) + (vec3(mottle(i + 11.3), mottle(i + 23.9), mottle(i + 41.1)) - .5) * .5;
	float r = .10 + .36 * fract(h * 7.31) * (.4 + .6 * much);
	return h < much ? 1.0 - smoothstep(r * .84, r, length(f - c)) : 0.0;
}
float lane(float x){ float i=floor(x); float f=fract(x); f=f*f*(3.-2.*f); return mix(wave(i),wave(i+1.),f); }

void vertex() {
	rest = VERTEX;
	if (carried) carry(VERTEX, NORMAL, CUSTOM0, CUSTOM1);
	world = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
	if (parted) rest = (unplace * vec4(world, 1.0)).xyz;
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
	int slot = dyed ? int(COLOR.r * 16.0) : -1;
	vec3 paint = dyed ? vec3(1.0) : texture(base_map, UV).rgb;
	vec3 cloth = dyed ? dyes[slot].rgb : tint * paint;
	float smoothed = dyed ? roughs[slot] : rough;
	float bright = dyed && slot >= SILVER ? 1.0 : 0.0;
	vec3 mark = dyed ? texture(marks, UV).rgb : vec3(0.0);
	// What lies over the rest (the cape over his breast, the lace) has a hole torn in it, and one sees what is under it.
	bool loose = dyed && COLOR.g > .5;
	bool hard = dyed && slot >= SILVER;
	float raw = 0.0;       // Flesh, between the cut and the torn edge of the cloth,
	float hem = 0.0;       // that edge,
	float soaks_ = 0.0;     // and how wet the cloth is beside it.
	float lip = 0.0;
	int into = -1;
	vec3 lies = vec3(0.0);
	float px = length(fwidth(world)) * .6 + .0001;
	float drunk = holes > 0 ? (clouds(rest * 120.0) - .5) * .016 : 0.0;
	for (int i = 0; i < min(holes, 16); i++) {
		if (loose && hard) break;
		float d = beside(i, world, loose ? .06 : .03, lies);
		if (d > .05) continue;
		float on = hole_to[i].w;
		float torn = (loose ? .0016 : layers.x > 0.0 ? .0014 : .0008) + tears(lies, i) * (layers.x > 0.0 ? .55 : .20);
		if (loose) { if (d < torn && on > .5) discard; }
		else {
			if (d < 0.0 && FRONT_FACING) into = i;
			raw = max(raw, (1.0 - smoothstep(torn - px, torn + px, d)) * on);
			lip = max(lip, (1.0 - smoothstep(.0007, .0007 + px * 1.5, d)) * on);
		}
		hem = max(hem, (1.0 - smoothstep(torn + .0008, torn + .0008 + px * 1.5, d)) * on);
		soaks_ = max(soaks_, (1.0 - smoothstep(.0045, .0052 + px, d + drunk * .5)) * on);
	}
	if (into >= 0) {
		vec3 look = normalize(world - CAMERA_POSITION_WORLD);
		vec3 along = normalize(hole_to[into].xyz - hole_from[into].xyz);
		vec3 across = cross(along, hole_edge[into].xyz);
		bool chest = hole_more[into].y > .5;
		bool open = hole_more[into].x > .5;
		bool ribs = chest && hole_more[into].x > .5 && bone_to.w > 2.5;
		bool rib = false;
		float step_ = open ? .0035 : .0022;
		float far = 0.0;
		vec3 p = world;
		for (int k = 0; k < 28; k++) {
			vec3 next = world + look * (far + step_);
			if (beside(into, next, .03, lies) > 0.0) break;
			far += step_;
			p = next;
			if (ribs) {
				float under_it = abs(dot(p - world, along));
				float beat = abs(fract(dot(p - bone_from.xyz, bone_to.xyz) / bone_from.w) - .5) * bone_from.w;
				if (under_it > .011 && under_it < .024 && beat < .0070) { rib = true; break; }
			}
			if (open && abs(dot(p - world, along)) > layers.w) discard;
		}
		// A last little way, to where it really meets the wall.
		float most = step_;
		for (int k = 0; k < 4 && !rib; k++) {
			most *= .5;
			vec3 next = world + look * (far + most);
			if (beside(into, next, .03, lies) < 0.0) { far += most; p = next; }
		}
		float ignored = beside(into, p, .03, lies);
		float deep = abs(dot(p - world, along));
		float d = deep + (clouds(p * 200.0) - .5) * .0030;
		// Under the cloth a thin pale edge of skin and fat, then flesh, darker in two steps the deeper one looks.
		float fibre = clouds(vec3(dot(p, across), dot(p, hole_edge[into].xyz), dot(p, along) * .25) * 420.0);
		vec3 c = mix(vec3(.50, .050, .040), vec3(.62, .100, .070), smoothstep(.50, .60, fibre));
		c = mix(c, vec3(.27, .018, .018), smoothstep(.0125, .0150, d));
		c = mix(c, vec3(.085, .006, .008), smoothstep(.026, .031, d));
		if (d < layers.x + layers.y + layers.z * .5) c = vec3(.60, .36, .22);
		if (d < layers.x + layers.y) c = mix(under, vec3(.50, .12, .09), .45);
		if (d < layers.x) c = cloth * .35;
		if (rib) {
			float beat = (fract(dot(p - bone_from.xyz, bone_to.xyz) / bone_from.w) - .5) * bone_from.w;
			c = mix(vec3(.74, .64, .48), vec3(.46, .25, .17), smoothstep(-.001, .001, -beat - .0022));
			c = mix(c, vec3(.34, .035, .030), smoothstep(.50, .58, clouds(p * 110.0)));
		} else if (bone_to.w > 1.5 && bone_to.w < 2.5) {
			// The head: under the skin the bone, as thick as a finger is not; within it, if the blade came so far, the brain in its folds.
			if (deep > .0036) c = mix(vec3(.80, .74, .60), vec3(.66, .52, .40), smoothstep(.50, .58, clouds(p * 120.0)));
			if (deep > .0066 && deep < .0084) c = vec3(.50, .22, .16);
			if (deep > .0112) {
				float fold = abs(clouds(p * 88.0) - .5);
				c = mix(vec3(.34, .12, .13), vec3(.76, .55, .51), smoothstep(.022, .050, fold));
			}
		} else if (bone_to.w > .5 && bone_to.w < 1.5) {
			vec3 l = bone_to.xyz - bone_from.xyz;
			float t = clamp(dot(p - bone_from.xyz, l) / max(dot(l, l), 1e-6), 0.0, 1.0);
			float r = length(p - bone_from.xyz - l * t);
			float b = bone_from.w;
			vec3 ivory = mix(vec3(.80, .74, .60), vec3(.62, .48, .36), clouds(p * 200.0));
			if (r < b) c = r < b * .45 ? vec3(.42, .12, .09) : ivory;
		}
		// Blood stands in it, the more the deeper.
		// (Only on the lower side of it: what lies there is to be seen.)
		float film = smoothstep(.60, .64, clouds(p * 95.0) + .06 * step(0.0, dot(across * lies.y, vec3(0.0, -1.0, 0.0))));
		ALBEDO = mix(c, vec3(.27, .008, .010), film * .60 * gore);
		EMISSION = ALBEDO * .22;
		vec3 n = normalize(-sign(lies.y) * across - along * .55);
		if (lies.z > (length(hole_to[into].xyz - hole_from[into].xyz) - .03) * .85) n = -along;
		NORMAL = normalize((VIEW_MATRIX * vec4(n, 0.0)).xyz);
		// It glistens, but in small lights, not all at once.
		ROUGHNESS = mix(.72, .26, smoothstep(.62, .68, clouds(p * 170.0)));
		SPECULAR = .40;
		METALLIC = 0.0;
	} else {
	// Folds lie in the shade, then the seams in ink, and over them the silver thread.
	cloth = mix(cloth, cloth * cloth * .75 + cloth * .12, mark.b * .75 * (1.0 - bright));
	cloth = mix(cloth, cloth * (bright > 0.0 ? .30 : .22), mark.g * .85);
	float thread = mark.r * (bright > 0.0 ? 0.0 : 1.0);
	cloth = mix(cloth, dyes[SILVER].rgb, thread);
	bright = max(bright, thread * .55);
	ALBEDO = mix(cloth, drained * paint, !dyed || slot == SKIN ? drain * .8 : 0.0);
	ROUGHNESS = mix(smoothed, .45, thread);
	METALLIC = metal;
	if (bright > 0.0) {
		vec3 r = (INV_VIEW_MATRIX * vec4(reflect(-VIEW, normalize(NORMAL)), 0.0)).xyz;
		EMISSION = cloth * style_mirror(r, ROUGHNESS) * bright * (slot == GEM ? .9 : .55) * (1.0 - max(raw, hem));
		ALBEDO *= mix(1.0, .62, bright);
	}
	float blood = 0.0;
	float ragged = bleeds > 0 ? (clouds(rest * 40.0) - .5) * .046 + (clouds(rest * 170.0) - .5) * .008 : 0.0;
	float fresh = 0.0;
	float welling = 0.0, dried = 0.0, whole = 0.0;
	if (drenched > 0.0) {
		float wet_here = smoothstep(.96 - drenched * .78, 1.0 - drenched * .78, clouds(rest * 60.0));
		blood = max(blood, wet_here);
		fresh = max(fresh, wet_here * .9);
	}
	for (int i = 0; i < min(bleeds, 12); i++) {
		vec3 d = world - bleed_at[i].xyz;
		float reach = bleed_at[i].w;
		// Only on the side the wound faces.
		float round_him = max(0.0, -.010 - dot(d, bleed_out[i].xyz));
		if (round_him > .09) continue;
		vec3 outward = bleed_out[i].xyz;
		// Down the skin: the way it ran, without any part into the body.
		vec3 way = bleed_way[i];
		way = normalize(way - outward * dot(way, outward) + vec3(1e-5));
		vec3 side = normalize(cross(way, outward) + vec3(1e-5));
		float u = dot(d, side), v = dot(d, way);
		// It comes over the lower lip of the cut, and never stands above it: the wound itself stays to be seen.
		vec3 cut = bleed_edge[i].xyz;
		float half_ = bleed_edge[i].w, su = dot(cut, side), sv = dot(cut, way), level = smoothstep(.25, .50, abs(su));
		float lip_at = mix(-.3 * half_, clamp(u / (abs(su) < .1 ? .1 : su), -half_, half_) * sv, level);
		bool skin = layers.x <= 0.0 || slot == SKIN;
		// Cloth drinks it, a hand's breadth down, with an edge like water in linen; on the skin it only runs.
		float deep_ = skin ? .004 : min(.012 + reach * .38, .15) * (.55 + .60 * lane(u * 62.0 + float(i) * 9.0));
		float wide = half_ * abs(su) * .80 + (skin ? .001 : .007);
		float here_ = clamp((v - lip_at) / deep_, 0.0, 1.0);
		float sd = max(max(abs(u) - wide * (.30 + .85 * sqrt(max(0.0, 1.0 - here_ * here_))) - ragged * (skin ? .1 : .55), v - lip_at - deep_ - ragged * (skin ? .2 : 1.0)), lip_at - v - .0015) + round_him * 1.6;
		float near = 1.0 - smoothstep(0.0, .0016 + px, sd);
		// Where it still wells up it is bright, and about that it has sunk in.
		welling = max(welling, near * (1.0 - smoothstep(.45, .45 + .06, here_ + ragged * 6.0)));
		dried = max(dried, near * smoothstep(-.0040, -.0018, sd));
		whole = max(whole, 1.0 - smoothstep(-.0040, -.0018, sd));
		float run = 0.0;
		int many = skin ? 5 : 3;
		for (int k = 0; k < many; k++) {
			float seed = float(i * 5 + k) * 7.13;
			float from = ((float(k) + .5) / float(many) * 2.0 - 1.0) * .80 + (wave(seed) - .5) * .30;
			float below = v - mix(-.3 * half_, from * half_ * sv, level);
			float offset = from * half_ * su * level + (1.0 - level) * from * .010;
			float wiggle = (lane(below * 38.0 + seed) - .5) * .007;
			float across = abs(u - offset - wiggle);
			float long = reach * (.40 + .60 * wave(seed + 2.0)) + (skin ? 0.0 : deep_ * .6);
			// Thinner as it runs, ending in a bead where it has stopped.
			float width = (.0022 + .0024 * wave(seed + 1.0)) * (1.15 - .50 * clamp(below / max(long, .01), 0.0, 1.0));
			float head = 1.0 - smoothstep(long * .9, long, below);
			float bead = 1.0 - smoothstep(width * 1.3, width * 1.3 + .0010 + px, length(vec2(across, below - long * .92)));
			run = max(run, max((1.0 - smoothstep(width, width + .0008 + px, across)) * step(-.001, below) * head, bead * step(.02, long)));
		}
		welling = max(welling, run * .8);
		float here = max(near, run);
		blood = max(blood, here);
		fresh = max(fresh, here * bleed_out[i].w);
	}
	if (spots > 0) {
		float much = 0.0;
		for (int i = 0; i < min(spots, 16); i++) {
			float far = length(rest - spot_at[i].xyz) / spot_at[i].w;
			much += spot_much[i] * max(0.0, 1.0 - far * far);
		}
		if (much > .02) {
			much = min(much, 1.0);
			float drops = max(max(speckle(rest, .0125, much * .75), speckle(rest + 3.1, .0062, much)), speckle(rest + 7.7, .027, (much - .25) * .8));
			// Thick enough, it is no longer drops.
			drops = max(drops, smoothstep(.0, .08, much - .86 + (clouds(rest * 60.0) - .5) * .5));
			blood = max(blood, drops);
			fresh = max(fresh, drops * .85);
		}
	}
	blood *= gore;
	// (Cloth that has drunk it is dark, darkest along its border; where it still wells up it is red. The folds and the seams
	// of it are seen through what it has drunk.)
	float soaks = mix(1.0, .55, clamp(mark.b * .8 + mark.g * .9, 0.0, 1.0));
	vec3 red = mix(vec3(.185, .007, .009), vec3(.305, .010, .010), max(welling, drenched > 0.0 ? .5 : 0.0));
	red = mix(red, vec3(.120, .006, .008), dried * (1.0 - whole));
	ALBEDO = mix(ALBEDO, mix(vec3(.090, .010, .009), red, fresh) * soaks, blood * .96);
	float glints = smoothstep(.66, .70, clouds(rest * 150.0));      // (As rough as .72, nothing gleams.)
	ROUGHNESS = mix(ROUGHNESS, mix(.72, .30, glints * fresh), blood);
	// The cloth beside the cut is wet through, its torn edge is dark, and inside that lies the raw flesh, to the lip of the cut.
	vec3 wet_cloth = cloth * vec3(.42, .10, .10) + vec3(.055, .002, .003);
	ALBEDO = mix(ALBEDO, mix(wet_cloth, ALBEDO, blood * .6), soaks_ * gore);
	ALBEDO = mix(ALBEDO, mix(cloth * .16, vec3(.055, .006, .009), .6), hem);
	ALBEDO = mix(ALBEDO, mix(vec3(.47, .040, .034), vec3(.33, .018, .018), smoothstep(.50, .56, clouds(rest * 130.0))), raw);
	ALBEDO = mix(ALBEDO, vec3(.085, .004, .007), lip);
	ROUGHNESS = mix(ROUGHNESS, mix(.72, .28, smoothstep(.60, .66, clouds(rest * 190.0))), raw);
	METALLIC = mix(METALLIC, 0.0, blood);
	EMISSION *= 1.0 - blood;
	}
	if (!FRONT_FACING) {
		// Through a clean cut the far wall stands in for the cut face.
		ALBEDO = severed ? inside : dyed && int(COLOR.r * 16.0) == CAPE ? dyes[CAPE + 1].rgb * .5 : dyed && int(COLOR.r * 16.0) >= SILVER ? dyes[STEEL].rgb * .22 : vec3(.24, .035, .03);
		ROUGHNESS = .7;
		METALLIC = 0.0;
	}
}
