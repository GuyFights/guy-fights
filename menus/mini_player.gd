## The compact music player on the main menu, the Game choice, Match Preparation and the pause card (MusicScreen.cpp,
## miniPlayer), and the ids and icons it shares with the Music Player.
extends RefCounted

const PREV := 44001
const TOGGLE := 44002
const NEXT := 44003
const STOP := 44004
const OPEN := 44005
const SEEK := 44006
const SEEK_DRAG := 144006      # dragged along the progress bar
const VOLUME_DRAG := 144013    # dragged along the volume slider
const IDS := [PREV, TOGGLE, NEXT, STOP, OPEN, SEEK, SEEK_DRAG, VOLUME_DRAG]

## kind: 0 previous, 1 next, 2 play, 3 pause, 4 stop; drawn in the middle of a button.
static func icon(kit: RefCounted, r: Rect2, kind: int, scale := 1.0) -> void:
	var c := r.get_center()
	var h := minf(r.size.y * 0.36, 9.0) * scale
	var ink: Color = kit.themed(Color8(17, 17, 17))
	var tri := func(x0: float, x1: float, right: bool):
		var base := x0 if right else x1
		kit.polygon(PackedVector2Array([Vector2(base, c.y - h), Vector2(base, c.y + h), Vector2(x1 if right else x0, c.y)]), ink)
	var bar := func(x: float, w: float):
		kit.fill(Rect2(x, c.y - h, w, 2 * h), ink)
	match kind:
		0:
			bar.call(c.x - h - 3, 3.0)
			tri.call(c.x - h + 1, c.x + h + 2, false)
		1:
			tri.call(c.x - h - 2, c.x + h - 1, true)
			bar.call(c.x + h, 3.0)
		2:
			tri.call(c.x - h * 0.7, c.x + h, true)
		3:
			bar.call(c.x - h * 0.8, h * 0.6)
			bar.call(c.x + h * 0.2, h * 0.6)
		_:
			bar.call(c.x - h, 2 * h)

static func draw(app: Node, r: Rect2) -> void:
	var kit: RefCounted = app.kit
	var now: Dictionary = app.music.now_playing()
	if now.is_empty():
		return
	kit.rounded(r, 5, kit.BORDER)
	kit.rounded(r.grow(-2), 3, kit.PANEL)
	var caption: String = now.caption
	if caption.length() > 48:
		caption = caption.left(45) + "..."
	kit.text(caption, r.position.x + 10, r.position.y + 7, 12)
	var length: float = now.duration
	var bar := Rect2(r.position.x + 10, r.position.y + 27, r.size.x - 20, 6)
	kit.rounded(bar, 2, Color8(176, 196, 208))
	if length > 0:
		var at := bar.size.x * clampf(now.position / length, 0.0, 1.0)
		kit.rounded(Rect2(bar.position, Vector2(at, bar.size.y)), 2, kit.ACCENT)
		kit.rounded(Rect2(bar.position.x + at - 5, bar.position.y - 3, 10, 12), 3, kit.BORDER)
	app.slider(SEEK_DRAG, Rect2(bar.position.x - 4, bar.position.y - 9, bar.size.x + 8, bar.size.y + 18), bar)
	var y := r.end.y - 30
	kit.button(PREV, "", Rect2(r.position.x + 10, y, 28, 24), true, false, 12)
	kit.button(TOGGLE, "", Rect2(r.position.x + 44, y, 28, 24), true, false, 12)
	kit.button(NEXT, "", Rect2(r.position.x + 78, y, 28, 24), true, false, 12)
	kit.button(OPEN, "Open Music Player", Rect2(r.end.x - 190, y, 180, 26), true, false, 12)
	icon(kit, Rect2(r.position.x + 10, y, 28, 24), 0, 0.62)
	icon(kit, Rect2(r.position.x + 44, y, 28, 24), 3 if now.playing else 2, 0.62)
	icon(kit, Rect2(r.position.x + 78, y, 28, 24), 1, 0.62)
