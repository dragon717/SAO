shader_type spatial;
render_mode cull_disabled, specular_disabled;
uniform float tick;
uniform vec3 car;
uniform float wind;
uniform float speed;
varying vec4 dye;
void vertex() {
	vec3 p=MODEL_MATRIX[3].xyz;
	dye=COLOR;
	float h=max(0.,VERTEX.y);
	float breath=.42+.19*sin(.86*p.x+.69*p.z+1.71*tick)+.22*sin(p.x*.43+p.z*.31+tick*2.);
	float bend=(1.-smoothstep(3.,9.,length(car.xz-p.xz)))*speed;
	VERTEX.x+=h*h*(wind*breath*.75+bend*sign(p.x-car.x)*.88);
	VERTEX.y-=h*(.32*bend+.06*wind);
	VERTEX.z+=h*h*.17*sin(3.22*tick+p.x);
	NORMAL=normalize(vec3(.18,1.,.12));
}
void fragment(){
	ALBEDO=dye.rgb;
	EMISSION=dye.rgb*.17;
}
