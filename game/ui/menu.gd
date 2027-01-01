extends Control
# The menu: a dark page at the left, and on it one line under the other. Every line is the same thing: a name, and at its right
# what it is set to. A click, or left and right, sets it to the next. Nothing here is drawn while he fights.
const INK=Color("f3ede0")
const SOFT=Color(.95,.93,.88,.62)
const TITLE=preload("res://art/fonts/CormorantGaramond_400Regular.ttf")
const SANS=preload("res://art/fonts/DMSans_400Regular.ttf")
const BOLD=preload("res://art/fonts/DMSans_700Bold.ttf")
const WIDE=372.
var game
var page
var list
var back_to=""           # Where Escape goes from here: a page, "go on", or nowhere.
var opened=-1            # The picture in which this page was opened: the key that did it does not close it again.
var verdict=[]
var till_judged=0.

func _ready():
	set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	var t=Theme.new()
	t.default_font=SANS
	t.default_font_size=18
	for kind in ["normal","hover","pressed","focus","disabled"]:
		var s=StyleBoxFlat.new()
		s.bg_color=Color(1,1,1,{"normal":0.,"hover":.07,"pressed":.14,"focus":.07,"disabled":0.}[kind])
		s.border_color=INK
		s.border_width_left=2 if kind in ["hover","pressed","focus"] else 0
		s.content_margin_left=14
		s.content_margin_right=12
		s.content_margin_top=7
		s.content_margin_bottom=7
		t.set_stylebox(kind,"Button",s)
	t.set_color("font_color","Button",INK)
	t.set_color("font_hover_color","Button",INK)
	t.set_color("font_focus_color","Button",INK)
	t.set_color("font_pressed_color","Button",INK)
	t.set_color("font_disabled_color","Button",SOFT)
	var groove=StyleBoxFlat.new()
	groove.bg_color=Color(1,1,1,.16)
	groove.content_margin_top=1.5
	groove.content_margin_bottom=1.5
	t.set_stylebox("slider","HSlider",groove)
	var full=groove.duplicate()
	full.bg_color=INK
	t.set_stylebox("grabber_area","HSlider",full)
	t.set_stylebox("grabber_area_highlight","HSlider",full)
	theme=t

func close():
	visible=false
	verdict=[]
	back_to=""
	for c in get_children(): c.queue_free()

# ---- What a page is made of. ----
func sheet(wide=WIDE,between=0):
	page=ColorRect.new()
	page.color=Color(.05,.045,.04,.86)
	add_child(page)
	page.set_anchors_and_offsets_preset(PRESET_LEFT_WIDE)
	page.offset_right=wide+72.
	list=VBoxContainer.new()
	list.add_theme_constant_override("separation",between)
	list.position=Vector2(36,40)
	list.size=Vector2(wide,0)
	list.custom_minimum_size=Vector2(wide,0)
	add_child(list)

func words(s,big=15,font=SANS,color=SOFT):
	var l=Label.new()
	l.text=s
	l.add_theme_font_override("font",font)
	l.add_theme_font_size_override("font_size",big)
	l.add_theme_color_override("font_color",color)
	l.autowrap_mode=TextServer.AUTOWRAP_WORD_SMART
	l.custom_minimum_size.x=list.size.x
	list.add_child(l)
	return l

func heading(s,big=46):
	var l=words(s,big,TITLE,INK)
	l.position.x=14
	gap(10)
	return l

func gap(high=16):
	var g=Control.new()
	g.custom_minimum_size.y=high
	g.mouse_filter=MOUSE_FILTER_IGNORE
	list.add_child(g)

func item(name,does,font=null):
	var b=Button.new()
	b.text=name
	b.alignment=HORIZONTAL_ALIGNMENT_LEFT
	if font: b.add_theme_font_override("font",font)
	b.pressed.connect(does)
	list.add_child(b)
	return b

# What a line is set to, at its right.
func value_at(b):
	var l=Label.new()
	l.horizontal_alignment=HORIZONTAL_ALIGNMENT_RIGHT
	l.vertical_alignment=VERTICAL_ALIGNMENT_CENTER
	l.mouse_filter=MOUSE_FILTER_IGNORE
	l.add_theme_color_override("font_color",SOFT)
	b.add_child(l)
	l.set_anchors_and_offsets_preset(PRESET_FULL_RECT)
	l.offset_right=-12
	return l

