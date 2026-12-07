## Challenges (Challenges.cpp, challengeBrowser): the list by measured difficulty on the left, the chosen Challenge's
## card on the right with its tiers, arena and best times, and Play.
extends RefCounted

const Rows := preload("res://menus/rows.gd")
const LIST := Rect2(44, 122, 340, 646)
const BOX := Rect2(410, 220, 826, 478)
const GOOD := Color8(46, 125, 50)
const AMBER := Color8(150, 92, 0)
const RATINGS := [Color8(46, 125, 50), Color8(85, 120, 24), Color8(171, 104, 0), Color8(196, 62, 16), Color8(183, 28, 28)]

var windowed := false
var selected := ""
var filter := 0          # All, Completed, New
var story := false
var offset := 0.0
var most := 0.0
var article := 0.0
var article_most := 0.0
var status := ""
var rows := {}           # button index -> top without scrolling
var all: Array = []
var shown_ids: Array = []

func enter(_app: Node, data: Dictionary) -> void:
	selected = data.get("selected", "")

func _list(app: Node) -> void:
	all = GuyChallenges.list(app.profile)
	shown_ids = []
	for c in all:
		if filter == 0 or (filter == 1) == c.done:
			shown_ids.append(c.id)
	if selected.is_empty():
		selected = all[0].id
	if not selected in shown_ids and not shown_ids.is_empty():
		selected = shown_ids[0]

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	_list(app)
	var tier: int = GuyChallenges.selected_tier(app.profile)
	var d: Dictionary = GuyChallenges.info(app.profile, selected, tier)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Challenges", 44, 40, 24)
	kit.button(99, "Close", Rect2(1172, 32, 64, 44), true, false, 14)
	kit.line(Vector2(44, 106), Vector2(1236, 106), kit.DIVIDER)
	kit.text("%d of %d completed" % [all.filter(func(c): return c.done).size(), all.size()], 1150, 52, 14, kit.MUTED, 1.0)
	for i in 3:
		kit.button(37160 + i, ["All", "Completed", "New"][i], Rect2(250 + i * 118, 34, 110, 40), true, filter == i, 14)
	_draw_list(app)
	var x := BOX.position.x
	kit.text(d.name, x, 120, 30)
	var tag: String = d.rating_name
	var tag_width: float = kit.measure(tag, 14).x + 24
	kit.rounded(Rect2(x + 826 - tag_width, 124, tag_width, 28), 14, RATINGS[clampi(d.rating, 1, 5) - 1], false)
	kit.text(tag, x + 826 - tag_width / 2, 130, 14, kit.WHITE, 0.5)
	if d.done:
		kit.text("Completed", x + 826 - tag_width - 14, 130, 14, GOOD, 1.0)
	for i in 4:
		var t: Dictionary = d.tiers[i]
		kit.button(37170 + i, t.name + (" (cleared)" if t.cleared else ""), Rect2(x + i * 208, 166, 200, 42), true, tier == i, 13 if t.cleared else 15)
	_draw_card(app, d, tier)
	var visible: bool = selected in shown_ids
	kit.button(37100, "%s on %s" % ["Replay" if d.tiers[tier].cleared else "Play", d.tiers[tier].name], Rect2(x, 712, 230, 48), visible, false, 16)
	kit.button(37180, "Short card" if story else "Full description", Rect2(x + 246, 712, 200, 48), true, story, 15)
	kit.button(37150, "Change input", Rect2(x + 462, 712, 180, 48), true, false, 15)
	if not app.challenge_input.is_empty():
		kit.paragraph(app.challenge_input.label, x + 656, 720, 170, 12, kit.MUTED)
	if not status.is_empty():
		kit.paragraph(status, x, 764, 826, 13, Color8(183, 28, 28))

