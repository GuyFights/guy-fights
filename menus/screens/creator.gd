## The layout creator (LayoutCreator.cpp): paint walls, place zones and spawn markers, resize, undo and redo, mirror,
## test, save. The mouse paints directly; the keyboard and a controller move a cursor over the grid.
extends RefCounted

const Rows := preload("res://menus/rows.gd")
const CANVAS := Rect2(40, 96, 790, 552)
const AREA_ID := 88500
const TOOLS := ["Wall", "Erase wall", "Zone", "Erase zone", "Spawn", "Remove spawn", "Henchman", "No Henchman"]
const ZONES := ["Water", "Lava", "Mud", "Ice", "Poison", "Healing", "Boost", "Wind", "Shield"]
const TEAMS := ["Blue", "Red", "Green", "Purple"]
const GOOD := Color8(30, 120, 60)
const BAD := Color8(176, 32, 32)

var creator: GuyCreator
var from := "fight"
var setup: GuyFightSetup
var tool := 0
var zone := 1
var spawn_team := 0
var spawn_slot := 0
var cursor := Vector2i.ZERO
var painting := false
var erasing := false
var confirm := ""        # "", "leave" or "delete"
var status := ""
var return_id := ""      # the layout the list picks when the creator closes
var info := {}

func enter(_app: Node, data: Dictionary) -> void:
	creator = data.creator
	from = data.from
	setup = data.get("setup")
	info = creator.info()
	cursor = Vector2i(info.width / 2, info.height / 2)

## The size of a tile on the canvas, and where the first one starts.
func cell() -> float:
	return minf(CANVAS.size.x / info.width, CANVAS.size.y / info.height)

func grid() -> Rect2:
	var size := Vector2(info.width, info.height) * cell()
	return Rect2(CANVAS.position + (CANVAS.size - size) / 2, size)

## The tile under a point, or (-1, -1) outside the grid.
func tile_at(at: Vector2) -> Vector2i:
	var area := grid()
	if not area.has_point(at):
		return Vector2i(-1, -1)
	var t := Vector2i((at - area.position) / cell())
	return t if t.x < info.width and t.y < info.height else Vector2i(-1, -1)