func choice(name,key,of,then=null):
	var b=item(name,func(): pass)
	var l=value_at(b)
	var tell=func(): l.text=of[int(game.setup[key])]
	var turn=func(by):
		game.setup[key]=posmod(int(game.setup[key])+by,of.size())
		game.keep()
		tell.call()
		if then: then.call()
	b.pressed.connect(func(): turn.call(1))
	b.gui_input.connect(func(e):
		if e.is_action_pressed("ui_left") or e.is_action_pressed("ui_right"):
			turn.call(1 if e.is_action_pressed("ui_right") else -1)
			b.accept_event())
	tell.call()
	return b

func tick(name,key,then=null):
	var b=item(name,func(): pass)
	var l=value_at(b)
	var tell=func():
		l.text="On" if bool(game.setup[key]) else "Off"
		l.add_theme_color_override("font_color",INK if bool(game.setup[key]) else SOFT)
	b.pressed.connect(func():
		if then: then.call(not bool(game.setup[key]))
		else:
			game.setup[key]=not bool(game.setup[key])
			game.keep()
		tell.call())
	tell.call()
	return b

func slider(name,key,from,to):
	var h=HBoxContainer.new()
	h.custom_minimum_size.y=37
	var l=Label.new()
	l.text="   "+name
	l.size_flags_horizontal=SIZE_EXPAND_FILL
	h.add_child(l)
	var s=HSlider.new()
	s.min_value=from
	s.max_value=to
	s.step=.05
	s.value=game.setup[key]
	s.custom_minimum_size.x=150
	s.size_flags_vertical=SIZE_SHRINK_CENTER
	s.value_changed.connect(func(v): game.setup[key]=v; game.sound.volume=game.setup.volume; game.keep())
	h.add_child(s)
	list.add_child(h)

# ---- The pages. ----
func home(): return "pause" if game.mode=="paused" else "start"

func open(which):
	close()
	visible=true
	opened=Engine.get_process_frames()
	match which:
		"start":
			sheet()
			heading("Misura",64)
			item("Fight",func(): close(); game.begin(false),BOLD).grab_focus()
			item("Learn to fight",func(): open("learn"))
			gap()
			choice("The duel","terms",["To the death","First blood, best of six"])
			choice("Your sword","mine",game.SWORDS)
			choice("His sword","his",game.SWORDS)
			choice("Opponent","level",game.LEVELS)
			gap()
			item("The attacks",func(): shown=-1; open("books"))
			item("Settings",func(): open("settings"))
			item("Quit",game.quit_game)
		"settings":
			sheet()
			back_to=home()
			heading("Settings",40)
			choice("View","view",game.VIEWS)
			# (The two who fight behind the menu change at once. In the middle of a duel nobody changes his coat.)
			if home()=="start": choice("Costume","dress",game.DRESSES,func(): game.begin(true); game.mode="menu"; game.hud.visible=false)
			tick("Blood","gore",game.switch_blood)
			tick("Show where he strikes","warns")
			tick("Show where he is open","opens")
			gap()
			tick("Parries must be exact","exact")
			tick("Always face him","faces")
			slider("Mouse speed","sensitivity",.2,3.)
			gap()
			slider("Sound","volume",0.,1.)
			tick("Drum in an exchange","beats")
			gap()
			item("Back",func(): open(home())).grab_focus()
		"pause":
			sheet()
			back_to="go on"
			heading("Paused",46)
			item("Go on",func(): game.resume(),BOLD).grab_focus()
			if game.lessons.on: item("The lessons",func(): open("learn"))
			item("The attacks",func(): shown=-1; open("books"))
			item("Settings",func(): open("settings"))
			gap()
			item("Give up",func(): close(); game.lessons.leave(); game.begin(true); game.show_menu())
		"learn":
			sheet()
			back_to=home()
			heading("Learn to fight",40)
			words("   One thing at a time. Nobody dies here.")
			gap(10)
			var first=null
			for i in game.lessons.ALL.size():
				var known=int(game.setup.learned)>>i&1
				var b=item(game.lessons.ALL[i].name,func(): close(); game.lessons.begin(i))
				if known: value_at(b).text="learned"
				elif first==null: first=b
			gap()
			var back=item("Back",func(): open(home()))
			(first if first!=null else back).grab_focus()
		"learned":
			sheet()
			back_to="start"
			heading("That is all of it",40)
			words("Now a real duel. The Apprentice shows his attacks plainly and is slow to see yours. He fights fair for as long as you do.",16)
			gap()
			item("Fight the Apprentice",func(): game.setup.level=0; game.keep(); close(); game.begin(false),BOLD).grab_focus()
			item("The lessons again",func(): open("learn"))
			item("Back",func(): open("start"))
		"books": books()
		"over":
			sheet()
			verdict=[heading("",46),words("",16)]
			judge()
			gap()
			item("Fight again",func(): close(); game.begin(false),BOLD).grab_focus()
			item("Back to the menu",func(): close(); game.begin(true); game.show_menu())

