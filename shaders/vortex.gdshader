shader_type spatial;
render_mode unshaded,cull_disabled,depth_draw_never;
uniform vec4 tint : source_color = vec4(.58,.8,.78,1.);
void fragment(){
	float h=1.-UV.y;
	float f=sin(UV.x*6.283*5.+h*18.-TIME*5.)*.5+.5;
	float mist=smoothstep(.14,.83,f)*smoothstep(.0,.09,h)*smoothstep(.0,.18,1.-h);
	ALBEDO=mix(tint.rgb,vec3(.86,.91,.94),f*.53);ALPHA=mist*(.32-.14*h);
}
