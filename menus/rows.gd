## The tabbed screen of rows the C++ game uses for Match Preparation and Settings (SimSettings.cpp, SettingsScreen.cpp):
## sections on the left, one option per row in the middle, an explanation of the focused row on the right.
## A row: {kind: "section" | "note" | "option" | "action" | "layout", id, label, value, desc, enabled, flip}.
extends RefCounted

const TOP := 128.0
const BOTTOM := 772.0
var offset := 0.0
var most := 0.0
var spots := {}        # button index -> [top without scrolling, height]
var focused_row := {}  # the row the pointer or the keyboard is on

## tabs: [[id, label]]; current: the open tab's id; options: {start_id, start_enabled, preview: Callable(row) -> y, hints}
func draw(app: Node, title: String, close_label: String, tabs: Array, current: int, rows: Array, tab_text: String, options := {}) -> void:
	var kit: RefCounted = app.kit
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text(title, 44, 40, 24)
	kit.button(99, close_label, Rect2(1172, 32, 64, 44), true, false, 14)
	kit.line(Vector2(44, 106), Vector2(1236, 106), kit.DIVIDER)
	spots = {}
	var area := Rect2(306, TOP, 574, BOTTOM - TOP)
	kit.clip(area)
	var y := TOP + 4 - offset
	var selected := {}
	for n in rows.size():
		var r: Dictionary = rows[n]
		var seen: bool = y < BOTTOM and y + 132 > TOP
		match r.kind:
			"section":
				y += 8.0 if n > 0 else 0.0
				kit.text(r.label, 314, y + 6, 18)
				kit.line(Vector2(312, y + 34), Vector2(868, y + 34), kit.DIVIDER)
				y += 42
			"note":
				var end: float = kit.paragraph(r.label, 326, y + 8, 528, 13, kit.MUTED, 1.45, false)
				var height := end - y + 8
				kit.rounded(Rect2(312, y, 556, height), 0, Color(kit.themed(kit.DIVIDER), 0.45), false)
				kit.rounded(Rect2(312, y, 4, height), 0, Color8(150, 172, 186), false)
				kit.paragraph(r.label, 326, y + 8, 528, 13, kit.MUTED, 1.45, seen)
				y += height + 8
			_:
				var box := Rect2(312, y, 556, 46)
				var height := 52.0
				if r.has("bar"):
					box = Rect2(312, y, 556, 62)
					height = 68.0
				if r.kind == "action":
					box = Rect2(328, y + 3, minf(320.0, kit.measure(r.label, 14).x + 44), 40)
				elif r.kind == "layout":
					box = Rect2(312, y, 556, 124)
					height = 132.0
				var enabled: bool = r.get("enabled", true)
				var index: int = kit.buttons.size()
				var on: bool = enabled and (kit.hovered(box) or (kit.keyboard_focus and index == kit.focus))
				if on:
					selected = r
				spots[index] = [y + offset, height]
				if r.kind == "action":
					kit.button(r.id, r.label, box, enabled, false, 14)
				elif r.kind == "layout":
					kit.button(r.id, "", box, true, r.get("picked", false), 12)
					if seen:
						_layout_row(app, r, box, kit.hovered(box) or r.get("picked", false))
				else:
					kit.button(r.id, "", box, enabled, false, 14)
					var color: Color = kit.INK if enabled else Color8(136, 136, 136)
					var flip: bool = r.get("flip", false)
					var edge := 852.0 if flip else 832.0
					var value: String = str(r.get("value", ""))
					var value_size := 16
					while value_size > 11 and kit.measure(value, value_size).x > 320:
						value_size -= 1
					var room: float = 556 - 16 - (kit.measure(value, value_size).x + 28 + (0.0 if flip else 20.0)) - 16
					var size := 16
					while size > 13 and kit.measure(r.label, size).x > room:
						size -= 1
					var label: String = r.label
					if kit.measure(label, size).x > room:
						while label.length() > 4 and kit.measure(label + "…", size).x > room:
							label = label.left(-1)
						label += "…"
					kit.text(label, 328, y + (14 if size == 16 else 15), size, color)
					kit.text(value, edge, y + 14, value_size, kit.MUTED if enabled else color, 1.0)
					if r.has("bar"):
						var track := Rect2(328, y + 46, 504, 6)
						var at: float = clampf(r.bar.at, 0.0, 1.0)
						kit.rounded(track, 3, kit.DIVIDER)
						kit.rounded(Rect2(track.position, Vector2(track.size.x * at, track.size.y)), 3, color)
						kit.rounded(Rect2(track.position.x + track.size.x * at - 7, track.position.y - 6, 14, 18), 4, color)
						if enabled and seen:
							app.bar(Rect2(318, y + 34, 524, 26), track, r.bar.apply)
					if not flip:
						kit.line(Vector2(846, y + 18), Vector2(851, y + 23), kit.MUTED, 2)
						kit.line(Vector2(851, y + 23), Vector2(846, y + 28), kit.MUTED, 2)
				y += height
	kit.clip(null)
	var content := y + offset - TOP
	most = maxf(0.0, content - (BOTTOM - TOP) + 16)
	offset = clampf(offset, 0, most)
	if most > 0:
		var track := BOTTOM - TOP - 16
		var thumb := maxf(36.0, track * (BOTTOM - TOP) / content)
		kit.rounded(Rect2(880, TOP + 8 + (track - thumb) * offset / most, 6, thumb), 3, kit.ACCENT)
	focused_row = selected
	# the explanation
	kit.rounded(Rect2(892, 128, 344, 572), 6, kit.DIVIDER)
	kit.rounded(Rect2(894, 130, 340, 568), 5, kit.PANEL)
	var py := 146.0
	if options.has("preview"):
		py = options.preview.call(selected)
	var head := ""
	for t in tabs:
		if t[0] == current:
			head = t[1]
	var body := tab_text
	if not selected.is_empty():
		head = selected.label
		if not str(selected.get("desc", "")).is_empty():
			body = selected.desc
	py = kit.paragraph(head, 912, py, 300, 18, kit.INK, 1.25) + 10
	kit.paragraph(body, 912, py, 300, 13, kit.MUTED, 1.45)
	var ty := 128.0
	for t in tabs:
		kit.button(t[0], t[1], Rect2(44, ty, 244, 44), true, t[0] == current, 14)
		ty += 52
	if options.has("start_id"):
		kit.button(options.start_id, "Start", Rect2(44, ty + 24, 244, 60), options.get("start_enabled", true), false, 20)
	var kx := 892.0
	var ky := 716.0
	var column := 0
	for hint in options.get("hints", [["Enter", "Select"], ["Q E", "Section"], ["Esc", "Back"]]):
		var width: float = kit.measure(hint[0], 12).x + 18
		kit.rounded(Rect2(kx, ky, width, 26), 3, kit.BORDER)
		kit.rounded(Rect2(kx + 2, ky + 2, width - 4, 22), 2, kit.WHITE)
		kit.text(hint[0], kx + width / 2, ky + 6, 12, kit.INK, 0.5)
		kit.text(hint[1], kx + width + 8, ky + 5, 13, kit.MUTED)
		column += 1
		if column % 2:
			kx = 1070
		else:
			kx = 892
			ky += 34

