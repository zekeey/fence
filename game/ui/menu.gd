extends Control
var game
var box
var shade
var title=preload("res://art/fonts/CormorantGaramond_400Regular.ttf")
var sans=preload("res://art/fonts/DMSans_400Regular.ttf")
var bold=preload("res://art/fonts/DMSans_700Bold.ttf")

func _ready():
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	var t=Theme.new()
	t.default_font=sans
	t.default_font_size=17
	for kind in ["normal","hover","pressed","focus"]:
		var s=StyleBoxFlat.new()
		s.bg_color={"normal":Color(1,1,1,.07),"hover":Color(1,1,1,.17),"pressed":Color(1,1,1,.26),"focus":Color(1,1,1,.0)}[kind]
		s.set_corner_radius_all(5)
		s.set_content_margin_all(9)
		if kind=="focus":
			s.border_color=Color(1,1,1,.5)
			s.set_border_width_all(1)
		for c in ["Button","OptionButton"]:
			t.set_stylebox(kind,c,s)
	theme=t

func close():
	visible=false
	verdict=[]
	for c in get_children():
		c.queue_free()

func label(s,size,font=null,color=Color("f3ede0")):
	var l=Label.new()
	l.text=s
	l.add_theme_font_size_override("font_size",size)
	if font: l.add_theme_font_override("font",font)
	l.add_theme_color_override("font_color",color)
	l.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	box.add_child(l)
	return l

func button(s,f):
	var b=Button.new()
	b.text=s
	b.custom_minimum_size=Vector2(0,42)
	b.pressed.connect(f)
	box.add_child(b)
	return b

func two(a,f,b,g):
	var h=HBoxContainer.new()
	h.add_theme_constant_override("separation",8)
	box.add_child(h)
	for t in [[a,f],[b,g]]:
		var x=Button.new()
		x.text=t[0]
		x.custom_minimum_size=Vector2(0,42)
		x.size_flags_horizontal=SIZE_EXPAND_FILL
		x.pressed.connect(t[1])
		h.add_child(x)

func row(name):
	var h=HBoxContainer.new()
	var l=Label.new()
	l.text=name
	l.custom_minimum_size=Vector2(150,0)
	l.add_theme_color_override("font_color",Color(.95,.93,.88,.7))
	h.add_child(l)
	box.add_child(h)
	return h

func choice(name,key,items):
	var h=row(name)
	var o=OptionButton.new()
	o.size_flags_horizontal=SIZE_EXPAND_FILL
	for i in items: o.add_item(i)
	o.select(int(game.setup[key]))
	o.item_selected.connect(func(i):
		game.setup[key]=i
		game.keep()
		# (The two who fight behind the menu change at once.)
		if key=="dress" and game.mode=="menu":
			game.begin(true)
			game.mode="menu"
			game.hud.visible=false)
	h.add_child(o)

func slider(name,key,from,to):
	var h=row(name)
	var s=HSlider.new()
	s.min_value=from
	s.max_value=to
	s.step=.05
	s.value=game.setup[key]
	s.size_flags_horizontal=SIZE_EXPAND_FILL
	s.size_flags_vertical=SIZE_SHRINK_CENTER
	s.value_changed.connect(func(v): game.setup[key]=v; game.sound.volume=game.setup.volume; game.keep())
	h.add_child(s)

func tick(name,key,turned):
	var h=row(name)
	var c=CheckButton.new()
	c.button_pressed=bool(game.setup[key])!=turned
	c.toggled.connect(func(v): game.setup[key]=v!=turned; game.keep())
	h.add_child(c)

func settings():
	slider("Mouse speed","sensitivity",.2,3.)
	slider("Sound","volume",0.,1.)
	tick("Always face him","faces",false)
	tick("Parries must be exact","exact",false)
	tick("Show where he strikes","warns",false)
	tick("Show where he is open","opens",false)
	tick("Drum in an exchange","beats",false)
	var h=row("Blood")
	var c=CheckButton.new()
	c.button_pressed=game.setup.gore
	c.toggled.connect(func(v): game.setup.gore=v; game.keep())
	h.add_child(c)

