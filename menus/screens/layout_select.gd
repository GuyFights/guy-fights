## Step 3: the layout, its preview and its area size (FightFlow.cpp, layoutSelect).
## The creator is creator.gd.
extends RefCounted

const Rows := preload("res://menus/rows.gd")
const TOP := 120.0
const HEIGHT := 132.0
const TRACK := Rect2(1008, 614, 130, 8)
const SIZES := ["Small", "Medium", "Large", "Advanced", "Original"]

var setup: GuyFightSetup
var layouts: Array = []
var offset := 0.0
var most := 0.0
var size_open := false
var status := ""
var dragging := false
var rows := {}
var confirm := false     # asking before a layout is deleted
var want_focus := -1     # a button to put the keyboard on after the next draw

func enter(app: Node, data: Dictionary) -> void:
	setup = data.setup
	_reload(app)

## Back from the creator or a test.
func resume(app: Node) -> void:
	_reload(app)

func _reload(app: Node) -> void:
	layouts = app.profile.layouts()
	offset = _chosen_index() * HEIGHT

func _choose(app: Node, id: String) -> void:
	setup.set("layout", id)
	app.changed()
	_reload(app)

func _chosen_index() -> int:
	var id: String = setup.info().layout
	for i in layouts.size():
		if layouts[i].id == id:
			return i
	return 0

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var info := setup.info()
	var selected := _chosen_index()
	var guys: int = info.simultaneous
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Area layout", 44, 34, 34)
	kit.text("Step 3 of 3: Layout", 1110, 44, 16, kit.MUTED, 1.0)
	kit.line(Vector2(44, 92), Vector2(1236, 92), kit.DIVIDER)
	most = maxf(0.0, layouts.size() * HEIGHT - 640)
	offset = clampf(offset, 0, most)
	kit.clip(Rect2(36, TOP, 450, 628))
	rows = {}
	for i in layouts.size():
		var l: Dictionary = layouts[i]
		var r := Rect2(40, TOP + i * HEIGHT - offset, 440, HEIGHT - 8)
		rows[kit.buttons.size()] = i * HEIGHT
		kit.button(87600 + i, "", r, true, i == selected, 12)
		if r.end.y < TOP or r.position.y > 760:
			continue
		Rows.draw_layout(kit, l, Rect2(r.position.x + 8, r.position.y + 8, 170, r.size.y - 16))
		var sel: bool = i == selected
		var white: Color = kit.theme_colors.get("selectedText", kit.WHITE)
		var name_color: Color = white if sel else kit.INK
		var fact: Color = white if sel else kit.MUTED
		var x := r.position.x + 192
		kit.text(l.name, x, r.position.y + 12, 19, name_color)
		if info.coop:
			kit.text("Automatic Henchman spawns" if l.hench_spawn_count == 0 else "%d Henchman spawns" % l.hench_spawn_count, x, r.position.y + 42, 14, fact)
		else:
			kit.text("%d %s" % [l.capacity, "player" if l.capacity == 1 else "players"], x, r.position.y + 42, 14, fact)
		kit.text("%d x %d tiles" % [l.width, l.height], x, r.position.y + 62, 13, fact)
		kit.text("Yours" if l.own else "Built in", x, r.position.y + 82, 13, fact)
		var warn: Color = Color8(255, 214, 214) if sel else Color8(176, 32, 32)
		if l.issues:
			kit.text("Needs fixing", x, r.position.y + 102, 13, warn)
		elif not info.coop and not l.classic and l.capacity < guys:
			kit.text("Too small for %d" % guys, x, r.position.y + 102, 13, warn)
	kit.clip(null)
	var chosen := setup.layout_info(layouts[selected].id)
	var capacity: int = chosen.capacity
	kit.rounded(Rect2(500, 112, 740, 392), 10, kit.BORDER)
	kit.rounded(Rect2(502, 114, 736, 388), 8, kit.WHITE, false)
	Rows.draw_layout(kit, chosen.sized, Rect2(512, 122, 716, 372), true)
	kit.text(chosen.name, 500, 512, 22)
	kit.text("%d %s · %d x %d tiles · %s · Area %d x %d px" % [capacity, "player" if capacity == 1 else "players", chosen.width, chosen.height, "Created by you" if chosen.own else "Built in", chosen.area_width, chosen.area_height], 500, 540, 14, kit.MUTED)
	var size: int = chosen.size_choice
	var shown := "Original" if size == 4 else "%s  x%s" % [SIZES[size], _short(chosen.scale)]
	if not size_open:
		kit.text("Area size: " + shown, 500, 611, 16)
		kit.button(87865, "Advanced", Rect2(1076, 598, 164, 44), true, false, 15)
	else:
		kit.text("Area size", 500, 582, 12, kit.MUTED)
		var order := [4, 0, 1, 2, 3] if chosen.classic else [0, 1, 2, 3]
		var x := 500.0
		for k in order:
			var w: float = {4: 100.0, 3: 104.0, 1: 96.0}.get(k, 80.0)
			kit.button(87870 + k, SIZES[k], Rect2(x, 598, w, 44), true, size == k, 15)
			x += w + 8
		kit.button(87865, "Done", Rect2(1152, 598, 88, 44), true, false, 15)
	var issues_text: String = chosen.problems
	var note := ""
	var good := false
	if not issues_text.is_empty():
		note = issues_text
	elif info.coop and capacity < guys and not chosen.classic:
		note = "This layout has %d %s for %d Guys. The others start on open tiles beside them." % [capacity, "start" if capacity == 1 else "starts", guys]
		good = true
	elif capacity < guys and not chosen.classic:
		note = "This layout has room for %d Guys, but %d %s." % [capacity, guys, "start in the area" if info.effective_relay else "are playing"]
	else:
		note = "The original box." if chosen.classic else "Ready to play."
		good = true
	if size_open and size == 3:
		# The scale slider takes the note's place on its row.
		var fraction: float = clampf((info.area_advanced - 0.5) / 2.5, 0.0, 1.0)
		kit.rounded(TRACK, 4, Color8(176, 196, 208), false)
		kit.rounded(Rect2(TRACK.position, Vector2(TRACK.size.x * fraction, 8)), 4, kit.ACCENT)
		kit.rounded(Rect2(TRACK.position.x + TRACK.size.x * fraction - 7, TRACK.position.y - 8, 14, 24), 4, kit.BORDER)
		if chosen.largest < 3.0:
			kit.text("Up to x" + _short(chosen.largest), TRACK.position.x, TRACK.position.y + 22, 11, kit.MUTED)
		kit.button(87880, "", Rect2(TRACK.position.x - 6, TRACK.position.y - 12, TRACK.size.x + 12, 32), true, false, 0)
	kit.paragraph(note, 500, 562, 740, 14, Color8(30, 120, 60) if good else Color8(176, 32, 32), 1.3)
	var playable: bool = chosen.valid and (info.coop or capacity >= guys or chosen.classic)
	kit.button(87800, "Start", Rect2(500, 656, 230, 52), playable, false, 20)
	var mine: bool = chosen.own
	kit.button(87801, "Create New", Rect2(744, 656, 230, 52), true, false, 16)
	kit.button(87802 if mine else 87803, "Edit" if mine else "Edit a copy", Rect2(988, 656, 252, 52), true, false, 16)
	kit.button(87805, "Import", Rect2(500, 716, 170, 40), true, false, 14)
	kit.button(87806, "Export", Rect2(684, 716, 170, 40), true, false, 14)
	if mine:
		kit.button(87803, "Duplicate", Rect2(868, 716, 170, 40), true, false, 14)
		kit.button(87804, "Delete", Rect2(1052, 716, 188, 40), true, false, 14)
	if not status.is_empty():
		kit.text(status, 860, 766, 13, Color8(176, 32, 32) if status.begins_with("Could not") or "not" in status else Color8(30, 120, 60), 0.5)
	kit.button(99, "Back", Rect2(1136, 26, 100, 44), true, false, 16)
	if confirm:
		app.modal("Delete this layout?")
		kit.paragraph("\"%s\" will be removed from your layouts folder. This cannot be undone." % chosen.name, 434, 296, 412, 16, kit.INK, 1.4)
		kit.button(87850, "Delete", Rect2(434, 516, 200, 48), true, false, 15)
		kit.button(87851, "Keep it", Rect2(646, 516, 200, 48), true, false, 15)
	if want_focus >= 0:
		for i in kit.buttons.size():
			if kit.buttons[i].id == want_focus:
				kit.focus = i
		want_focus = -1