func _on_canvas(app: Node) -> bool:
	var kit: RefCounted = app.kit
	return kit.focus >= 0 and kit.focus < kit.buttons.size() and kit.buttons[kit.focus].id == AREA_ID

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	info = creator.info()
	cursor = cursor.clamp(Vector2i.ZERO, Vector2i(info.width - 1, info.height - 1))
	var problems: PackedStringArray = info.problems
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Layout creator", 44, 30, 30)
	kit.text(info.name if not info.name.is_empty() else "(no name)", 330, 38, 20, kit.MUTED)
	kit.text("Unsaved changes" if info.dirty else "Saved", 1236, 40, 15, BAD if info.dirty else GOOD, 1.0)
	kit.line(Vector2(44, 84), Vector2(1236, 84), kit.DIVIDER)
	# the canvas
	Rows.draw_layout(kit, info, CANVAS, true)
	var area := grid()
	var size := cell()
	kit.button(AREA_ID, "", area, true, false, 0)
	if kit.keyboard_focus and kit.focus == kit.buttons.size() - 1:
		for i in 3:
			Rows.outline(kit, Rect2(area.position + Vector2(cursor) * size, Vector2(size, size)).grow(i), Color8(255, 226, 66))
	else:
		var under := tile_at(kit.mouse)
		if under.x >= 0:
			Rows.outline(kit, Rect2(area.position + Vector2(under) * size, Vector2(size, size)), Color8(255, 255, 255, 200))
	# the tools
	kit.text("Tool", 850, 96, 18)
	for i in 8:
		kit.button(88510 + i, TOOLS[i], Rect2(850 + (i % 4) * 100, 122 + (i / 4) * 46, 96, 40), true, tool == i, 12)
	kit.text("Zone type (for the Zone tool)", 850, 222, 15, kit.MUTED)
	for i in ZONES.size():
		var r := Rect2(850 + (i % 3) * 134, 246 + (i / 3) * 40, 128, 34)
		kit.button(88520 + 1 + i, ZONES[i], r, true, zone == i + 1 and tool == 2, 12)
		kit.fill(Rect2(r.position.x + 4, r.position.y + 4, 8, r.size.y - 8), info.zone_colors[i])
	kit.text("Spawn marker: team group and slot", 850, 372, 15, kit.MUTED)
	for i in 4:
		kit.button(88540 + i, TEAMS[i], Rect2(850 + i * 101, 394, 95, 34), true, spawn_team == i, 12)
		kit.button(88550 + i, "Slot %d" % (i + 1), Rect2(850 + i * 101, 432, 95, 34), true, spawn_slot == i, 12)
	kit.paragraph("Markers of one team group start on the same side. The slot orders the markers in a group. Henchman markers (dark red) are optional: in the Henchmen mode a Henchman walks in from the side of the area nearer the marker, at the marker's height.", 850, 466, 390, 12, kit.MUTED, 1.2)
	kit.text("Width %d" % info.width, 850, 534, 16)
	kit.button(88566, "-", Rect2(1010, 526, 44, 36), info.width > info.min_side, false, 16)
	kit.button(88567, "+", Rect2(1060, 526, 44, 36), info.width < info.max_side, false, 16)
	kit.text("Height %d" % info.height, 850, 574, 16)
	kit.button(88568, "-", Rect2(1010, 566, 44, 36), info.height > info.min_side, false, 16)
	kit.button(88569, "+", Rect2(1060, 566, 44, 36), info.height < info.max_side, false, 16)
	kit.text("Wind %d deg" % info.wind, 850, 614, 16)
	kit.button(88570, "Turn wind", Rect2(1010, 606, 150, 36), true, false, 13)
	# the problems
	if problems.is_empty():
		kit.text("No problems. This layout can be played.", 850, 650, 14, GOOD)
	else:
		kit.text("%d %s:" % [problems.size(), "problem" if problems.size() == 1 else "problems"], 850, 650, 14, BAD)
		kit.paragraph("\n".join(problems.slice(0, 3)), 850, 672, 392, 11, BAD, 1.2)
	# under the canvas
	kit.button(88560, "Undo", Rect2(40, 660, 110, 40), info.can_undo, false, 14)
	kit.button(88561, "Redo", Rect2(156, 660, 110, 40), info.can_redo, false, 14)
	kit.button(88562, "Clear", Rect2(272, 660, 110, 40), true, false, 14)
	kit.button(88563, "Mirror H", Rect2(388, 660, 130, 40), true, false, 14)
	kit.button(88564, "Mirror V", Rect2(524, 660, 130, 40), true, false, 14)
	kit.text("Mirror copies the left half to the right (H) or the top half to the bottom (V).", 40, 704, 12, kit.MUTED)
	kit.button(88571, "Test", Rect2(40, 722, 110, 40), problems.is_empty(), false, 14)
	kit.button(88572, "Save", Rect2(156, 722, 110, 40), true, false, 14)
	kit.button(88573, "Rename", Rect2(272, 722, 110, 40), true, false, 14)
	kit.button(88574, "Duplicate", Rect2(388, 722, 130, 40), true, false, 14)
	kit.button(88575, "Delete", Rect2(524, 722, 110, 40), not str(info.id).is_empty(), false, 14)
	kit.button(88576, "Export", Rect2(640, 722, 110, 40), true, false, 14)
	kit.button(88578, "Close", Rect2(756, 722, 74, 40), true, false, 14)
	if not status.is_empty():
		kit.text(status, 850, 742, 13, BAD if "Could not" in status else GOOD)
	if confirm == "leave":
		app.modal("Unsaved changes")
		kit.paragraph("This layout has changes that are not saved.", 434, 296, 412, 16, kit.INK, 1.4)
		kit.button(88580, "Save and close", Rect2(434, 430, 412, 48), true, false, 15)
		kit.button(88581, "Discard changes", Rect2(434, 486, 200, 48), true, false, 15)
		kit.button(88582, "Keep editing", Rect2(646, 486, 200, 48), true, false, 15)
	elif confirm == "delete":
		app.modal("Delete this layout?")
		kit.paragraph("\"%s\" will be removed from your layouts folder. This cannot be undone." % info.name, 434, 296, 412, 16, kit.INK, 1.4)
		kit.button(88583, "Delete", Rect2(434, 516, 200, 48), true, false, 15)
		kit.button(88584, "Keep it", Rect2(646, 516, 200, 48), true, false, 15)

