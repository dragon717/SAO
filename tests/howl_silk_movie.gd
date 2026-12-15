extends "res://tests/howl_life_movie.gd"
## A full morning-to-night walk. The same cabin controls lift each hem
## and take a sip. No changing the clock, cloth poses or cup transforms.
func brush(id:int,zoom:float):
	var fabric=c.space.linen.resting
	var panel=fabric.panels[id]
	var near:Vector3=panel.model.position+panel.p[9*21+4]
	var pre:=int(fabric.touches)
	var title:=["Towel","Throw","Runner"]
	await look_for(.81,near,zoom,title[id])
	await look_for(.32,near,zoom)
	activate("Hem"+str(id))
	await look_for(.82,near+UP*.147,zoom+4.)
	await look_for(1.31,near+UP*.18,zoom-4.)
	ensure(fabric.touches>pre and panel.optimizer.applied>0,"Touch each textile")

func sip(i:int):
	var cups=c.space.drinks
	var cup:Dictionary=cups.cups[i]
	var point:Vector3=cup.fill.position
	var spot:Vector3=c.local_player(game)
	var view:=point-spot
	view.y=.0
	var horizon:=spot+view.normalized()*2.72+UP*1.17
	await look_for(.43,point,53.,cup.tag)
	activate("Drink"+str(i))
	await look_for(.87,horizon,68.)
	await look_for(.71,horizon,73.)
	await look_for(.93,point,57.)
	ensure(cup.sips==1 and cups.closest<.012 and cups.index<0,"Sip at rim and return "+cup.tag)

func detail(cue:String):
	if errors>0:return
	var room=c.space
	match cue:
		"breakfast":
			await walk(.70,-1.107,-1.31,room.pins.tea1,56.,"Ceylon cup")
			await sip(1)
			await walk(.841,-1.838,-1.289,Vector3(-1.896,.923,-1.841),57.)
			await brush(2,62.)
			await super.detail(cue)
			await walk(.86,-2.635,-1.297,room.pins["tea-1"],57.,"Coffee cup")
			await sip(0)
			var cake:Vector3=room.snacks.portions[7].model.position
			await walk(.67,-2.941,-1.273,cake,45.,"Strawberry slice")
			await look_for(.686,cake+UP*.024,34.)
			activate("Food7")
			await look_for(1.32,cake.lerp(room.pins.sideplate,.96),47.,"Cake on saucer")
			await look_for(.65,room.pins.sideplate+UP*.07,41.)
			ensure(room.snacks.dishes[0]==7 and room.snacks.portions[8].model.visible,"Cake divided")
		"window":
			await brush(1,69.)
			await super.detail(cue)
		"splash":
			await super.detail(cue)
			await brush(0,64.)
		_:
			await super.detail(cue)

func return_at_dusk():
	# Cross the deck during descent. The clock advances in the actual
	# simulation while we walk. No cuts or changes to the time of day.
	await look_for(.97,ATTIC*Vector3(-1.27,4.21,9.326),62.,"Valley")
	for i in 23:
		if c.sunlit.late>=56.68:break
		await look_for(.51,ATTIC*Vector3(-1.27+i*.125,4.206-i*.031,9.641),62.)
	await super.detail("night")
	for i in 45:
		if k.stage==0:break
		await look_for(.564,Vector3(-5.336,4.41,2.941),47.)
