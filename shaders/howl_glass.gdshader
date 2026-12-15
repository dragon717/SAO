shader_type spatial;
render_mode unshaded,depth_draw_never,cull_disabled,fog_disabled;
uniform vec3 sun_vector;
uniform float sun_energy;
uniform float dusk;
void fragment(){
	vec3 ray=normalize(mat3(INV_VIEW_MATRIX)*-VIEW);
	vec3 n=normalize(mat3(INV_VIEW_MATRIX)*NORMAL);
	float fresnel=pow(1.-abs(dot(ray,n)),3.);
	vec3 reflected=reflect(ray,n);
	float glare=exp(-6.8*distance(ray,sun_vector))*sun_energy;
	float rim=pow(max(0.,dot(reflected,sun_vector)),96.)*sun_energy;
	float bevel=1.-smoothstep(.0,.061,min(min(UV.x,1.-UV.x),min(UV.y,1.-UV.y)));
	vec3 tint=mix(vec3(.332,.641,.906),vec3(.572,.32,.759),dusk);
	vec3 warm=mix(vec3(1.,.876,.581),vec3(1.,.414,.164),dusk);
	ALBEDO=tint*.59+warm*(glare*1.44+rim*1.301);
	ALPHA=clamp(.016+.29*fresnel+.049*bevel+.039*glare+.069*rim,0.,.372);
}
