## A screen with a list on the left and a scrolling article on the right (Stats, Changelog). The screen that extends it
## gives the rows, the article, and what a row's button does.
extends RefCounted

const EntryList := preload("res://menus/entry_list.gd")
const BOX := Rect2(410, 122, 826, 646)
const RULE := Color8(150, 172, 186)

var windowed := true
var backdrop := true
var list := EntryList.new()
var scroll := 0.0
var scroll_most := 0.0

func frame(app: Node, title: String) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text(title, 44, 40, 24)
	kit.button(99, "Close", Rect2(1172, 32, 64, 44), true, false, 14)
	kit.line(Vector2(44, 106), Vector2(1236, 106), kit.DIVIDER)

func heading(kit: RefCounted, label: String, y: float, size := 22) -> float:
	kit.text(label, BOX.position.x, y, size)
	var under := size + 10
	kit.line(Vector2(BOX.position.x, y + under), Vector2(BOX.end.x - 12, y + under), kit.DIVIDER)
	return y + under + 10

## Call after the article is drawn; bottom is the y below its last line.
func finish(app: Node, bottom: float) -> void:
	var kit: RefCounted = app.kit
	kit.clip(null)
	scroll_most = maxf(0.0, bottom + scroll - BOX.end.y + 16)
	scroll = clampf(scroll, 0, scroll_most)
	if scroll_most > 0:
		var full := BOX.size.y + scroll_most
		var thumb := maxf(36.0, (BOX.size.y - 8) * BOX.size.y / full)
		kit.rounded(Rect2(BOX.end.x - 6, BOX.position.y + 4 + (BOX.size.y - 8 - thumb) * scroll / scroll_most, 6, thumb), 3, kit.ACCENT)

func show_focus(app: Node) -> void:
	list.show_focus(app)

func wheel(app: Node, step: int) -> void:
	if app.kit.mouse.x < EntryList.BOX.end.x:
		list.offset = clampf(list.offset + step, 0, list.most)
	else:
		scroll = clampf(scroll + step, 0, scroll_most)

## Q / E and the bumpers scroll the article.
func change_section(_app: Node, direction: int) -> void:
	scroll = clampf(scroll + direction * 200, 0, scroll_most)
