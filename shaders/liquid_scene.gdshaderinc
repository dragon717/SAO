// Read only the game image. The system owns the real room in passthrough.
uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_linear_mipmap;
vec4 transmit(vec2 p,vec2 uv,vec2 px,vec2 shift){
	vec2 lip;
	vec4 f=glass_field(p,lip);
	Lens g=lens_at(p,f,lip,shift);
	float pixel_scale=log2(max(.5,length(dFdy(p))));
	if(f.x>14.){ discard; }
	if(g.alpha<=0.){ return vec4(.035,.052,.079,g.shadow); }

	float ink=under_letters(p);
	vec2 bend=g.offset*px;
	vec2 q=clamp(uv+bend,px,1.-px);
	vec4 pixel=textureLod(scene_color,q,0.);
	vec3 detail=pixel.rgb;
	if(g.edge>.2){
		vec2 split=bend*.025*thickness;
		detail.r=textureLod(scene_color,q+split,0.).r;
		detail.b=textureLod(scene_color,q-split,0.).b;
	}
	// Use a soft core and a much sharper curved lip. Larger lenses
	// scatter more. The depth and the absorption are independent.
	float radius=mix(.67,1.86,g.scatter)+ink*1.16+thickness*.48;
	float spread=clamp(radius-pixel_scale,0.,4.65);
	vec3 diffuse=textureLod(scene_color,q,spread).rgb;
	#ifdef SPATIAL_GLASS
	detail=sqrt(max(vec3(.0),detail));
	diffuse=sqrt(max(vec3(.0),diffuse));
	#endif
	float busy=smoothstep(.028,.26,length(detail-diffuse));
	float soften=clamp(.35+.39*g.scatter+.25*ink+.14*busy-.34*g.edge,.0,.98);
	vec3 scene=mix(detail,diffuse,soften);
	float luma=dot(scene,vec3(.2126,.7152,.0722));
	vec3 base=mix(scene,g.tint,g.fog);
	if(smoked){
		base=mix(base,vec3(.046,.074,.111),.59+.05*thickness);
	}else if(dark_type){
		// Neutral skylight on the reading surface. Lift the darker values
		// under text instead of darkening the surrounding landscape.
		float lift=.085+.28*(1.-smoothstep(.05,.7,luma));
		lift+=ink*(.18+.24*(1.-smoothstep(.22,.78,luma)));
		base=mix(base,vec3(.94,.975,1.),min(.76,lift)*(1.-.46*g.edge));
		// Mobile projects the canvas onto a smaller angular area. Give
		// the fine strokes a little more headroom above a dark texture.
		#ifdef SPATIAL_GLASS
		base=mix(base,vec3(.87,.923,.962),(.10+.22*ink)*(1.-g.edge*.52));
		#endif
	}else{
		base*=mix(1.,min(1.,.52/max(luma,.001)),ink);
	}
	base*=1.-.16*g.edge-.06*busy*g.edge;
	base=mix(base,dark_type?vec3(.83,.955,1.):vec3(.28,.49,.63),f.z*.28);
	vec3 color=mix(base,g.tint,g.gloss);
	// The curved bar transmits the local background, with stronger
	// contrast at grazing angles and reflected light on the high side.
	color=mix(color,g.switch_glass.rgb,g.switch_glass.a);
	color*=1.-g.contact;
	color=mix(color,color*.58+vec3(.038,.082,.116),g.grip);
	color+=g.shine;
	#ifdef SPATIAL_GLASS
	color*=color;
	#endif
	#ifdef MIXED_GLASS
	float coverage=smoothstep(.02,.85,pixel.a);
	float opacity=clamp((smoked?.58:.067)+.25*ink+.17*g.edge+.54*f.z+.23*f.w
		+length(g.shine)*.56+g.contact+.56*g.grip,.0,.99);
	vec3 shell=mix(vec3(.018,.034,.052),g.tint*g.tint*.64,max(f.z,f.w))+g.shine;
	shell=mix(shell,g.switch_glass.rgb,g.switch_glass.a);
	return vec4(mix(shell,color,coverage),g.alpha*mix(max(opacity,g.switch_glass.a),1.,coverage));
	#else
	return vec4(color,g.alpha);
	#endif
}
