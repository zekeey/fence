// The one look of the game: every surface takes the light in this way, so that whatever is added sits with the rest.
// Light falls in three soft steps, as in an inked drawing: full, half and shade. (docs/ART_STYLE.md)
const float STYLE_FULL = .82;         // How bright the light is where it falls full,
const float STYLE_HALF = .44;         // and on the middle step.
const float STYLE_SOFT = .045;        // How soft the edge between two steps.

float style_steps(float facing) {
	return STYLE_HALF * smoothstep(.02 - STYLE_SOFT, .02 + STYLE_SOFT, facing)
		+ (STYLE_FULL - STYLE_HALF) * smoothstep(.46 - STYLE_SOFT, .46 + STYLE_SOFT, facing);
}

// Bright metal needs something to mirror, and the court has no sky to give it: a pale sky, sunlit walls and a dark
// floor are told to it here. `r` is the way the eye is thrown back, in the world.
vec3 style_mirror(vec3 r, float rough) {
	vec3 wall = vec3(.42, .36, .27);
	return r.y > 0.0 ? mix(wall, vec3(.62, .72, .84), smoothstep(.10, .42 + rough * .5, r.y))
		: mix(wall, vec3(.13, .115, .10), smoothstep(.0, .22 + rough * .6, -r.y));
}

void light() {
	DIFFUSE_LIGHT += style_steps(dot(NORMAL, LIGHT)) * ATTENUATION * LIGHT_COLOR / PI;
	// A gleam with an edge to it, on what is smooth. (Cloth has none.)
	float gleam = pow(max(dot(NORMAL, normalize(LIGHT + VIEW)), 0.0), mix(220.0, 6.0, sqrt(ROUGHNESS)));
	SPECULAR_LIGHT += smoothstep(.35, .60, gleam) * max(.72 - ROUGHNESS, 0.0) * 1.4 * SPECULAR_AMOUNT * ATTENUATION * LIGHT_COLOR / PI;
}
