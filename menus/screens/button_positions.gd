## Battle Button Positions (BattleButtons.cpp): where Pause and Reset sit on the window, by percent.
extends RefCounted

const PRESETS := [[Vector2(0, 0), "Top left"], [Vector2(100, 0), "Top right"], [Vector2(0, 50), "Middle left"], [Vector2(100, 50), "Middle right"], [Vector2(0, 100), "Bottom left"], [Vector2(100, 100), "Bottom right"]]

var windowed := true
var backdrop := true
var dragging := ""        # "pause" or "reset" while its picture is dragged
var box := Rect2()
var small := Vector2.ZERO

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var at: Dictionary = app.profile.get_buttons()
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Battle Button Positions", 44, 40, 24)
	kit.button(52000, "Done", Rect2(1156, 32, 80, 44), true, false, 14)
	kit.paragraph("Choose a preset or enter coordinates. X and Y run from 0% to 100% of the window, keeping the whole button on screen. Changes apply immediately and are saved when autosave is on.", 44, 96, 1150, 13, kit.MUTED)
	# a picture of the window
	var window: Rect2 = kit.window_rect()
	var width := 360.0
	var height := width * window.size.y / window.size.x
	box = Rect2(44, 150, width, height)
	kit.rounded(box, 6, kit.BORDER)
	kit.rounded(box.grow(-2), 4, kit.PANEL)
	kit.text("Screen preview", box.position.x + 8, box.position.y + 6, 11, kit.MUTED)
	small = Vector2(width * 95 / window.size.x + 18, width * 47 / window.size.x + 10)
	for entry in [["pause", "Pause", 52030], ["reset", "Reset", 52031]]:
		var p: Vector2 = at[entry[0]]
		var room := (box.size - small - Vector2(16, 16)).max(Vector2.ZERO)
		var r := Rect2(box.position + Vector2(8, 8) + room * p / 100.0, small)
		kit.rounded(r, 3, kit.BORDER)
		kit.rounded(r.grow(-1), 2, kit.WHITE)
		kit.text(entry[1], r.get_center().x, r.get_center().y - 6, 10, kit.INK, 0.5)
		kit.button(entry[2], "", r, true, false, 0)
	var y := box.end.y + 30
	for entry in [["pause", "Pause", 52001, 52010, 52011, 52020], ["reset", "Reset", 52101, 52012, 52013, 52021]]:
		var p: Vector2 = at[entry[0]]
		kit.text(entry[1], 44, y, 18)
		y += 32
		var named := "Custom"
		for preset in PRESETS:
			if preset[0] == p:
				named = preset[1]
		kit.button(entry[2], named, Rect2(44, y, 240, 40), true, false, 13)
		kit.button(entry[3], "X: %d%%" % roundi(p.x), Rect2(296, y, 120, 40), true, false, 13)
		kit.button(entry[4], "Y: %d%%" % roundi(p.y), Rect2(424, y, 120, 40), true, false, 13)
		kit.button(entry[5], "Default", Rect2(556, y, 110, 40), true, false, 13)
		y += 64
	kit.text("Reset is shown with the Old battle UI.", 44, y, 13, kit.MUTED)

func _place(app: Node, which: String, p: Vector2) -> void:
	app.profile.set_button(which, p)
	app.changed()

func press(app: Node, id: int) -> void:
	var at: Dictionary = app.profile.get_buttons()
	if id == 99 or id == 52000:
		app.back()
	elif id == 52001 or id == 52101:
		var which := "pause" if id == 52001 else "reset"
		app.choose(which.capitalize() + " position", PRESETS.map(func(p): return p[1]), -1, func(i): _place(app, which, PRESETS[i][0]))
	elif id >= 52010 and id < 52014:
		var which := "pause" if id < 52012 else "reset"
		var across: bool = id % 2 == 0
		var p: Vector2 = at[which]
		app.ask_number("%s %s (%%)" % [which.capitalize(), "X" if across else "Y"], p.x if across else p.y, 0, 100, func(v):
			_place(app, which, Vector2(v, p.y) if across else Vector2(p.x, v)))
	elif id == 52020:
		_place(app, "pause", Vector2(100, 0))
	elif id == 52021:
		_place(app, "reset", Vector2(100, 100))

## Dragging a button inside the picture sets its percentages of the free space.
func input(app: Node, event: InputEvent) -> bool:
	if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		if event.pressed:
			var b = app.kit.button_at(app.kit.mouse)
			if b != null and b.id in [52030, 52031]:
				dragging = "pause" if b.id == 52030 else "reset"
				_drag(app)
				return true
		elif not dragging.is_empty():
			dragging = ""
			return true
	elif event is InputEventMouseMotion and not dragging.is_empty():
		_drag(app)
		return true
	return false

func _drag(app: Node) -> void:
	var room := (box.size - small - Vector2(16, 16)).max(Vector2.ONE)
	var p: Vector2 = ((app.kit.mouse - box.position - Vector2(8, 8) - small / 2) / room).clamp(Vector2.ZERO, Vector2.ONE) * 100
	_place(app, dragging, p.round())