func _layout_row(app: Node, r: Dictionary, box: Rect2, lit: bool) -> void:
	var kit: RefCounted = app.kit
	var l: Dictionary = r.layout
	draw_layout(kit, l, Rect2(box.position.x + 8, box.position.y + 8, 170, box.size.y - 16))
	var selected_text: Color = kit.theme_colors.get("selectedText", kit.WHITE)
	var name_color: Color = selected_text if lit else kit.INK
	var fact: Color = selected_text if lit else kit.MUTED
	var x := box.position.x + 192
	kit.text(l.name, x, box.position.y + 10, 19, name_color)
	kit.text("%d %s" % [l.capacity, "player" if l.capacity == 1 else "players"], x, box.position.y + 38, 14, fact)
	kit.text("%d x %d tiles" % [l.width, l.height], x, box.position.y + 58, 13, fact)
	kit.text("Yours" if l.own else "Built in", x, box.position.y + 78, 13, fact)
	if l.issues:
		kit.text("Needs fixing", x, box.position.y + 98, 13, Color8(160, 30, 30))
	elif not l.classic and l.capacity < r.get("guys", 1):
		kit.text("Too small for %d" % r.guys, x, box.position.y + 98, 13, Color8(160, 30, 30))

## A layout's tiles, fitted into the box.
static func draw_layout(kit: RefCounted, l: Dictionary, box: Rect2, markers := false) -> void:
	var tiles: PackedColorArray = l.tiles
	if l.width <= 0 or tiles.size() != l.width * l.height:
		return
	var cell := minf(box.size.x / l.width, box.size.y / l.height)
	var size := Vector2(l.width, l.height) * cell
	var at := box.position + (box.size - size) / 2
	kit.rounded(Rect2(at - Vector2(2, 2), size + Vector2(4, 4)), 0, Color8(34, 34, 34), false)
	kit.rounded(Rect2(at, size), 0, Color8(222, 238, 247), false)
	for y in l.height:
		for x in l.width:
			var c: Color = tiles[y * l.width + x]
			var tile := Rect2(at + Vector2(x, y) * cell, Vector2(cell, cell))
			if c.a > 0:
				kit.fill(tile, c)
				# a solid tile is lit along its bottom edge
				if c.a >= 1.0 and cell >= 10:
					kit.fill(Rect2(tile.position.x, tile.end.y - 1, tile.size.x, 1), Color8(120, 129, 142))
			if cell >= 14:
				outline(kit, tile, Color8(0, 0, 0, 26))
	if not markers:
		return
	var colors := [Color8(36, 89, 166), Color8(166, 49, 49), Color8(39, 131, 72), Color8(139, 65, 173)]
	for i in l.spawns.size():
		var s: Dictionary = l.spawns[i]
		var m := Rect2(at + (Vector2(s.x, s.y) + Vector2(0.12, 0.12)) * cell, Vector2(cell, cell) * 0.76)
		kit.fill(m.grow(1), Color.WHITE)
		kit.fill(m, colors[clampi(s.team, 0, 3)])
		if cell >= 18:
			kit.text(str(i + 1), m.get_center().x, m.get_center().y - cell * 0.2, int(maxf(9.0, cell * 0.5)), Color.WHITE, 0.5)
	for h in l.hench_spawns:
		var m := Rect2(at + (Vector2(h) + Vector2(0.2, 0.2)) * cell, Vector2(cell, cell) * 0.6)
		kit.fill(m.grow(1), Color.WHITE)
		kit.fill(m, Color8(128, 24, 24))
		if cell >= 18:
			kit.text("H", m.get_center().x, m.get_center().y - cell * 0.2, int(maxf(9.0, cell * 0.45)), Color.WHITE, 0.5)

## A rectangle's edge, one unit wide.
static func outline(kit: RefCounted, r: Rect2, color: Color) -> void:
	kit.fill(Rect2(r.position.x, r.position.y, r.size.x, 1), color)
	kit.fill(Rect2(r.position.x, r.end.y - 1, r.size.x, 1), color)
	kit.fill(Rect2(r.position.x, r.position.y + 1, 1, r.size.y - 2), color)
	kit.fill(Rect2(r.end.x - 1, r.position.y + 1, 1, r.size.y - 2), color)

func show_focus(app: Node) -> void:
	if spots.has(app.kit.focus):
		var y: float = spots[app.kit.focus][0] - TOP
		offset = clampf(offset, y + spots[app.kit.focus][1] - (BOTTOM - TOP), y - 4)
		offset = clampf(offset, 0, most)

func wheel(step: int) -> void:
	offset = clampf(offset + step, 0, most)
