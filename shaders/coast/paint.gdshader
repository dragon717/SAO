shader_type spatial;
render_mode specular_disabled;
varying vec3 paint;
varying vec3 loc;
void vertex(){
	paint=COLOR.rgb;
	loc=(MODEL_MATRIX*vec4(VERTEX,1.)).xyz;
}
void fragment(){
	vec3 n=normalize((INV_VIEW_MATRIX*vec4(NORMAL,0.)).xyz);
	float fleck=.98+.019*cos(loc.x*15.+loc.y*167.+loc.z*7.)*exp(-10.*length(fwidth(loc)));
	ALBEDO=paint*fleck;
	EMISSION=paint*(.075+.053*max(0.,n.y));
	ROUGHNESS=.69;
}
void light(){
	float nl=dot(NORMAL,LIGHT);
	float diffuse=.12+.41*smoothstep(-.22,.17,nl)+.44*max(.0,nl);
	DIFFUSE_LIGHT+=LIGHT_COLOR*ATTENUATION*diffuse/PI;
	float shine=smoothstep(.942,.998,dot(NORMAL,normalize(VIEW+LIGHT)));
	SPECULAR_LIGHT+=LIGHT_COLOR*ATTENUATION*.042*shine*max(nl,.0);
}
