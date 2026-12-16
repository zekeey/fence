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
	print("Effects, seek and reuse errors ",errors)
	quit(int(errors>0))