static func _short(v: float) -> String:
	return str(int(v * 100 + 0.5) / 100.0).left(4)

func press(app: Node, id: int) -> void:
	var chosen: Dictionary = layouts[_chosen_index()]
	if confirm:
		if id == 87850:
			GuyCreator.remove_layout(app.profile, chosen.id)
			status = "Layout deleted."
			_choose(app, "classic")
		confirm = false
		app.kit.buttons = []
		return
	if id == 99:
		app.back()
	elif id >= 87600 and id < 87800:
		if id - 87600 < layouts.size():
			status = ""
			setup.set("layout", layouts[id - 87600].id)
			app.changed()
	elif id == 87865:
		size_open = not size_open
	elif id >= 87870 and id < 87875:
		setup.set("area_size", id - 87870)
		app.changed()
	elif id == 87800:
		status = app.start_fight(setup)
	elif id == 87801:
		status = ""
		app.open_creator("", 0, "fight", setup)
	elif id == 87802:
		status = ""
		app.open_creator(chosen.id, 1, "fight", setup)
	elif id == 87803:
		if chosen.own:
			var made: Dictionary = GuyCreator.duplicate_layout(app.profile, chosen.id)
			status = made.message
			if made.ok:
				_choose(app, made.id)
		else:
			status = ""
			app.open_creator(chosen.id, 2, "fight", setup)
	elif id == 87804 and chosen.own:
		confirm = true
		app.kit.buttons = []
		app.kit.focus = 1
	elif id == 87805:
		app.pick_file("Import a layout", PackedStringArray(["*.json ; Area layout"]), false, "", func(file):
			var made: Dictionary = GuyCreator.import_file(app.profile, file)
			status = made.message
			if made.ok:
				_choose(app, made.id))
	elif id == 87806:
		app.pick_file("Export the layout", PackedStringArray(["*.json ; Area layout"]), true, chosen.name.validate_filename() + ".json", func(file):
			status = GuyCreator.export_layout(app.profile, chosen.id, file).message)

