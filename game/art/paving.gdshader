shader_type spatial;
varying vec3 place;
// Pairs of solved endpoints (world position and radius). Keep the short
// contact shadow in the shade of the arcade as well as in full sun.
uniform vec4 contacts[12];
float ground_shadow(vec2 p, vec4 a, vec4 b){
 vec2 edge=b.xz-a.xz;
 float t=clamp(dot(p-a.xz,edge)/max(dot(edge,edge),.000001),0.,1.);
 vec4 joint=mix(a,b,t);
 float gap=max(0.,joint.y-joint.w);
 vec2 offset=p-joint.xz;
 float width=joint.w*1.8+.48*gap;
 float r2=dot(offset,offset)/(width*width);
 return (1.-smoothstep(0.,.24,gap))*(.59*exp(-r2*1.7)+.20*exp(-r2*.29));
}
float hash(vec2 v){
	vec3 p=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
	p+=dot(p,p.yzx+33.33);
	return fract((p.x+p.y)*p.z);
}
float noise(vec2 uv){
	vec2 f=fract(uv);
	f=f*f*(3.-2.*f);
	vec2 p=floor(uv);
	return mix(mix(hash(p),hash(p+vec2(1.,0.)),f.x),mix(hash(p+vec2(0.,1.)),hash(p+1.),f.x),f.y);
}
void vertex(){ place = (MODEL_MATRIX*vec4(VERTEX,1.)).xyz; }
void fragment(){
	vec2 p=place.xz;
	float grit=noise(p*120.);
	float vein=noise(p*8.+noise(p*1.8)*3.);
	vec2 uv=(p+vec2(.012*vein,.008*noise(p*24.)))/vec2(1.05,.61);
	uv.x+=mod(floor(uv.y),2.)*.5;
	vec2 cell=floor(uv);
	vec2 q=.5-abs(fract(uv)-.5);
	float d=min(q.x*1.05,q.y*.61);
	float id=hash(cell);
	float edge=smoothstep(.001,.009+fwidth(d)*.6,d);
	float boundary=max(abs(p.x),abs(p.y));
	float patches=noise(p*.68)+.25*noise(p*2.9)+.10*vein+.06*grit;
	float wet=smoothstep(.61,.72,patches)*(1.-smoothstep(5.85,6.14,boundary));
	float rim=abs(boundary-5.45);
	vec3 stone=mix(vec3(.168,.163,.148),vec3(.34,.293,.224),id*.81);
	stone*=.84+vein*.18+.14*(grit-.5)+.07*noise(p*3.2);
	stone*=mix(.88,1.,smoothstep(0.,.026,d))+.06*smoothstep(.005,.009,d)*(1.-smoothstep(.009,.019,d));
	stone*=1.-smoothstep(5.72,7.1,boundary)*.47;
	if(rim<.1)stone*=.49;
	else if(abs(rim-.135)<.017)stone*=1.4;
	vec3 base=mix(stone*.41,stone,edge);
	float fres=pow(1.-max(0.,dot(VIEW,NORMAL)),4.);
 float shadow=0.;
 for(int i=0;i<12;i+=2){
  shadow=max(shadow,ground_shadow(p,contacts[i],contacts[i+1]));
 }
 ALBEDO=(base*(1.-wet*.34)+wet*vec3(.16,.19,.22)*fres)*(1.-shadow);
	ROUGHNESS=mix(.89,.26,wet)*(.95+.05*grit);
 SPECULAR=(.24+.46*wet)*(1.-shadow);
}
