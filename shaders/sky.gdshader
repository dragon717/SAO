shader_type sky;
uniform bool linear_output=false;
uniform float eclipse=0.;
uniform vec3 spell_filter=vec3(.49,.43,.69);
float hash(vec2 p){p=fract(p*vec2(.1031,.11369));p+=dot(p,p.yx+19.19);return fract((p.x+p.y)*p.x);}
float noise2(vec2 p){
	vec2 i=floor(p),u=fract(p);u=u*u*(3.0-2.0*u);
	return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.0),u.x),u.y);
}
float clouds(vec2 p){
	mat2 rot=mat2(vec2(.81,.59),vec2(-.59,.81));
	float v=0.,w=.56;
	for(int i=0;i<5;i++){v+=noise2(p)*w;p=rot*p*2.03+3.73;w*=.49;}
	return v;
}
void sky(){
	float h=clamp(EYEDIR.y,0.,1.);
	vec3 sky_color=mix(vec3(.70,.85,.88),vec3(.115,.40,.69),smoothstep(-.07,.62,h));
	vec2 p=EYEDIR.xz/(max(h,0.022)+.13)*2.75+vec2(7.6,2.1);
	float n=clouds(p);float nd=clouds(p+vec2(.13,.07));
	float mask=smoothstep(.55,.68,n)*smoothstep(.01,.11,h);
	vec3 lit=mix(vec3(.71,.79,.84),vec3(.98,.96,.88),clamp(.42+(n-nd)*3.6+(n-.55)*2.1,0.,1.));
	vec3 clear=mix(sky_color,lit,mask*.93);
	if(linear_output){ clear=pow(max(clear,vec3(0.)),vec3(2.2)); }
	COLOR=mix(clear,clear*spell_filter+spell_filter*.035,eclipse);
}