# ---- Actions ---------------------------------------------------------------------------------------------------------
func _save() -> bool:
	var made: Dictionary = creator.save()
	status = made.message
	if made.ok:
		return_id = made.id
	return made.ok

## Back to where the creator was opened, with the layout it made or changed chosen.
func _leave(app: Node) -> void:
	confirm = ""
	var below: RefCounted = app.stack.back()[1] if not app.stack.is_empty() else null
	if from == "fight" and setup != null:
		if not return_id.is_empty():
			setup.set("layout", return_id)
			app.changed()
		if below != null and "want_focus" in below:
			below.want_focus = 87801
	elif from == "simulation" and not return_id.is_empty():
		app.profile.set_match("area", return_id)
		app.changed()
	app.back()

func _ask(app: Node, what: String, focus: int) -> void:
	confirm = what
	app.kit.buttons = []
	app.kit.focus = focus

func _answered(app: Node) -> void:
	confirm = ""
	app.kit.buttons = []
	app.kit.focus = 0

func press(app: Node, id: int) -> void:
	if confirm == "leave":
		if id == 88580:
			if _save():
				_leave(app)
			else:
				_answered(app)
		elif id == 88581:
			_leave(app)
		elif id == 88582 or id == 99:
			_answered(app)
		return
	if confirm == "delete":
		if id == 88583:
			creator.remove()
			return_id = "classic"
			if from == "fight" and not app.stack.is_empty() and "status" in app.stack.back()[1]:
				app.stack.back()[1].status = "Layout deleted."
			_leave(app)
		else:
			_answered(app)
		return
	if id == 99 or id == 88578:
		if info.dirty:
			_ask(app, "leave", 0)
		else:
			_leave(app)
		return
	status = ""
	if id >= 88510 and id < 88518:
		tool = id - 88510
	elif id > 88520 and id <= 88529:
		zone = id - 88520
		tool = 2
	elif id >= 88540 and id < 88544:
		spawn_team = id - 88540
		tool = 4
	elif id >= 88550 and id < 88554:
		spawn_slot = id - 88550
		tool = 4
	else:
		match id:
			88560: creator.undo()
			88561: creator.redo()
			88562: creator.clear_tiles()
			88563: creator.mirror(true)
			88564: creator.mirror(false)
			88566: creator.resize(info.width - 1, info.height)
			88567: creator.resize(info.width + 1, info.height)
			88568: creator.resize(info.width, info.height - 1)
			88569: creator.resize(info.width, info.height + 1)
			88570: creator.turn_wind()
			88571:
				if info.valid:
					status = app.start_test(creator)
			88572: _save()
			88573: app.ask_text("Layout name", info.name, "Type a name for the layout.", func(v):
				if not v.strip_edges().is_empty():
					creator.rename(v))
			88574:
				var made: Dictionary = creator.duplicate()
				status = made.message
				if made.ok:
					return_id = made.id
			88575:
				if not str(info.id).is_empty():
					_ask(app, "delete", 1)
			88576: app.pick_file("Export the layout", PackedStringArray(["*.json ; Area layout"]), true, str(info.name).validate_filename() + ".json", func(file):
				status = creator.export_to(file).message)
	info = creator.info()

