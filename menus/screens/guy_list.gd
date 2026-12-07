## The Guy List (Frontend.cpp, guyListScreen): which Guys the pickers show, and in what order.
extends RefCounted

const AREA := Rect2(44, 174, 1192, 598)

var windowed := true
var backdrop := true
var offset := 0.0
var most := 0.0
var rows := {}      # button index -> the y of its row

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Guy List", 44, 40, 24)
	kit.button(99, "Close", Rect2(1172, 32, 64, 44), true, false, 14)
	kit.line(Vector2(44, 106), Vector2(1236, 106), kit.DIVIDER)
	kit.paragraph("Choose which Guys appear in Match Prep and the pickers, and put them in the order you like. Hidden Guys can include built-in, custom and modded Guys. The order of every Guy list is chosen in Settings, Game, Guy list order.", 44, 118, 1000, 14, kit.MUTED, 1.45)
	kit.button(4301, "Reset List", Rect2(1130, 118, 106, 44), true, false, 14)
	kit.clip(AREA)
	var all := GuyExtras.guy_list(app.profile, true)
	most = maxf(0.0, all.size() * 64 - AREA.size.y + 8)
	offset = clampf(offset, 0, most)
	rows = {}
	for i in all.size():
		var id: int = all[i]
		var y := 178.0 + i * 64 - offset
		var seen: bool = y + 58 >= AREA.position.y and y <= AREA.end.y
		# Rows out of view keep their buttons, so the keyboard can walk the whole list.
		for k in 3:
			rows[kit.buttons.size() + k] = 178.0 + i * 64
		if seen:
			kit.rounded(Rect2(44, y, 1180, 58), 5, kit.DIVIDER)
			kit.rounded(Rect2(45, y + 1, 1178, 56), 4, kit.PANEL)
			kit.portrait(id, Rect2(54, y + 10, 26, 36))
			kit.text(kit.label(id), 92, y + 17, 16)
		# The Show switch is its tick box and word; the button around them is not drawn.
		kit.button(4000 + id, "", Rect2(1030, y + 8, 80, 42), true, false, 0)
		if seen:
			if kit.keyboard_focus and kit.focus == kit.buttons.size() - 1:
				kit.rounded(Rect2(1028, y + 6, 84, 46), 0, Color8(150, 156, 162, 120), false)
			kit.rounded(Rect2(1036, y + 16, 24, 24), 3, Color8(0, 124, 157), false)
			if not GuyExtras.guy_hidden(app.profile, id):
				kit.line(Vector2(1041, y + 29), Vector2(1046, y + 34), kit.WHITE, 3.0, false)
				kit.line(Vector2(1046, y + 34), Vector2(1055, y + 22), kit.WHITE, 3.0, false)
			kit.text("Show", 1066, y + 20, 16)
		kit.button(4100 + id, "↑", Rect2(1130, y + 8, 38, 42), i > 0, false, 18)
		kit.button(4200 + id, "↓", Rect2(1176, y + 8, 38, 42), i + 1 < all.size(), false, 18)
	kit.clip(null)
	if most > 0:
		var full := AREA.size.y + most
		var thumb := maxf(36.0, (AREA.size.y - 8) * AREA.size.y / full)
		kit.rounded(Rect2(1228, AREA.position.y + 4 + (AREA.size.y - 8 - thumb) * offset / most, 6, thumb), 3, kit.ACCENT)

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
		return
	if id == 4301:
		GuyExtras.reset_guy_list(app.profile)
		offset = 0
	elif id >= 4200 and id < 4300:
		GuyExtras.move_guy(app.profile, id - 4200, 1)
	elif id >= 4100 and id < 4200:
		GuyExtras.move_guy(app.profile, id - 4100, -1)
	elif id >= 4000 and id < 4100:
		GuyExtras.toggle_hidden(app.profile, id - 4000)
	else:
		return
	app.changed()

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step, 0, most)

func show_focus(app: Node) -> void:
	var focus: int = app.kit.focus
	if rows.has(focus):
		offset = clampf(offset, rows[focus] + 62 - AREA.end.y, rows[focus] - AREA.position.y - 4)
		offset = clampf(offset, 0, most)