## The list, grouped by difficulty. A lock marks a Challenge whose reward is still locked.
func _draw_list(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.clip(LIST)
	var y := LIST.position.y - offset
	var last := 0
	rows = {}
	var white: Color = kit.theme_colors.get("selectedText", kit.WHITE)
	for i in all.size():
		var c: Dictionary = all[i]
		if not c.id in shown_ids:
			continue
		if c.rating != last:
			kit.text(c.rating_name, LIST.position.x + 4, y + 6, 18)
			kit.line(Vector2(LIST.position.x, y + 32), Vector2(LIST.end.x - 14, y + 32), kit.DIVIDER)
			y += 42
			last = c.rating
		var r := Rect2(LIST.position.x, y + 1, LIST.size.x - 14, 44)
		var index: int = kit.buttons.size()
		var on: bool = c.id == selected or kit.hovered(r) or (kit.keyboard_focus and index == kit.focus)
		rows[index] = y + offset
		kit.button(37000 + i, "", r, true, c.id == selected or kit.hovered(r), 13)
		if c.locked:
			var body: Color = white if on else Color8(191, 120, 0)
			var lx := r.position.x + 12
			var ly := r.position.y + r.size.y / 2 - 8
			for part in [Rect2(lx + 3, ly, 8, 1), Rect2(lx + 3, ly, 1, 9), Rect2(lx + 10, ly, 1, 9)]:
				kit.fill(part, body)
			kit.rounded(Rect2(lx, ly + 7, 14, 11), 2, body, false)
		else:
			var dot := Rect2(r.position.x + 12, r.position.y + r.size.y / 2 - 7, 14, 14)
			kit.rounded(dot, 7, white if on else Color8(5, 120, 153), false)
			if not c.done:
				kit.rounded(dot.grow(-3), 4, Color8(5, 120, 153) if on else Color8(237, 247, 253), false)
		var size := 16
		while size > 12 and kit.measure(c.name, size).x > r.size.x - 48:
			size -= 1
		kit.text(c.name, r.position.x + 38, r.position.y + 13, size, white if on else kit.INK)
		y += 48
	kit.clip(null)
	if shown_ids.is_empty():
		kit.paragraph("No Challenge completed yet." if filter == 1 else "Every Challenge has been completed.", 48, 136, 320, 15, kit.MUTED)
	var total := y + offset - LIST.position.y
	most = maxf(0.0, total - LIST.size.y + 8)
	offset = clampf(offset, 0, most)
	if most > 0:
		var thumb := maxf(36.0, (LIST.size.y - 8) * LIST.size.y / total)
		kit.rounded(Rect2(LIST.end.x - 8, LIST.position.y + 4 + (LIST.size.y - 8 - thumb) * offset / most, 6, thumb), 3, kit.ACCENT)

func _draw_card(app: Node, d: Dictionary, tier: int) -> void:
	var kit: RefCounted = app.kit
	kit.clip(BOX)
	var left := BOX.position.x
	var width := BOX.size.x - 360 - 40
	var top := BOX.position.y + 4 - article
	var y := top
	var heading := func(label: String, at: float) -> float:
		kit.text(label, left, at, 19)
		kit.line(Vector2(left, at + 28), Vector2(left + width, at + 28), kit.DIVIDER)
		return at + 36
	var bullet := func(words: String, at: float) -> float:
		return kit.paragraph("• " + words, left, at, width, 15) + 6
	y = heading.call("Objective" if d.objectives.size() == 1 else "Objectives", y)
	for o in d.objectives:
		y = bullet.call(o, y)
	if not d.limit_line.is_empty():
		y = bullet.call(d.limit_line, y)
	y += 6
	if not d.summary.is_empty():
		y = heading.call("What is different here", y)
		y = kit.paragraph(d.summary, left, y, width, 15) + 12
	var tier_name: String = d.tiers[tier].name
	if not d.tier_lines.is_empty():
		y = heading.call("Numbers on " + tier_name, y)
		for line in d.tier_lines:
			y = bullet.call(line, y)
		y += 6
	elif tier != 1:
		y = kit.paragraph("The numbers are the same as on Normal.", left, y, width, 14, kit.MUTED) + 10
	if d.has("unlocks"):
		var words: String = "Unlocked: %s." % d.unlocks if d.earned else "Locked reward: clear this on Normal or higher to unlock %s." % d.unlocks
		y = kit.paragraph(words, left, y, width, 15, GOOD if d.earned else AMBER) + 12
	if story:
		y = heading.call("Challenge changes (Normal)", y)
		for change in d.changes:
			y = bullet.call(change, y)
		y += 6
		if d.has("arena_name"):
			y = heading.call("Arena: " + d.arena_name, y)
			y = kit.paragraph(d.arena_purpose, left, y, width, 15) + 12
		y = heading.call("Story", y)
		y = kit.paragraph("\"%s\"" % d.description, left, y, width, 15, kit.MUTED) + 10
	var side := _draw_side(app, d, tier, top)
	kit.clip(null)
	article_most = maxf(0.0, maxf(y, side) + article - BOX.end.y + 16)
	article = clampf(article, 0, article_most)
	if article_most > 0:
		var full := BOX.size.y + article_most
		var thumb := maxf(36.0, (BOX.size.y - 8) * BOX.size.y / full)
		kit.rounded(Rect2(BOX.end.x - 6, BOX.position.y + 4 + (BOX.size.y - 8 - thumb) * article / article_most, 6, thumb), 3, kit.ACCENT)

## The fight, the arena and the records of every tier. Returns the y below it.
func _draw_side(app: Node, d: Dictionary, tier: int, top: float) -> float:
	var kit: RefCounted = app.kit
	var x := BOX.end.x - 12 - 360
	var scene := Rect2(x, top, 360, 136)
	kit.rounded(scene, 6, kit.DIVIDER)
	kit.rounded(scene.grow(-2), 4, kit.PANEL)
	var sx := scene.size.x / 600.0 * 0.78
	var sy := scene.size.y / 330.0 * 1.08
	var right_name: String = kit.label(d.right) if d.right >= 0 else "Henchmen"
	kit.text("%s VS %s" % [kit.label(d.left), right_name], x + 180, top + 8, 13, kit.INK, 0.5)
	_actor(app, d, scene, sx, sy, d.left, 140, 0.9)
	if d.right >= 0:
		_actor(app, d, scene, sx, sy, d.right, 430, 0.9 * d.foe_size / 100.0)
	elif d.wave_groups > 0:
		for i in d.wave_size:
			_actor(app, d, scene, sx, sy, d.henchman, 360 + i * 90, 0.65)
		kit.text("%d groups of %d Henchmen" % [d.wave_groups, d.wave_size], x + 180, scene.end.y - 22, 12, kit.MUTED, 0.5)
	var y := scene.end.y + 10
	if d.has("layout"):
		Rows.draw_layout(kit, d.layout, Rect2(x, y, 360, 150), true)
		y += 156
		kit.text(d.layout.name, x + 180, y, 13, kit.MUTED, 0.5)
		y += 24
	kit.text("Best times", x, y, 17)
	y += 28
	for i in 4:
		var color: Color = kit.INK if i == tier else kit.MUTED
		kit.text(d.tiers[i].name, x, y, 14, color)
		kit.text(d.tiers[i].best, x + 360, y, 14, color, 1.0)
		y += 22
	y += 8
	if not d.times.is_empty():
		kit.text(d.tiers[tier].name + " wins", x, y, 13, kit.MUTED)
		kit.text(str(d.wins), x + 360, y, 13, kit.INK, 1.0)
		y += 24
		for i in d.times.size():
			kit.text("%d." % (i + 1), x, y, 12, kit.MUTED)
			kit.text(d.times[i], x + 40, y, 12)
			y += 19
	else:
		y = kit.paragraph("Win on %s to set a record." % d.tiers[tier].name, x, y, 360, 13, kit.MUTED) + 6
	return y

## A fighter in the little scene, with the Pirate's weapons as the C++ card draws them.
func _actor(app: Node, d: Dictionary, scene: Rect2, sx: float, sy: float, guy: int, at_x: float, size: float) -> void:
	var kit: RefCounted = app.kit
	var w := 126.4 * size
	var h := 162.4 * size
	var r := Rect2(scene.position.x + scene.size.x * 0.11 + (at_x - w / 2) * sx, scene.position.y + (188 - h / 2) * sy, w * sx, h * sy)
	kit.portrait(guy, r)
	if guy != d.pirate:
		return
	var left := 0.13198384984722833
	var top := 0.16802955665024635
	var wide := 0.7360323003055433
	var tall := 0.7019704433497537
	var pivot := Vector2(left + wide * 0.5, top + tall * 0.68)
	var length: float = tall * 162.4 * d.pirate_reach
	var sword := Vector2(length * 0.557, length)
	var pistol_width: float = tall * 162.4 * 0.8
	var pistol := Vector2(pistol_width, pistol_width * 57 / 133)
	var place := func(file: String, l: float, t: float, size_x: float, size_y: float):
		kit.picture(file, Rect2(r.position + Vector2(l, t) * r.size, Vector2(size_x, size_y) * r.size))
	place.call(d.cutlass, pivot.x - wide * 0.34 - sword.x * 0.78 / 126.4, pivot.y - sword.y * 0.9 / 162.4, sword.x / 126.4, sword.y / 162.4)
	if not d.honor:
		place.call(d.pistol, pivot.x + wide * 0.34 - pistol.x * 0.12 / 126.4, pivot.y - pistol.y * 0.5 / 162.4, pistol.x / 126.4, pistol.y / 162.4)

func press(app: Node, id: int) -> void:
	_list(app)
	if id == 99:
		app.back()
	elif id >= 37000 and id < 37000 + all.size():
		selected = all[id - 37000].id
		status = ""
		story = false
		article = 0
	elif id >= 37160 and id < 37163:
		filter = id - 37160
		offset = 0
		article = 0
	elif id >= 37170 and id < 37174:
		GuyChallenges.set_tier(app.profile, id - 37170)
		app.changed()
	elif id == 37180:
		story = not story
		article = 0
	elif id == 37150:
		app.choose_challenge_input(func(): pass)
	elif id == 37100:
		status = app.start_challenge(selected, GuyChallenges.selected_tier(app.profile), false)

func show_focus(app: Node) -> void:
	if rows.has(app.kit.focus):
		var y: float = rows[app.kit.focus] - LIST.position.y
		offset = clampf(offset, y + 48 - LIST.size.y, y - 42)
		offset = clampf(offset, 0, most)

func wheel(app: Node, step: int) -> void:
	if app.kit.mouse.x < LIST.end.x:
		offset = clampf(offset + step, 0, most)
	else:
		article = clampf(article + step, 0, article_most)

## Q / E and the bumpers scroll the card.
func change_section(_app: Node, direction: int) -> void:
	article = clampf(article + direction * 200, 0, article_most)
