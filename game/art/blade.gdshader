shader_type spatial;
render_mode cull_disabled, shadows_disabled;
// Steel, red from the point back as far as it went in. Fresh blood is dark
// and glossy, and dries matt and brown. Where it is still wet it runs back
// along the flat in thin lines.
uniform vec3 steel : source_color = vec3(.83, .86, .88);
uniform float rough = .2;
uniform float metal = .55;
// Where the point is along the mesh, in its own units.
uniform float point = -1.137;
uniform float coat = 0.0;
uniform float wet = 0.0;
uniform float age = 99.0;
varying vec3 local;
float hash(float n){ return fract(sin(n)*43758.5453); }
float noise1(float x){ float i=floor(x); float f=fract(x); f=f*f*(3.-2.*f); return mix(hash(i),hash(i+1.),f); }
void vertex(){ local=VERTEX; }
void fragment(){
	float back=local.z-point;
	float across=local.x*60.;
	float ragged=(noise1(across+local.y*400.)-.5)*.05+(noise1(across*3.1)-.5)*.02;
	float cover=1.-smoothstep(coat-.025,coat+.01,back+ragged);
	// Runs: a few thin lines that carry on towards the hilt while it is wet.
	float lane=noise1(local.x*260.+7.);
	float run=step(.72,lane)*(1.-smoothstep(coat,coat+.04+.10*wet*lane,back))*smoothstep(.05,.3,wet);
	cover=max(cover,run)*step(.001,coat);
	float dry=smoothstep(4.,90.,age);
	vec3 fresh=vec3(.26,.012,.010);
	vec3 dried=vec3(.17,.045,.03);
	vec3 blood=mix(fresh,dried,dry);
	ALBEDO=mix(steel,blood,cover);
	METALLIC=mix(metal,.05,cover);
	ROUGHNESS=mix(rough,mix(.10,.55,dry),cover);
	SPECULAR=mix(.5,.6,cover);
}