func open(which):
	close()
	visible=true
	shade=ColorRect.new()
	shade.color=Color(.05,.045,.04,.80 if which!="start" else .86)
	add_child(shade)
	shade.set_anchors_and_offsets_preset(PRESET_LEFT_WIDE)
	shade.offset_right=430
	box=VBoxContainer.new()
	box.add_theme_constant_override("separation",10)
	box.position=Vector2(44,60)
	box.size=Vector2(342,0)
	box.custom_minimum_size=Vector2(342,0)
	add_child(box)
	match which:
		"start":
			label("Misura",54,title)
			box.position.y=16
			box.add_theme_constant_override("separation",7)
			choice("The duel","terms",["To the death","First blood, best of six"])
			choice("Your sword","mine",game.SWORDS)
			choice("His sword","his",game.SWORDS)
			choice("Opponent","level",game.LEVELS)
			button("Fight",func(): close(); game.begin(false)).grab_focus()
			two("Learn to fight",func(): open("learn"),"The attacks",func(): shown=-1; open("books"))
			choice("Costume","dress",game.DRESSES)
			choice("View","view",game.VIEWS)
			settings()
			button("Quit",game.quit_game)
			label("New here? Learn to fight. In the duel, H shows the controls.",14,null,Color(.95,.93,.88,.6))
		"books":
			books()
		"pause":
			label("Paused",44,title)
			button("Go on",func(): game.resume()).grab_focus()
			button("The attacks",func(): shown=-1; open("books"))
			choice("View","view",game.VIEWS)
			settings()
			if game.lessons.on: button("The lessons",func(): open("learn"))
			button("Give up, back to the menu",func(): close(); game.lessons.leave(); game.begin(true); game.show_menu())
		"learn":
			label("Learn to fight",40,title)
			label("Short lessons, one thing at a time. Nobody dies in them.",15,null,Color(.95,.93,.88,.7))
			box.add_theme_constant_override("separation",5)
			var first=null
			for i in game.lessons.ALL.size():
				var known=int(game.setup.learned)>>i&1
				var b=button("%d   %s%s" % [i+1,game.lessons.ALL[i].name,"      learned" if known else ""],func(): close(); game.lessons.begin(i))
				b.alignment=HORIZONTAL_ALIGNMENT_LEFT
				b.custom_minimum_size.y=36
				if first==null and not known: first=b
			var back=button("Back",func(): open("pause" if game.mode=="paused" else "start"))
			(first if first!=null else back).grab_focus()
		"learned":
			label("That is all of it",40,title)
			label("Now a real duel. The Apprentice shows his attacks plainly and is slow to see yours. He fights fair for as long as you do.",15,null,Color(.95,.93,.88,.7))
			button("Fight the Apprentice",func(): game.setup.level=0; game.keep(); close(); game.begin(false)).grab_focus()
			button("The lessons again",func(): open("learn"))
			button("Back to the menu",func(): open("start"))
		"over":
			var w=int(game.state.winner)
			verdict=[label("",44,title),label("",16,null,Color(.95,.93,.88,.7))]
			judge()
			button("Fight again",func(): close(); game.begin(false)).grab_focus()
			button("Back to the menu",func(): close(); game.begin(true); game.show_menu())

# Each weapon's attacks, where to point for each, and the book it is out of.
const WHERE=["Above","Upper right","Upper left","Right","Left","Below","Middle","Middle, held"]
const ORDER=[0,1,3,5,4,2,6,7]
var shown=-1
func books():
	if shown<0: shown=int(game.setup.mine)
	shade.offset_right=760
	box.size.x=660
	box.custom_minimum_size.x=660
	box.add_theme_constant_override("separation",7)
	box.position.y=40
	var h=HBoxContainer.new()
	h.add_theme_constant_override("separation",8)
	box.add_child(h)
	for i in game.SWORDS.size():
		var b=Button.new()
		b.text=game.SWORDS[i]
		b.disabled=i==shown
		b.size_flags_horizontal=SIZE_EXPAND_FILL
		b.pressed.connect(func(): shown=i; open("books"))
		h.add_child(b)
	var a=game.shapes.schools[shown]
	label("On guard: %s" % a.guard[0],19,bold)
	if a.guard[1]!="": label(a.guard[1],12,null,Color(.95,.93,.88,.55))
	for k in ORDER:
		var l=a.lines[k]
		label("%s:  %s%s" % [WHERE[k],l[0],"  (%s)" % l[1] if l[1]!=l[0] else ""],16,bold)
		var goes="Goes for "+game.HIS_PLACES[int(l[4])] if k<6 else "Goes where you point"
		label(goes+(".  "+l[2] if l[2]!="" else ""),12,null,Color(.95,.93,.88,.55))
	var back="pause" if game.mode=="paused" else "start"
	button("Back",func(): shown=-1; open(back)).grab_focus()

# How it ended, as it stands: he who is left may yet die of his own wounds.
var verdict=[]
func judge():
	if verdict.is_empty() or not is_instance_valid(verdict[0]):
		return
	var w=int(game.state.winner)
	var me=game.state.m[0]
	if int(game.state.terms)==1 and not me.dead and not game.state.m[1].dead:
		var won=game.state.won
		verdict[0].text="Even" if w==-2 else "You have won" if w==0 else "He has won"
		var tail="Three bouts each." if w==-2 else "%d bouts to %d." % [int(won[0]),int(won[1])] if w==0 else "%d bouts to %d." % [int(won[1]),int(won[0])]
		var fair=game.conduct_of(0)
		var his_way=game.conduct_of(1)
		verdict[1].text=tail+"\n\n"+("You fought with honour." if fair=="" else "Not in the books of honour: %s." % fair)+("" if his_way=="" else "\nHe did not: %s." % his_way if fair=="" else "\nNor was he any better: %s." % his_way)
		return
	verdict[0].text="Both are dead" if w==-1 else "He is dead" if w==0 and me.loses>.001 else "You live" if w==0 else "You are dead"
	var more=""
	if w==0 and me.loses>.001:
		more=" You are senseless, and still bleeding." if me.out else " You are still bleeding: %d%% of your blood is left." % int(me.blood*100.)
	var mine=game.conduct_of(0)
	var his=game.conduct_of(1)
	more+="\n\n"+("You fought with honour." if mine=="" else "Not in the books of honour: %s." % mine)
	if his!="": more+=("\nNor was he any better: %s." if mine!="" else "\nHe did not: %s.") % his
	verdict[1].text="%d seconds.%s" % [int(game.state.over/240.),more]

func _process(_dt):
	if visible: judge()
