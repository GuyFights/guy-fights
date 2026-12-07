## The Guypedia (Frontend.cpp, guypedia): every Guy in a list on the left, a wiki-style article on the right.
extends RefCounted

const LIST := Rect2(44, 122, 340, 646)
const ARTICLE := Rect2(410, 122, 826, 646)
const RULE := Color8(150, 172, 186)

var windowed := true
var backdrop := true
var selected := -1
var variant := 0
var offset := 0.0
var most := 0.0
var article := 0.0
var article_most := 0.0
var rows := {}       # button index -> top without scrolling

static func _wip(kit: RefCounted, r: Rect2) -> void:
	kit.rounded(r, 5, Color8(255, 205, 64), false)
	kit.text("WIP", r.position.x + r.size.x / 2, r.position.y + (r.size.y - 18) / 2, 15 if r.size.y > 22 else 12, Color8(20, 16, 0), 0.5, "fact", 1.0, false)

static func _n(v: float) -> String:
	return str(int(v)) if v == floorf(v) else str(snappedf(v, 0.001))

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Guypedia", 44, 40, 24)
	kit.button(99, "Close", Rect2(1172, 32, 64, 44), true, false, 14)
	kit.line(Vector2(44, 106), Vector2(1236, 106), kit.DIVIDER)
	var sections := [["Classic Guys", []], [str(app.pack_info("group", "Pack Guys")), []], ["Modded Guys", []]]
	var every := []
	for id in GuyExtras.guy_list(app.profile, true):
		var d: Dictionary = kit.guy_data(id)
		sections[2 if d.mod else (1 if d.pack else 0)][1].append(id)
	for s in sections:
		every.append_array(s[1])
	if every.is_empty():
		kit.text("No Guys are available.", 44, 130, 16, kit.MUTED)
		return
	if not selected in every:
		selected = every[0]
	kit.clip(LIST)
	var y := LIST.position.y - offset
	rows = {}
	for s in sections:
		kit.text(s[0], LIST.position.x + 4, y + 6, 18)
		kit.line(Vector2(LIST.position.x, y + 32), Vector2(LIST.end.x - 14, y + 32), kit.DIVIDER)
		y += 36
		if s[1].is_empty():
			kit.paragraph("No modded Guys are installed. Guys you import or make appear here.", LIST.position.x + 4, y + 2, LIST.size.x - 24, 13, kit.MUTED)
			y += 34
		for id in s[1]:
			var d: Dictionary = kit.guy_data(id)
			var r := Rect2(LIST.position.x, y + 1, LIST.size.x - 14, 44)
			var index: int = kit.buttons.size()
			var on: bool = id == selected or kit.hovered(r)
			rows[index] = y + offset
			kit.button(41000 + id, "", r, true, on, 13)
			if r.end.y > LIST.position.y and r.position.y < LIST.end.y:
				kit.portrait(id, Rect2(r.position.x + 8, r.position.y + 4, 28, 36))
				var size := 16
				var room: float = r.size.x - (112 if d.wip else 60)
				while size > 12 and kit.measure(d.name, size).x > room:
					size -= 1
				kit.text(d.name, r.position.x + 48, r.position.y + 13, size, kit.theme_colors.get("selectedText", kit.WHITE) if on else kit.INK)
				if d.wip:
					_wip(kit, Rect2(r.end.x - 54, r.position.y + 12, 44, 20))
			y += 48
		y += 6
	kit.clip(null)
	var total := y + offset - LIST.position.y
	most = maxf(0.0, total - LIST.size.y + 8)
	offset = clampf(offset, 0, most)
	if most > 0:
		var thumb := maxf(36.0, (LIST.size.y - 8) * LIST.size.y / total)
		kit.rounded(Rect2(LIST.end.x - 8, LIST.position.y + 4 + (LIST.size.y - 8 - thumb) * offset / most, 6, thumb), 3, kit.ACCENT)
	_article(app, kit)

func _heading(kit: RefCounted, label: String, y: float, width: float) -> float:
	kit.text(label, ARTICLE.position.x, y, 22)
	kit.line(Vector2(ARTICLE.position.x, y + 32), Vector2(ARTICLE.position.x + width, y + 32), kit.DIVIDER)
	return y + 42

