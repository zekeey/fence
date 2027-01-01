shader_type spatial;
render_mode cull_back;
#include "res://art/style.gdshaderinc"
// Wet flesh: an organ, or bone where `bone` is 1. Everything is worked out from the place in the part itself, so
// nothing swims as he moves.
uniform vec3 tint : source_color = vec3(.5,.1,.08);
uniform vec3 other : source_color = vec3(.3,.05,.05);
uniform float veins = 0.0;       // Fine dark branches over it.
uniform float grain = 30.0;      // How small the mottling is, 1/m.
uniform float wet = 1.0;
uniform float swell = 0.0;       // Along the normal, m: breath, and the beat of the heart.
uniform vec3 size = vec3(1.0);     // Of the mesh as it is drawn, so that the mottling is in metres.
varying vec3 at;
float hash(vec3 p){ p=fract(p*.3183099+vec3(.1,.2,.3)); p*=17.; return fract(p.x*p.y*p.z*(p.x+p.y+p.z)); }
float noise(vec3 x){
	vec3 i=floor(x),f=fract(x); f=f*f*(3.-2.*f);
	return mix(mix(mix(hash(i),hash(i+vec3(1,0,0)),f.x),mix(hash(i+vec3(0,1,0)),hash(i+vec3(1,1,0)),f.x),f.y),
		mix(mix(hash(i+vec3(0,0,1)),hash(i+vec3(1,0,1)),f.x),mix(hash(i+vec3(0,1,1)),hash(i+vec3(1,1,1)),f.x),f.y),f.z);
}
void vertex(){ at=VERTEX*size; VERTEX+=NORMAL*swell; }
void fragment(){
	float big=noise(at*grain),small=noise(at*grain*4.1);
	vec3 c=mix(tint,other,smoothstep(.35,.75,big*.7+small*.3));
	float branch=abs(noise(at*grain*1.7+3.)-.5);
	c=mix(c,c*vec3(.55,.30,.36),veins*(1.-smoothstep(.0,.075,branch))*smoothstep(.25,.6,big));
	// Blood lies in the hollows of it.
	c=mix(c,vec3(.22,.010,.008),.30*smoothstep(.50,.85,noise(at*grain*.8+9.)*.6+small*.4));
	// Each has an edge, and is a little brighter than the dark it lies in would leave it: they are to be told apart.
	vec3 n=normalize(NORMAL);
	float round_=dot(n,VIEW),from_above=dot(n,normalize((VIEW_MATRIX*vec4(0.,1.,0.,0.)).xyz+VIEW*.6));
	// (What lies in the shade of another is red, not grey.)
	c*=mix(vec3(.50,.24,.22),vec3(1.06,.96,.92),smoothstep(.10,.55,from_above))*mix(vec3(.50,.34,.32),vec3(1.),smoothstep(.20,.50,round_));
	c=mix(c,vec3(.96,.74,.64),wet*.45*smoothstep(.955,.975,from_above));
	ALBEDO=c*.8;
	EMISSION=c*.55;
	ROUGHNESS=mix(.65,.18+.15*small,wet);
	SPECULAR=.6;
}
