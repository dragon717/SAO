extends RefCounted
## Adapted from the shared 上海滩 clothing solver. See art/licenses/NeDO-LICENSE.txt.
## One bounded optimizer iteration on a spring graph. The surrogate is learned
## from NeDO's actual update, never a table of poses, a clock, or a wind curve.
const Model=preload("res://scripts/gameplay/cloth/cloth_update.gd")
var gradient:=PackedVector3Array()
var last:=PackedVector3Array()
var previous:=PackedVector3Array()
var adjacent:=PackedVector3Array()
var degree:=PackedFloat32Array()
var applied:=0
var last_work:=0.

func reset():
	last.fill(Vector3.ZERO);previous.fill(Vector3.ZERO)
	applied=0;last_work=0.

func relax(p:PackedVector3Array,edges:PackedInt32Array,rest:PackedFloat32Array,mobile:PackedFloat32Array,trust:float):
	var count:=p.size()
	if count!=gradient.size():
		gradient.resize(count);last.resize(count);previous.resize(count)
		adjacent.resize(count);degree.resize(count)
		reset()
	gradient.fill(Vector3.ZERO);adjacent.fill(Vector3.ZERO);degree.fill(0.)
	for k in rest.size():
		var a:=edges[k*2];var b:=edges[k*2+1]
		var d:=p[a]-p[b]
		var strain:=d*(1.-rest[k]/maxf(.00001,d.length()))
		gradient[a]+=strain;gradient[b]-=strain
		degree[a]+=1.;degree[b]+=1.
	var sum:=0.;var active:=0
	for i in count:
		if mobile[i]<=0.:gradient[i]=Vector3.ZERO;continue
		gradient[i]/=maxf(degree[i],1.)
		sum+=gradient[i].length_squared()
		active+=1
	var scale:=sqrt(sum/maxi(1,3*active))
	last_work=0.
	if scale<.0000005:return
	for k in rest.size():
		var a:=edges[2*k];var b:=edges[2*k+1]
		adjacent[a]+=gradient[b]
		adjacent[b]+=gradient[a]
	var limit:=minf(trust,scale*1.35)
	var bound:=Vector3.ONE*4.
	for i in count:
		if mobile[i]<=0.:continue
		var g:=gradient[i]
		var v:=Model.correction((g/scale).clamp(-bound,bound),(last[i]/scale).clamp(-bound,bound),
			previous[i],(adjacent[i]/(maxf(degree[i],1.)*scale)).clamp(-bound,bound))
		var move:=(v*scale).limit_length(limit)*mobile[i]
		# Reject uphill corrections. Hard contact planes and pins are handled
		# after this pass and cannot be overruled by network predictions.
		if move.dot(g)>=0.:move=Vector3.ZERO
		p[i]+=move
		previous[i]=(move/scale).limit_length(2.)
		last[i]=g
		last_work+=move.length()
	applied+=1