func cancel(app: Node) -> void:
	if confirm == "delete":
		press(app, 88584)
	else:
		press(app, 99)

# ---- Painting and the cursor -----------------------------------------------------------------------------------------
func _paint(at: Vector2i, other: bool) -> void:
	var with := tool
	if other:
		# The other button erases what the tool places.
		with = [1, 1, 3, 3, 5, 5, 7, 7][tool]
	creator.paint(at.x, at.y, with, zone, spawn_team, spawn_slot)

func _place(other := false) -> void:
	creator.begin_stroke()
	_paint(cursor, other)
	creator.end_stroke()
	info = creator.info()

func _move(app: Node, by: Vector2i) -> bool:
	var to := cursor + by
	if to.x < 0 or to.y < 0 or to.x >= info.width or to.y >= info.height:
		return false
	cursor = to
	app.kit.keyboard_focus = true
	return true

func input(app: Node, event: InputEvent) -> bool:
	if not confirm.is_empty():
		return false
	if event is InputEventMouseButton and event.button_index in [MOUSE_BUTTON_LEFT, MOUSE_BUTTON_RIGHT]:
		if event.pressed:
			var t := tile_at(app.kit.mouse)
			if t.x < 0:
				return false
			painting = true
			erasing = event.button_index == MOUSE_BUTTON_RIGHT
			cursor = t
			app.kit.keyboard_focus = false
			creator.begin_stroke()
			_paint(t, erasing)
			info = creator.info()
			return true
		if painting:
			painting = false
			creator.end_stroke()
			return true
		return false
	if event is InputEventMouseMotion and painting:
		var t := tile_at(app.kit.mouse)
		if t.x >= 0 and t != cursor:
			# Fill the tiles between the last one and this one so a fast drag leaves no gaps.
			var steps := maxi(absi(t.x - cursor.x), absi(t.y - cursor.y))
			for i in range(1, steps + 1):
				_paint(cursor + Vector2i(roundi(float(t.x - cursor.x) * i / steps), roundi(float(t.y - cursor.y) * i / steps)), erasing)
			cursor = t
			info = creator.info()
		return true
	if event is InputEventKey and event.pressed:
		var code: int = event.physical_keycode
		if event.ctrl_pressed and code in [KEY_Z, KEY_Y]:
			if not event.echo:
				if code == KEY_Y or event.shift_pressed:
					creator.redo()
				else:
					creator.undo()
				info = creator.info()
			return true
		if not _on_canvas(app):
			return false
		match code:
			KEY_LEFT: return _move(app, Vector2i.LEFT)
			KEY_RIGHT: return _move(app, Vector2i.RIGHT)
			KEY_UP: return _move(app, Vector2i.UP)
			KEY_DOWN: return _move(app, Vector2i.DOWN)
			KEY_ENTER, KEY_KP_ENTER, KEY_SPACE:
				if not event.echo:
					_place()
				return true
			KEY_DELETE, KEY_BACKSPACE:
				if not event.echo:
					_place(true)
				return true
			KEY_Q, KEY_E:
				if not event.echo:
					tool = (tool + (5 if code == KEY_Q else 1)) % 6
				return true
		return false
	if event is InputEventJoypadButton and event.pressed and _on_canvas(app):
		match event.button_index:
			JOY_BUTTON_DPAD_LEFT: return _move(app, Vector2i.LEFT)
			JOY_BUTTON_DPAD_RIGHT: return _move(app, Vector2i.RIGHT)
			JOY_BUTTON_DPAD_UP: return _move(app, Vector2i.UP)
			JOY_BUTTON_DPAD_DOWN: return _move(app, Vector2i.DOWN)
			JOY_BUTTON_A:
				_place()
				return true
			JOY_BUTTON_X:
				tool = (tool + 1) % 6
				return true
			JOY_BUTTON_Y:
				creator.undo()
				info = creator.info()
				return true
	return false
