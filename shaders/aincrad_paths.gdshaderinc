// One survey for exposed earth and rooted grass. Coordinates in horizontal world metres.
// The curved summer verge and the approach through the mills match habitat.py.
vec2 old_road(vec2 p) {
	float north=-p.y;
	float path=54.*sin(north*.0033)+84.*sin(north*.00161);
	float trunk=abs(p.x+path*(1.-smoothstep(8180.,9110.,north)));
	float y=north-1056.;
	float west=-736.+2.7*sin(y*.127)+y*.235+.63*sin(.321*y);
	west=mix(-736.-.473*y+7.31*sin(y*.043),west,1.-smoothstep(28.,212.,abs(y)));
	west=mix(-path,west,smoothstep(72.,929.,north));
	float east=mix(-path,852.+13.*sin(north*.019),smoothstep(164.,1393.,north));
	float fork=min(abs(p.x-west)+max(.0,abs(north-721.)-866.),abs(p.x-east)+max(.0,abs(north-772.)-685.));
	vec2 relative=vec2(p.x+73.,north-198.);
	float along=dot(relative,vec2(.789,.615));
	float side=dot(relative,vec2(.615,-.789))-4.1-12.91*sin(along*.0276)-8.41*sin(along*.0437)-1.411*cos(along*.096);
	float cut=abs(side)+max(.0,max(12.-along,along-476.));
	float height=north+334.;
	float terrace=abs(p.x+138.+26.*sin(height*.024)+.205*(height-9300.));
	terrace+=max(.0,abs(height-9345.)-191.);
	float lane=min(min(trunk,fork),min(cut,terrace));
	float weathered=(1.-smoothstep(3.,5.,cut))*smoothstep(9.,29.,along)*(1.-smoothstep(291.,479.,along));
	return vec2(lane,weathered);
}