func cancel(app: Node) -> void:
	press(app, 87851 if confirm else 99)

func _scale(app: Node, value: float) -> void:
	var largest: float = setup.layout_info(setup.info().layout).largest
	setup.set("area_advanced", minf(clampf(snappedf(value, 0.05), 0.5, 3.0), largest))
	app.changed()

func adjust(app: Node, direction: int) -> bool:
	if app.kit.focus >= app.kit.buttons.size() or app.kit.buttons[app.kit.focus].id != 87880:
		return false
	_scale(app, setup.info().area_advanced + direction * 0.05)
	return true

func input(app: Node, event: InputEvent) -> bool:
	var info := setup.info()
	if not size_open or setup.layout_info(info.layout).size_choice != 3:
		return false
	if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		if event.pressed and TRACK.grow(10).has_point(app.kit.mouse):
			dragging = true
		elif not event.pressed and dragging:
			dragging = false
			return true
		else:
			return false
	elif not (event is InputEventMouseMotion and dragging):
		return false
	_scale(app, 0.5 + clampf((app.kit.mouse.x - TRACK.position.x) / TRACK.size.x, 0.0, 1.0) * 2.5)
	return true

func show_focus(app: Node) -> void:
	if rows.has(app.kit.focus):
		offset = clampf(offset, rows[app.kit.focus] + HEIGHT - 628, rows[app.kit.focus])
		offset = clampf(offset, 0, most)

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step, 0, most)
