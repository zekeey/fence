shader_type spatial;
render_mode cull_disabled;
// The mark a drop leaves where it strikes the stone: a body, stretched the
// way it was going, with a few spines and smaller drops thrown ahead. The
// blood itself runs off into the floor's water; this is the stain it leaves.
// Each mark carries a seed, when it landed and how far it is stretched.
uniform float now = 0.0;
uniform float gore = 1.0;
varying vec4 info;
float hash(float n){ return fract(sin(n)*43758.5453); }
void vertex(){ info=INSTANCE_CUSTOM; }
void fragment(){
	if(gore<.5) discard;
	vec2 q=(UV*2.-1.);
	float seed=info.x;
	float stretch=max(info.z,1.);
	// In the mark's own space the body is round; the transform stretches it.
	vec2 body=q-vec2(-.25+.12*(stretch-1.)/2.2,0.);
	float angle=atan(body.y,body.x);
	float edge=.42*(1.+.18*sin(angle*5.+seed)+.10*sin(angle*9.+seed*2.3));
	float mark=step(length(body*vec2(1.,1.)),edge);
	// Spines ahead of it, longer the faster it came.
	for(int i=0;i<4;i++){
		float fi=float(i);
		float y=(hash(seed+fi*3.1)-.5)*.7;
		float reach=.35+.6*hash(seed+fi*7.7)*(stretch-.6)/2.2;
		float x=q.x+.1;
		float w=.06*(1.-clamp(x/max(reach,.01),0.,1.));
		mark=max(mark,step(abs(q.y-y*clamp(x,0.,1.)),w)*step(0.,x)*step(x,reach));
	}
	// Small drops thrown off around it.
	for(int i=0;i<5;i++){
		float fi=float(i);
		vec2 c=vec2(hash(seed+fi*1.7)*1.5-.45,(hash(seed+fi*5.3)-.5)*1.5);
		float r=.04+.06*hash(seed+fi*9.1);
		mark=max(mark,step(length(q-c),r));
	}
	if(mark<.5) discard;
	float age=now-info.y;
	float dry=smoothstep(8.,120.,age);
	float core=1.-smoothstep(0.,edge,length(body));
	vec3 fresh=mix(vec3(.36,.016,.012),vec3(.30,.012,.009),core);
	ALBEDO=mix(fresh,vec3(.14,.03,.022),dry);
	ROUGHNESS=mix(.18,.62,dry);
	SPECULAR=mix(.6,.35,dry);
}
