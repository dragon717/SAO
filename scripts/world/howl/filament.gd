extends RefCounted
## Nonstretch thread. A negative last pin releases the tag end, leaving
## gravity, contact friction and a short rest length to settle it.
const STEP:=1./120.
var p:=PackedVector3Array()
var old:=PackedVector3Array()
var length:=0.
var links:=0
var carry:=0.
var loose:=false
var friction:=.967
var table:=4.304
var free_age:=0.

func lay(n:int,a:Vector3,b:Vector3,slack:float):
	links=n
	p.resize(n+1)
	old.resize(n+1)
	carry=0.
	loose=false
	length=a.distance_to(b)+slack
	for i in n+1:
		var u:=float(i)/n
		p[i]=a.lerp(b,u)+Vector3.DOWN*slack*sin(u*PI)
		old[i]=p[i]

func cut(count:int):
	if loose:return
	length*=float(count)/links
	links=count
	p.resize(count+1)
	old.resize(count+1)
	loose=true
	free_age=0.

func solve(anchor:Vector3,tip:Vector3,total:float,dt:float,accel:Vector3):
	if loose:free_age+=dt
	length=total if loose else maxf(total,anchor.distance_to(tip))
	var chord:=length/links
	carry=minf(carry+dt,STEP*8.)
	var from:=p[0]
	var end:=p[links]
	var initial:=carry
	while carry>=STEP:
		carry-=STEP
		var t:=1.-carry/initial
		var a:=from.lerp(anchor,t)
		var b:=end.lerp(tip,t)
		var last:=links+int(loose)
		for i in range(1,last):
			var q:=p[i]
			p[i]+=(q-old[i])*friction+accel*(STEP*STEP)
			old[i]=q
		for it in 7:
			p[0]=a
			if not loose:p[links]=b
			for n in links:
				var j:=links-1-n if it%2 else n
				var diff:=p[j+1]-p[j]
				var r:=diff.length()
				if r<.000004:continue
				var correction:=diff*(1.-chord/r)
				if j==0:p[j+1]-=correction
				elif j+1==links and not loose:p[j]+=correction
				else:
					p[j]+=.5*correction
					p[j+1]-=.5*correction
			for i in range(1,last):
				var q:=p[i]
				var seat:=Vector2(q.x+5.29,q.z-3.527).length()
				var floor_y:=table
				if seat<.125:floor_y=maxf(floor_y,4.367+.083*sqrt(maxf(.0,1.-seat*seat/.015625)))
				if q.y<floor_y:
					q.y=floor_y
					p[i]=q
					old[i]=old[i].lerp(q,.283)
	p[0]=anchor
	if not loose:p[links]=tip

func draw(target,r:float):
	for j in links:target.line(p[j],p[j+1],r)

