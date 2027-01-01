shader_type spatial;
#include "res://art/style.gdshaderinc"
varying vec3 place;
// Pairs of solved endpoints (world position and radius). Keep the short
// contact shadow in the shade of the arcade as well as in full sun.
uniform vec4 contacts[12];
// Blood on the floor from the native core, one texel per 3.125 cm cell over
// the middle 12 m: surface level and depth in millimetres, blood lying on top
// of a channel, and
// when the cell was first reached, in seconds.
uniform sampler2D spill : filter_nearest, repeat_disable;
uniform float now = 0.0;
uniform float gore = 1.0;
const float HALF = 6.0;
const float CELL = 12.0 / 384.0;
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
// The engraving and the relief match native/view/spill.hpp, which decides
// where the blood runs. Heights are in millimetres.
float groove(float dist, float half_width, float depth){
	return dist>=half_width ? 0. : -depth*(1.-smoothstep(.55,1.,dist/half_width));
}
float wrap_angle(float a){
	return mod(a+3.14159265,6.2831853)-3.14159265;
}
float spoke(float r, float a, float base, float phase, float from, float to){
	if(r<from-.02 || r>to) return 9.;
	float ramp=smoothstep(from,from+.6,r);
	float m=.15*sin(2.4*r+phase)*ramp;
	float dm=.36*cos(2.4*r+phase)*ramp;
	float d=abs(wrap_angle(a-base-m))*r/sqrt(1.+r*r*dm*dm);
	if(r<from) d=max(d,from-r);
	return d;
}
float engraving(vec2 p){
	if(max(abs(p.x),abs(p.y))>5.25) return 0.;
	float r=length(p);
	float a=atan(p.y,p.x);
	float h=0.;
	h=min(h,groove(abs(r-.30),.010,5.5));
	h=min(h,groove(abs(r-.62),.014,5.5));
	h=min(h,groove(abs(r-1.55),.014,5.5));
	h=min(h,groove(abs(r-2.90),.014,5.5));
	h=min(h,groove(abs(r-4.30),.014,5.5));
	float step_angle=6.2831853/12.;
	float k=round(a/step_angle);
	for(float j=k-1.; j<=k+1.; j+=1.){
		float base=j*step_angle;
		float n=mod(j+48.,12.);
		float deeper=5.5+1.6*max(0.,r-.6);
		h=min(h,groove(spoke(r,a,base,1.3*n,.62,5.25),.013,deeper));
		h=min(h,groove(spoke(r,a,base+step_angle*.5,1.3*n+2.1,2.90,5.25),.011,deeper*.85));
	}
	if(r>.30 && r<.62){
		for(int j=0; j<6; j++){
			float b=float(j)*1.0471976+.2618;
			float d=abs(-sin(b)*p.x+cos(b)*p.y);
			if(cos(b)*p.x+sin(b)*p.y>0.) h=min(h,groove(d,.009,4.5));
		}
	}
	return h;
}
// grain scales the fine texture of the stone; the liquid is compared with
// a smoother surface so that a small puddle reads as one piece.
float relief(vec2 p, float grain){
	float h=-8.*length(p);
	vec2 uv=p/vec2(1.05,.61);
	uv.x+=mod(floor(uv.y),2.)*.5;
	vec2 cell=floor(uv);
	vec2 f=uv-cell;
	vec2 q=.5-abs(f-.5);
	float joint=min(q.x*1.05,q.y*.61);
	h-=2.4*(1.-smoothstep(0.,.0045,joint));
	h+=(hash(cell)-.5)*.5+(hash(cell+vec2(17.3,-4.1))-.5)*1.8*(f.x-.5)+(hash(cell.yx)-.5)*1.4*(f.y-.5);
	h+=((noise(p*16.)-.5)*.5+(noise(p*61.)-.5)*.18)*grain;
	return h+engraving(p);
}
vec4 cell_at(ivec2 c){
	if(c.x<0 || c.y<0 || c.x>=384 || c.y>=384) return vec4(0.,0.,0.,-1.);
	return texelFetch(spill,c,0);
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
	// The engraving: darker inside, its walls lit or shaded by the sun.
	vec3 normal=vec3(0.,1.,0.);
	float cut=0.;
	float here=0.;
	if(boundary<5.3){
		float e=.0025;
		float h0=engraving(p);
		cut=smoothstep(-.3,-2.5,h0);
		float hx=engraving(p+vec2(e,0.))-h0;
		float hz=engraving(p+vec2(0.,e))-h0;
		normal=normalize(vec3(-hx*.001/e*1.6,1.,-hz*.001/e*1.6));
		base*=mix(1.,.58,cut);
		here=relief(p,.25);
	}
	// Blood. Each cell gives the level of its liquid. Stone that lies below
	// that level is under blood and stone above it is dry, so the edge of a
	// pool follows the stone and a channel holds a clean ribbon between its
	// walls. Only pools on open stone get a little wander at the edge.
	vec3 blood_colour=vec3(0.);
	float liquid=0.;
	float damp=0.;
	float thick=0.;
	float old=0.;
	float deep=0.;
	if(gore>0. && boundary<HALF){
		// A cubic B-spline over the 4 by 4 nearest cells: rounded edges
		// instead of the steps of the 3 cm grid.
		vec2 g=(p+HALF)/CELL-.5;
		ivec2 i0=ivec2(floor(g));
		vec2 f=fract(g);
		vec2 f2=f*f,f3=f2*f;
		vec2 wa=(1.-f)*(1.-f)*(1.-f)/6.;
		vec2 wb=(3.*f3-6.*f2+4.)/6.;
		vec2 wc=(-3.*f3+3.*f2+3.*f+1.)/6.;
		vec2 wd=f3/6.;
		float wx[4]=float[4](wa.x,wb.x,wc.x,wd.x);
		float wy[4]=float[4](wa.y,wb.y,wc.y,wd.y);
		float sum=0.,level=0.,first=0.,aged=0.,lying=0.,stands=0.;
		for(int v=0;v<4;v++){
			for(int u=0;u<4;u++){
				vec4 c=cell_at(i0+ivec2(u-1,v-1));
				float wk=wx[u]*wy[v];
				float on=step(.01,c.y);
				sum+=wk*on;
				level+=wk*on*c.x;
				lying+=wk*c.z;
				stands+=wk*c.y;
				if(on>0. && c.w>=0.){first+=wk*c.w;aged+=wk;}
			}
		}
		if(boundary>=5.3) here=relief(p,.25);
		// Blood that has just landed on a channel lies across it at the
		// level of the stone, then sinks in.
		float open_stone=1.-cut;
		float wander=noise(p*26.)-.5+.55*(noise(p*64.)-.5)+.3*(noise(p*150.)-.5);
		if(sum>.001){
			level/=sum;
			float above=level-here;
			// In a channel it stands to a level, between clean walls. On open stone it is a pool with a wandering edge,
			// where there is enough of it to be one.
			float ribbon=smoothstep(.0,.08,above)*smoothstep(.10,.26,sum);
			float pool=smoothstep(.085,.105,stands+wander*.085);
			liquid=mix(ribbon,pool,open_stone);
			deep=mix(smoothstep(1.5,4.,above),smoothstep(.10,.9,stands),open_stone);
			thick=mix(smoothstep(.06,.5,above),smoothstep(.07,.16,stands+wander*.05),open_stone);
			// Where it has run and gone, the stone is red from it, unevenly.
			damp=smoothstep(.045,.080,stands+wander*.075)*(.55+.6*noise(p*41.));
			float age=aged>0.?now-first/aged:0.;
			old=smoothstep(40.,220.,age);
		}
		float on_top=smoothstep(.060,.085,lying+wander*.07);
		liquid=max(liquid,on_top);
		thick=max(thick,on_top*smoothstep(.06,.25,lying));
		// Bright where it is thin over the stone, dark and like glass where it stands deep.
		blood_colour=mix(mix(vec3(.27,.007,.006),vec3(.13,.003,.004),deep),vec3(.085,.010,.008),old);
	}
	float fres=pow(1.-max(0.,dot(VIEW,NORMAL)),4.);
 float shadow=0.;
 for(int i=0;i<12;i+=2){
  shadow=max(shadow,ground_shadow(p,contacts[i],contacts[i+1]));
 }
	vec3 colour=base*(1.-wet*.34)+wet*vec3(.16,.19,.22)*fres;
	colour=mix(colour,colour*mix(vec3(.62,.13,.10),vec3(.50,.24,.19),old),clamp(damp,0.,1.)*.50*gore);
	// A thin layer is a dark stain the stone shows through; it turns into
	// red blood as it thickens.
	vec3 thin=mix(colour*vec3(.60,.07,.05),blood_colour,.45);
	colour=mix(colour,mix(thin,blood_colour,thick),liquid);
	ALBEDO=colour*(1.-shadow);
	normal=normalize(mix(normal,vec3(0.,1.,0.),liquid));
	NORMAL=normalize((VIEW_MATRIX*vec4(normal,0.)).xyz);
	// Specks and thin films are coloured but not yet glossy.
	float gloss=smoothstep(.45,.9,liquid)*mix(.35,1.,thick);
	ROUGHNESS=mix(mix(.89,.52,wet)*(.95+.05*grit)+cut*.05,.07,gloss);
 // (Damp stone shines a little. It is no mirror of the sky.)
 SPECULAR=mix((.14+.10*wet)*(1.-shadow),.65*(1.-shadow*.6),gloss);
}
