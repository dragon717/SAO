uniform float world_time=0.;
uniform float evening=0.;
float meadow_wind(vec2 p){
	float a=dot(p,vec2(.56,.34))-world_time*1.94;
	return .41+.32*sin(a+.42*cos(p.y*.76+world_time))+.16*sin(2.21*a+.65*p.y)+.08*cos(a*3.7);
}
