shader_type spatial;
render_mode unshaded, cull_front, shadows_disabled, depth_draw_never, fog_disabled;
uniform sampler2D field : repeat_enable, filter_linear_mipmap;
uniform float age;
uniform float fade;
uniform vec3 centre;
float moisture(vec3 p) {
	vec2 uv=p.xz*.013+p.y*vec2(-.002,.003)+vec2(age*.004,.0);
	float n=textureLod(field,uv,.72).r;
	vec2 seam=vec2(.016,.029)*p.y+.058*n;
	float roll=textureLod(field,uv*2.53+seam*.36-age*.0017,.72).r;
	float curl=textureLod(field,uv*5.1+seam*.91,.57).r;
	float plume=1.-smoothstep(2.,9.6,abs(p.y-22.1-3.4*(n-.51)));
	float hole=smoothstep(4.3,9.7,length(p.xz));
	return smoothstep(.346,.658,.57*n+.28*roll+.15*curl+.23*plume-.125)*plume*hole;
}
void fragment() {
	vec3 view=normalize((INV_VIEW_MATRIX*vec4(-VIEW,0.)).xyz);
	vec3 origin=INV_VIEW_MATRIX[3].xyz-centre;
	// The weather is restricted to the bank above this stop. The inner
	// shell is depth-tested against the avatar, hands and the near terrain.
	float far_m=63.;
	float slope=view.y+.00001;
	vec2 hits=vec2(12.3-origin.y,32.-origin.y)/slope;
	float near_m=max(2.8,min(hits.x,hits.y));
	float limit=min(far_m,max(hits.x,hits.y));
	vec4 cloud=vec4(0.);
	if(limit>near_m){
		float span=(limit-near_m)/11.;
		for(int i=0;i<11;i++){
			float dist=near_m+(float(i)+.34)*span;
			vec3 p=origin+dist*view;
			float d=moisture(p);
			float alpha=(1.-exp(-d*span*.63))*smoothstep(3.,7.,dist);
			float aura=textureLod(field,p.xz*.017+vec2(.018,.023)+age*.005,1.).r;
			float band=clamp((p.y-12.)*.062+.52*(aura-.56),0.,1.);
			vec3 shade=mix(vec3(.223,.378,.618),vec3(.754,.824,.975),smoothstep(.12,.69,band));
			shade=mix(shade,vec3(1.04,1.01,.937),smoothstep(.64,.77,band));
			float edge=(1.-smoothstep(.02,.35,d))*smoothstep(.43,.69,band+aura*.49);
			shade+=vec3(.36,.259,.148)*edge;
			cloud+=vec4(shade,1.)*alpha*(1.-cloud.a);
			if(cloud.a>.986) break;
		}
	}
	ALBEDO=cloud.rgb/max(cloud.a,.0001);
	ALPHA=fade*cloud.a;
}
