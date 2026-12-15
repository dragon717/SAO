shader_type spatial;
render_mode ambient_light_disabled, diffuse_lambert;
uniform sampler2D paint : source_color,filter_linear_mipmap_anisotropic,repeat_enable;
uniform sampler2D clouds : source_color,filter_linear_mipmap,repeat_enable;
uniform float voyage=0.;
uniform vec3 light_bearing=vec3(0.,1.,0.);
uniform float sunset;
uniform float rain;
varying vec3 casting;
void vertex(){ casting=VERTEX; }
void fragment(){
	vec3 albedo=texture(paint,UV).rgb;
	vec3 n=normalize(mat3(INV_VIEW_MATRIX)*NORMAL);
	vec3 r=reflect(-normalize(mat3(INV_VIEW_MATRIX)*VIEW),n);
	vec3 sky=mix(vec3(.896,.956,1.),vec3(1.,.591,.565),sunset);
	vec3 ground=mix(vec3(.386,.342,.423),vec3(.376,.238,.371),sunset);
	vec3 hemi=mix(ground,sky,n.y*.5+.5)*mix(1.89,1.21,sunset)/PI;
	vec3 env=textureLod(clouds,vec2(.5+atan(r.z,r.x+.0001)/TAU,clamp(1.-r.y,0.,1.)),6.-rain*1.55).rgb;
	env=mix(vec3(.12,.105,.079),env,smoothstep(-.1,.35,r.y));
	float rim=pow(1.-max(0.,dot(NORMAL,VIEW)),5.);
	float value=dot(albedo,vec3(.237,.696,.067));
	vec3 pigment=max(vec3(.0),mix(vec3(value),albedo,1.17));
	// Soft reflected light under the boiler. Pigment from the original
	// painted texture still supplies the seams and wear of the cast metal.
	float under=(1.-smoothstep(-6.192,-3.941,casting.y));
	float dark=1.-smoothstep(.075,.298,value);
	float patina=under*(.64+.36*dark);
	vec3 rust=sqrt(max(vec3(.0),albedo))*vec3(.501,.44,.381)+vec3(.026,.025,.029);
	vec3 diffuse_under=mix(albedo,rust,patina*.874);
	float toward=dot(n,light_bearing);
	float highlight=smoothstep(.06,.48,toward);
	float skyward=smoothstep(-.73,.85,n.y);
	float glaze=clamp(1.-value*2.31,.0,1.);
	float glint=pow(max(0.,dot(r,light_bearing)),31.);
	vec3 blue_fill=mix(vec3(.124,.124,.242),vec3(.314,.57,.976),skyward);
	vec3 warm_fill=mix(vec3(.151,.082,.152),vec3(.546,.354,.679),skyward);
	vec3 ambient=mix(blue_fill,warm_fill,sunset);
	vec3 bright=mix(vec3(1.274,.939,.476),vec3(1.348,.447,.206),sunset);
	vec3 shine=(.059+glaze*.13)*glint*bright;
	shine+=rim*rim*mix(vec3(.078,.178,.318),bright*.481,highlight);
	ALBEDO=mix(mix(albedo,pigment*mix(1.174,.924,highlight),voyage),diffuse_under,under);
	ROUGHNESS=mix(.9-.36*rain,.966-.169*rain,under);
	SPECULAR=mix(.5,.095+.095*rain,under);
	vec3 painted=albedo*hemi+(.58-.32*sunset)*(1.-.32*rain)*(env*(.018+rim*.045)+albedo*mix(vec3(.12,.09,.06),vec3(.38,.57,.8),n.y*.5+.5));
	vec3 enamel=pigment*ambient*(.669+.231*skyward)+.018*env*(.2+.68*rim)+shine;
	vec3 bounce=mix(vec3(.405,.468,.535),vec3(.443,.299,.278),sunset);
	vec3 shade=diffuse_under*bounce*(.58+.48*skyward)+vec3(.011,.014,.016);
	EMISSION=mix(mix(painted,enamel+vec3(.009,.012,.019),voyage),shade,under*.986);
}
