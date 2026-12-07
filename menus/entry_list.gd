## The list on the left of Stats and the Changelog (AchievementsScreen.cpp, drawEntryList).
## A row: {header} or {id, label, sub?, mark?: 1 done, 2 not yet, 3 locked}.
extends RefCounted

const BOX := Rect2(44, 122, 340, 646)

var offset := 0.0
var most := 0.0
var spots := {}      # button index -> [top, height]

func draw(app: Node, rows: Array, selected: int) -> void:
	var kit: RefCounted = app.kit
	var total := 0.0
	for r in rows:
		total += 42.0 if r.has("header") else (60.0 if r.has("sub") else 48.0)
	most = maxf(0.0, total - BOX.size.y + 8)
	offset = clampf(offset, 0, most)
	kit.clip(BOX)
	spots = {}
	var y := BOX.position.y - offset
	var white: Color = kit.theme_colors.get("selectedText", kit.WHITE)
	for r in rows:
		if r.has("header"):
			kit.text(r.header, BOX.position.x + 4, y + 6, 18)
			kit.line(Vector2(BOX.position.x, y + 32), Vector2(BOX.end.x - 14, y + 32), kit.DIVIDER)
			y += 42
			continue
		var height := 56.0 if r.has("sub") else 44.0
		var rect := Rect2(BOX.position.x, y + 1, BOX.size.x - 14, height)
		var index: int = kit.buttons.size()
		spots[index] = [y + offset, height]
		var on: bool = r.id == selected or kit.hovered(rect) or (kit.keyboard_focus and index == kit.focus)
		kit.button(r.id, "", rect, true, r.id == selected or kit.hovered(rect), 13)
		var mark: int = r.get("mark", 0)
		if mark != 0:
			var dot := Rect2(rect.position.x + 12, rect.position.y + rect.size.y / 2 - 7, 14, 14)
			kit.rounded(dot, 7, white if on else Color8(5, 120, 153), false)
			if mark == 2:
				kit.rounded(dot.grow(-3), 4, Color8(5, 120, 153) if on else Color8(237, 247, 253), false)
		var x := rect.position.x + (38.0 if mark != 0 else 14.0)
		var room := rect.size.x - (x - rect.position.x) - 10
		var size := 16
		while size > 12 and kit.measure(r.label, size).x > room:
			size -= 1
		kit.text(r.label, x, rect.position.y + (8.0 if r.has("sub") else 13.0), size, white if on else kit.INK)
		if r.has("sub"):
			var small := 12
			while small > 10 and kit.measure(r.sub, small).x > room:
				small -= 1
			kit.text(r.sub, x, rect.position.y + 32, small, Color8(232, 244, 250) if on else kit.MUTED)
		y += height + 4
	kit.clip(null)
	if most > 0:
		var thumb := maxf(36.0, (BOX.size.y - 8) * BOX.size.y / total)
		kit.rounded(Rect2(BOX.end.x - 8, BOX.position.y + 4 + (BOX.size.y - 8 - thumb) * offset / most, 6, thumb), 3, kit.ACCENT)

func show_focus(app: Node) -> void:
	if spots.has(app.kit.focus):
		var y: float = spots[app.kit.focus][0] - BOX.position.y
		offset = clampf(offset, y + spots[app.kit.focus][1] - BOX.size.y, y - 42)
		offset = clampf(offset, 0, most)
