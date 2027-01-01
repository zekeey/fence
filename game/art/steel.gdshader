shader_type spatial;
render_mode cull_disabled;
#include "res://art/style.gdshaderinc"
// Steel, red from the point back as far as it has been in someone, the blood
// drying from dark and wet to brown.
uniform vec3 steel : source_color = vec3(.80, .83, .86);
uniform float rough = .22;
uniform float tip = 1.0;    // Where the point is, up the blade, m.
uniform float coat = 0.0;   // How far back from it the blood reaches, m.
uniform float age = 99.0;   // s.
uniform float gore = 1.0;
varying vec3 local;
float hash(float n){ return fract(sin(n)*43758.5453); }
float noise1(float x){ float i=floor(x); float f=fract(x); f=f*f*(3.-2.*f); return mix(hash(i),hash(i+1.),f); }
void vertex(){ local=VERTEX; }
void fragment(){
	float back=tip-local.y;
	float ragged=(noise1(local.z*900.+local.y*60.)-.5)*.06;
	float cover=(1.-smoothstep(coat-.03,coat+.01,back+ragged))*step(.001,coat)*gore;
	float dry=smoothstep(5.,80.,age);
	vec3 blood=mix(vec3(.36,.008,.007),vec3(.15,.022,.016),dry);
	ALBEDO=mix(steel,blood,cover);
	METALLIC=mix(.55,.05,cover);
	ROUGHNESS=mix(rough,mix(.12,.55,dry),cover);
}
