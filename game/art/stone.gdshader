shader_type spatial;
#include "res://art/style.gdshaderinc"
uniform vec4 tint : source_color;
varying vec3 wp;
float hash(vec3 p){
	p=fract(p*.1031);
	p+=dot(p,p.zyx+31.32);
	return fract((p.x+p.y)*p.z);
}
float n(vec3 p){
	vec3 i=floor(p);vec3 f=fract(p);f=f*f*(3.-2.*f);
	vec2 v=vec2(0.,1.);
	return mix(mix(mix(hash(i),hash(i+v.yxx),f.x),mix(hash(i+v.xyx),hash(i+v.yyx),f.x),f.y),
	mix(mix(hash(i+v.xxy),hash(i+v.yxy),f.x),mix(hash(i+v.xyy),hash(i+1.),f.x),f.y),f.z);
}
void vertex(){wp=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;}
void fragment(){
	float age=n(wp*1.2)*.40+n(wp*4.3)*.29+n(wp*15.)*.24+n(wp*90.)*.22;
	float drip=n(wp*vec3(8.,.38,9.));
	float wear=smoothstep(.61,.82,age+.1*drip);
	float foot=mix(.58,1.,smoothstep(.05,1.+drip*.4,wp.y));
	ALBEDO=tint.rgb*(.87+.22*age-.15*wear)*foot;
	ROUGHNESS=.87;
}