func _article(app: Node, kit: RefCounted) -> void:
	var d: Dictionary = kit.guy_data(selected)
	var one := str(app.pack_info("groupOne", "Pack Guy"))
	var kind: String = "Modded Guy" if d.mod else (one if d.pack else "Classic Guy")
	var description: String = d.get("description", "A modded Guy. Its description comes from its author; see Mods.")
	var movement: String = d.get("movement", "Set by the mod")
	var variants: Array = d.variants
	if variant > variants.size():
		variant = 0
	kit.clip(ARTICLE)
	var x := ARTICLE.position.x
	var top := ARTICLE.position.y + 4 - article
	kit.text(d.name, x, top, 34)
	if d.wip:
		_wip(kit, Rect2(x + kit.measure(d.name, 34).x + 16, top + 10, 56, 26))
	kit.line(Vector2(x, top + 50), Vector2(ARTICLE.end.x - 12, top + 50), RULE)
	kit.text("From Guypedia, the list of every Guy", x, top + 58, 12, kit.MUTED)
	var box := Vector2(ARTICLE.end.x - 312, top + 84)
	kit.rounded(Rect2(box, Vector2(300, 360)), 6, RULE)
	kit.rounded(Rect2(box + Vector2(2, 2), Vector2(296, 356)), 5, kit.PANEL)
	kit.rounded(Rect2(box + Vector2(2, 2), Vector2(296, 40)), 5, kit.DIVIDER)
	var title: String = variants[variant - 1].name if variant > 0 else d.name
	var size := 20
	while size > 13 and kit.measure(title, size).x > 270:
		size -= 1
	kit.text(title, box.x + 150, box.y + 10, size, kit.INK, 0.5)
	kit.portrait(selected, Rect2(box.x + 60, box.y + 52, 180, 140))
	var facts := [["Type", kind], ["HP", "Infinite" if d.dummy else str(int(d.hp))], ["Attack", str(int(d.damage)) if d.damage > 0 else "None"], ["Attack every", _n(d.interval) + " s" if d.interval > 0 else "None"], ["Movement", movement]]
	var ry := box.y + 206
	for fact in facts:
		kit.line(Vector2(box.x + 10, ry - 4), Vector2(box.x + 290, ry - 4), kit.DIVIDER)
		kit.text(fact[0], box.x + 14, ry + 4, 14, kit.MUTED)
		var fit := 14
		while fit > 11 and kit.measure(fact[1], fit).x > 160:
			fit -= 1
		kit.text(fact[1], box.x + 288, ry + 4, fit, kit.INK, 1.0)
		ry += 30
	var width := ARTICLE.size.x - 12 - 300 - 24
	var y := _heading(kit, "Overview", top + 84, width)
	y = kit.paragraph("%s is %s Guy." % [d.name, "a Classic" if kind == "Classic Guy" else ("a " + one if kind == one else "a modded")], x, y, width, 15) + 8
	y = kit.paragraph(description, x, y, width, 15) + 18
	if not variants.is_empty():
		y = _heading(kit, "Variants", y, width)
		var bx := x
		for i in variants.size() + 1:
			var label: String = "Original" if i == 0 else variants[i - 1].name
			var w: float = maxf(80.0, kit.measure(label, 14).x + 30)
			if bx + w > x + width:
				bx = x
				y += 44
			kit.button(43100 + i, label, Rect2(bx, y, w, 36), true, i == variant, 14)
			bx += w + 8
		y += 48
		y = kit.paragraph(variants[variant - 1].description if variant > 0 else "%s as he is in the game, described above." % d.name, x, y, width, 15) + 18
	y = _heading(kit, "Stats", y, width)
	var stats: String = d.name + (" has infinite health" if d.dummy else " starts with %d HP" % int(d.hp))
	if d.damage > 0:
		stats += " and his Default Attack base stat is %d damage" % int(d.damage) + (" every %s seconds" % _n(d.interval) if d.interval > 0 else "")
	else:
		stats += " and has no Default Attack damage"
	stats += ". These are his default stats at 1x speed; edits and match overrides can change them, and special attacks can use other damage values."
	y = kit.paragraph(stats, x, y, width, 15) + 18
	y = _heading(kit, "In the game", y, width)
	var where: String = "Added by a mod. You can turn the mod off or remove it under Mods." if d.mod else (str(app.pack_info("groupAbout", "From the installed Guy pack.")) if d.pack else "One of the Classic Guys.")
	var shown: bool = selected in GuyExtras.guy_list(app.profile, false)
	where += " He appears in the Guy lists." if shown else " He is hidden from the Guy lists. Show him again in Settings, Game, Guy List."
	y = kit.paragraph(where, x, y, width, 15) + 18
	kit.clip(null)
	var bottom := maxf(y, box.y + 360) + article
	article_most = maxf(0.0, bottom - ARTICLE.end.y + 16)
	article = clampf(article, 0, article_most)
	if article_most > 0:
		var full := ARTICLE.size.y + article_most
		var thumb := maxf(36.0, (ARTICLE.size.y - 8) * ARTICLE.size.y / full)
		kit.rounded(Rect2(ARTICLE.end.x - 6, ARTICLE.position.y + 4 + (ARTICLE.size.y - 8 - thumb) * article / article_most, 6, thumb), 3, kit.ACCENT)

func show_focus(app: Node) -> void:
	if rows.has(app.kit.focus):
		var y: float = rows[app.kit.focus] - LIST.position.y
		offset = clampf(offset, y + 48 - LIST.size.y, y - 36)
		offset = clampf(offset, 0, most)

func wheel(app: Node, step: int) -> void:
	if app.kit.mouse.x < LIST.end.x:
		offset = clampf(offset + step, 0, most)
	else:
		article = clampf(article + step, 0, article_most)

## Q / E and the bumpers scroll the article.
func change_section(_app: Node, direction: int) -> void:
	article = clampf(article + direction * 200, 0, article_most)

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif id >= 41000 and id < 42000:
		selected = id - 41000
		variant = 0
		article = 0
	elif id >= 43100 and id < 43130:
		variant = id - 43100
