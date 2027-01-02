// Whoever wears the cape is one skin over 29 parts, the knots of his cape, his fingers, and what stands between the parts of a limb. The engine's own way of bending such a mesh
// costs, on a Mac, more than all the rest of the picture together (it writes every mesh out anew, one after the other, and
// waits for each); so it is bent here, as it is drawn. A corner hangs on up to four bones: which, in CUSTOM0, and how
// much on each, in CUSTOM1. Of each bone three rows of its matrix, from where it rests to where it is.
uniform bool carried = false;
uniform vec4 bone[300];
void carry(inout vec3 at, inout vec3 normal, vec4 which, vec4 much) {
	vec4 x = vec4(0.0), y = vec4(0.0), z = vec4(0.0);
	for (int k = 0; k < 4; k++) {
		int i = int(which[k] + .5) * 3;
		x += bone[i] * much[k];
		y += bone[i + 1] * much[k];
		z += bone[i + 2] * much[k];
	}
	vec4 p = vec4(at, 1.0);
	at = vec3(dot(x, p), dot(y, p), dot(z, p));
	normal = normalize(vec3(dot(x.xyz, normal), dot(y.xyz, normal), dot(z.xyz, normal)));
}
