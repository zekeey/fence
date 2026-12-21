extends SceneTree
var core
var stage
var errors=0
func _initialize():
	call_deferred("start")

func check(value,msg):
	if not value:
		errors+=1
		print("FAIL ",msg)

func send(command):
	return JSON.parse_string(core.call("run",command))

func start():
	core=ClassDB.instantiate("MisuraCore")
	stage=load("res://view/stage.gd").new()
	root.add_child(stage)
	var baseline=[]
	for level in 3:
		stage.blood=level
		stage.injuries.clear_all()
		var s=send("N 2 2 5.85 3 0 1001 0 0 0")
		var snapshots=[]
		var first=-1
		while s.finish<0 and s.t<28800:
			s=send("A 72 0")
			stage.view(s,1,0)
			if not s.marks.is_empty() and first<0:
				first=s.marks[0].t
			snapshots.append(JSON.stringify(s))
		if level==0:
			baseline=snapshots
		check(snapshots==baseline,"effects changed state")
		check(first>0 and s.finish>0,"missing impacts")
		if first<=0:
			continue
		for tick in [int(first)-1,int(first),int(first)+1,int(first),int(first)-1,int(first)+304,int(s.finish),int(s.finish)-1]:
			s=send("S %d" % tick)
			stage.view(s,6,1)
			var count=stage.injuries.active.size()
			if tick<first:
				check(count==0,"mark before first")
			elif level==2:
				check(count==0,"markers disabled")
			elif tick<=first+1:
				check(count==1,"first mark count")
			elif level==0 and tick>first+303:
				check(count==s.marks.size(),"mark persistence")
			stage.view(s,6,1)
			check(stage.injuries.active.size()==count,"duplicate mark")
		print("mode ",level," first impact ",first," snapshot batches ",snapshots.size())
	parts()
	print("Effects, seek and reuse errors ",errors)
	quit(int(errors>0))

# Parts that came off are drawn once each, from the displayed tick alone.
func parts():
	var tested=0
	var kinds={}
	for seed_ in range(90000,90030):
		stage.injuries.clear_all()
		var s=send("N 2 2 5.85 1 1 %d 0 0 0 3" % seed_)
		while s.finish<0 and s.t<28800:
			s=send("A 240 0")
		for who in 2:
			for q in s.p[who].pieces:
				tested+=1
				kinds[int(q.part)]=true
				for t in [int(q.t)-1,int(q.t),int(q.t)+200,int(q.t)-1,int(s.end)]:
					s=send("S %d" % t)
					stage.view(s,1,0)
					var body=stage.fighters[who]
					var cut=0
					for m in body.skins:
						cut+=int(m.get_shader_parameter("severed")==true)
					check(body.parted.pieces.size()==s.p[who].pieces.size(),"piece count")
					check((cut>0)==(s.p[who].cuts.size()>0),"cut plane")
					check(body.parted.faces.size()==s.p[who].cuts.size(),"cut face")
					if s.p[who].cuts.is_empty():
						for item in body.links+body.sockets:
							check(item[0].visible,"whole body")
					for made in body.parted.pieces.values():
						for item in made.links:
							# A cut link is drawn whole and ended by the plane of the cut,
							# so its middle may be in the part that is not drawn. Judge it
							# by the end that is.
							var y=item[0].position.y
							if item[0] in made.cut:
								# The trunk is drawn turned over (parted.gd, pose),
								# so its drawn end is the lower one in its own frame.
								var end=-.5 if item[1]==0 and item[2]==1 else .5
								y=maxf(y,(item[0].transform*Vector3(0,end,0)).y)
							check(item[0].transform.origin.is_finite() and y>-.05,"piece in place")
		if tested>40 and kinds.size()>3:
			break
	check(tested>20 and kinds.size()>3,"too few cuts to judge")
	print("parts drawn and put back ",tested," kinds ",kinds.size())
