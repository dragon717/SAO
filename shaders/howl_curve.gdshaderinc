// Three.js r170, common/tonemapping shader functions adapted for Godot.
// Copyright 2010-2024 three.js authors. MIT notice in art/licenses/Howl-interior.txt.
vec3 film_curve(vec3 linear_color){
	const mat3 input_matrix=mat3(vec3(.59719,.076,.02840),vec3(.35458,.90834,.13383),vec3(.04823,.01566,.83777));
	const mat3 output_matrix=mat3(vec3(1.60475,-.10208,-.00327),vec3(-.53108,1.10813,-.07276),vec3(-.07367,-.00605,1.07602));
	vec3 v=input_matrix*(linear_color*(1.03/.6));
	vec3 a=v*(v+.0245786)-.000090537;
	vec3 b=v*(.983729*v+.4329510)+.238081;
	return clamp(output_matrix*(a/b),0.,1.);
}
