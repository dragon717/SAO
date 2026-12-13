extends RefCounted
## Distilled NeDO direction and scale. Distilled in 上海滩 by tools/cloth/distill.py.
## Upstream checkpoint and Apache-2.0 attribution in art/licenses/NeDO-LICENSE.txt.
static func correction(g:Vector3,old:Vector3,step:Vector3,near:Vector3)->Vector3:
	var result:=Vector3.ZERO
	var h:Vector3
	h=g*(-0.54470605)+old*(0.18816352)+step*(0.56547898)+near*(-0.29278496)
	result+=(h/(Vector3.ONE+h.abs()))*(1.48120165)
	h=g*(0.23164955)+old*(0.69142812)+step*(2.81013846)+near*(0.19110371)
	result+=(h/(Vector3.ONE+h.abs()))*(-0.55496466)
	h=g*(0.12217643)+old*(0.12587482)+step*(2.71311688)+near*(0.55675232)
	result+=(h/(Vector3.ONE+h.abs()))*(-1.09857941)
	h=g*(-0.38428757)+old*(-0.04065488)+step*(0.19393066)+near*(-0.12257935)
	result+=(h/(Vector3.ONE+h.abs()))*(1.62411392)
	h=g*(-0.45252523)+old*(-0.07711831)+step*(5.91920471)+near*(-0.62981409)
	result+=(h/(Vector3.ONE+h.abs()))*(-1.55437243)
	h=g*(0.24860235)+old*(0.10447701)+step*(8.86221886)+near*(0.09570706)
	result+=(h/(Vector3.ONE+h.abs()))*(2.17274499)
	return result
