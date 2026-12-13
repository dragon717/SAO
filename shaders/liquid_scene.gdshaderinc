// Hardware screen texture, sampled in the current eye layer. Pass-through uses
// only the surface model, never a camera feed.
uniform sampler2D scene_color : hint_screen_texture, repeat_disable, filter_linear;
vec4 transmit(vec2 p,vec2 uv,vec2 px,vec2 shift){
	vec4 f=glass_field(p);
	Lens g=lens_at(p,f,shift);
	if(f.x>14.){ discard; }
	if(g.alpha<=0.){ return vec4(.018,.033,.059,g.shadow); }
	vec2 bend=g.offset*px;
	vec2 q=clamp(uv+bend,px,1.-px);
	vec3 scene=texture(scene_color,q).rgb;
	if(g.edge>.085){
		vec2 split=bend*.036*thickness;
		scene.r=texture(scene_color,q+split).r;
		scene.b=texture(scene_color,q-split).b;
	}
	float ink=under_letters(p);
	// Preserve recognisable scenery. Only soften what's behind glyphs.
	if(ink>.005){
		vec2 t=px*mix(1.4,4.1,thickness);
		vec2 u=vec2(t.x,-t.y);
		vec3 blur=scene*4.+texture(scene_color,q+t).rgb+texture(scene_color,q-t).rgb
			+texture(scene_color,q+u).rgb+texture(scene_color,q-u).rgb;
		blur+=2.*(texture(scene_color,q+vec2(t.x,0)).rgb+texture(scene_color,q-vec2(t.x,0)).rgb
			+texture(scene_color,q+vec2(0,t.y)).rgb+texture(scene_color,q-vec2(0,t.y)).rgb);
		scene=mix(scene,blur*(1./16.),ink);
	}
	#ifdef SPATIAL_GLASS
	scene=sqrt(max(vec3(.0),scene));
	#endif
	float luma=dot(scene,vec3(.2126,.7152,.0722));
	scene=mix(vec3(luma),scene,1.15);
	vec3 transmitted=mix(scene,g.tint,g.fog);
	transmitted*=1.-.24*g.edge-.084*thickness;
	// A dark reflection on the inner lip makes the bright rim legible on sky.
	transmitted*=1.-.19*exp(-abs(f.x+2.1)*1.1);
	transmitted=mix(transmitted,vec3(.073,.126,.163),ink*(.18+.42*smoothstep(.14,.9,luma)));
	vec3 color=mix(transmitted,g.tint,g.gloss)+g.shine;
	#ifdef SPATIAL_GLASS
	color*=color;
	#endif
	return vec4(color,g.alpha);
}