# Each weapon's attacks, where to point for each, and the book it is out of.
const WHERE=["Above","Upper right","Upper left","Right","Left","Below","Q","E, held"]
const ORDER=[0,1,3,5,4,2,6,7]
var shown=-1
func books():
	if shown<0: shown=int(game.setup.mine)
	sheet(690.,3)
	back_to=home()
	var h=HBoxContainer.new()
	list.add_child(h)
	for i in game.SWORDS.size():
		var b=Button.new()
		b.text=game.SWORDS[i]
		b.add_theme_font_override("font",TITLE)
		b.add_theme_font_size_override("font_size",34)
		b.add_theme_color_override("font_color",INK if i==shown else SOFT)
		b.pressed.connect(func(): shown=i; open("books"))
		h.add_child(b)
	gap(8)
	var a=game.shapes.schools[shown]
	words("On guard: "+a.guard[0],17,BOLD,INK)
	if a.guard[1]!="": words(a.guard[1],12)
	for k in ORDER:
		var l=a.lines[k]
		words("%s:  %s%s" % [WHERE[k],l[0],"  (%s)" % l[1] if l[1]!=l[0] else ""],17,BOLD,INK)
		words(("Goes for "+game.HIS_PLACES[int(l[4])] if k<6 else "Goes where you point")+(".  "+l[2] if l[2]!="" else ""),12)
	gap(10)
	item("Back",func(): shown=-1; open(home())).grab_focus()

# How it ended, as it stands: he who is left may yet die of his own wounds.
func judge():
	if verdict.is_empty() or not is_instance_valid(verdict[0]): return
	var w=int(game.state.winner)
	var me=game.state.m[0]
	var mine=game.conduct_of(0)
	var his=game.conduct_of(1)
	var honour="You fought with honour." if mine=="" else "Not in the books of honour: %s." % mine
	if his!="": honour+=("\nHe did not: %s." if mine=="" else "\nNor was he any better: %s.") % his
	var how=""
	var tail=""
	if int(game.state.terms)==1 and not me.dead and not game.state.m[1].dead:
		var won=game.state.won
		how="Even" if w==-2 else "You have won" if w==0 else "He has won"
		tail="Three bouts each." if w==-2 else "%d bouts to %d." % ([int(won[0]),int(won[1])] if w==0 else [int(won[1]),int(won[0])])
	else:
		how="Both are dead" if w==-1 else "He is dead" if w==0 and me.loses>.001 else "You live" if w==0 else "You are dead"
		tail="%d seconds." % int(game.state.over/240.)
		if w==0 and me.loses>.001:
			tail+=" You are senseless, and still bleeding." if me.out else " You are still bleeding: %d%% of your blood is left." % int(me.blood*100.)
	tail+="\n\n"+honour
	if verdict[0].text!=how: verdict[0].text=how
	if verdict[1].text!=tail: verdict[1].text=tail

func _process(dt):
	till_judged-=dt
	if verdict.is_empty() or till_judged>0.: return
	till_judged=.25
	judge()

func _unhandled_input(e):
	if not visible or back_to=="" or opened==Engine.get_process_frames() or not e.is_action_pressed("ui_cancel"): return
	get_viewport().set_input_as_handled()
	if back_to=="go on": game.resume()
	else: open(back_to)
