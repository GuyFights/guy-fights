## "Press anything on your input device." (JoinFlow.cpp): the overlay, the device pictures, and turning Godot's input into
## the signals the game's joining rules read (Shared/Input/DeviceJoin.hpp, through GuyJoin).
extends RefCounted

const Keys := preload("res://menus/keys.gd")
# GuyJoin's device kinds
const UNKNOWN := 0
const KEYBOARD := 1
const MOUSE := 2
const CONTROLLER := 3
const TOUCH := 4
const KEYBOARD_MOUSE := 5
const SOFT := Color8(210, 222, 230)
const AMBER := Color8(255, 214, 102)

var rules := GuyJoin.new()
var done: Callable
var tiles: Array[Rect2] = []
var latch := false

static func pad_index(device: int) -> int:
	return maxi(0, Input.get_connected_joypads().find(device))

## The signal an input event is, or {} when it is not a device input. `tiles`: where the choice tiles are.
static func signal_of(event: InputEvent, at: Vector2, tiles_now: Array = []) -> Dictionary:
	var tile := -1
	for i in tiles_now.size():
		if tiles_now[i].has_point(at):
			tile = i
	if event is InputEventKey:
		if not event.pressed or event.echo:
			return {}
		return {"kind": KEYBOARD, "key": Keys.scancode(event)}
	if event is InputEventScreenTouch:
		return {"kind": TOUCH, "confirm": true, "tile": tile} if event.pressed else {}
	if event is InputEventMouseButton:
		if not event.pressed or event.button_index > MOUSE_BUTTON_MIDDLE or event.device == InputEvent.DEVICE_ID_EMULATION:
			return {}
		return {"kind": MOUSE, "confirm": event.button_index == MOUSE_BUTTON_LEFT, "tile": tile}
	if event is InputEventJoypadButton:
		if not event.pressed:
			return {}
		var dx := 1 if event.button_index == JOY_BUTTON_DPAD_RIGHT else (-1 if event.button_index == JOY_BUTTON_DPAD_LEFT else 0)
		return {"kind": CONTROLLER, "pad": pad_index(event.device), "confirm": event.button_index == JOY_BUTTON_A, "back": event.button_index == JOY_BUTTON_B, "dx": dx}
	return {}

func open(slot: int, setup: GuyFightSetup, then: Callable) -> void:
	done = then
	latch = false
	tiles = []
	rules.open(slot, setup, Input.get_connected_joypads().size())

## For a single player, who may take any input (the Challenges).
func open_alone(profile: GuyProfile, then: Callable) -> void:
	done = then
	latch = false
	tiles = []
	rules.open_alone(profile, Input.get_connected_joypads().size())

func is_open() -> bool:
	return rules.info().open

## Takes every input while the overlay is up.
func input(app: Node, event: InputEvent) -> void:
	var state: int = rules.info().state
	if event is InputEventMouseMotion:
		var over := signal_of_motion(app.kit.mouse)
		if state == 3 and over >= 0:
			_feed({"kind": MOUSE, "tile": over})
		return
	if event is InputEventJoypadMotion:
		if event.axis == JOY_AXIS_LEFT_X:
			if absf(event.axis_value) <= 0.6:
				latch = false
			elif not latch:
				latch = true
				_feed({"kind": CONTROLLER, "pad": pad_index(event.device), "dx": 1 if event.axis_value > 0 else -1})
		return
	var found := signal_of(event, app.kit.mouse, tiles)
	if not found.is_empty():
		_feed(found)

func signal_of_motion(at: Vector2) -> int:
	for i in tiles.size():
		if tiles[i].has_point(at):
			return i
	return -1

func _feed(found: Dictionary) -> void:
	rules.set_pads(Input.get_connected_joypads().size())
	rules.feed(found)
	var info := rules.info()
	if not info.open and info.result != null:
		done.call(info.result)

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var info := rules.info()
	if not info.open:
		return
	kit.buttons = []
	kit.clip(null)
	kit.dim(205 / 255.0)
	kit.text(info.title, 640, 110, 36, kit.WHITE, 0.5)
	kit.text(info.prompt, 640, 164, 18, SOFT, 0.5, "fact", 1.0, false)
	kit.text(info.message, 640, 200, 16, AMBER, 0.5, "fact", 1.0, false)
	kit.text(info.tip, 640, 700, 16, SOFT, 0.5, "fact", 1.0, false)
	tiles = []
	if info.state == 1:
		for i in 4:
			icon(kit, [KEYBOARD, MOUSE, CONTROLLER, TOUCH][i], Rect2(640 - 390 + i * 210, 340, 150, 110), Color8(150, 166, 178))
		kit.text("Keyboard, mouse, controller or touch", 640, 500, 16, SOFT, 0.5, "fact", 1.0, false)
		kit.text("Esc or B cancels", 640, 540, 14, Color8(170, 184, 194), 0.5, "fact", 1.0, false)
	elif info.state == 2:
		icon(kit, info.pending_kind, Rect2(540, 260, 200, 170), Color.WHITE)
		kit.text(info.pending_name, 640, 470, 22, kit.WHITE, 0.5)
		kit.text("Slot %d" % (info.slot + 1), 640, 508, 15, SOFT, 0.5, "fact", 1.0, false)
	else:
		var list: Array = info.tiles
		var w := 200.0 if list.size() > 2 else 260.0
		var x := 640 - (list.size() * w + (list.size() - 1) * 22) / 2.0
		for i in list.size():
			var t: Dictionary = list[i]
			var r := Rect2(x + i * (w + 22), 250, w, 250)
			tiles.append(r)
			var on: bool = i == info.selected
			kit.rounded(r, 10, Color.WHITE if on else Color8(70, 82, 92), false)
			kit.rounded(r.grow(-4), 7, Color8(228, 243, 250) if on else Color8(44, 54, 62), false)
			icon(kit, t.kind, Rect2(r.position.x + 20, r.position.y + 22, w - 40, 120), (Color8(34, 60, 76) if on else Color8(200, 212, 220)) if t.enabled else Color8(110, 120, 128))
			var main_color: Color = (Color8(17, 17, 17) if on else Color.WHITE) if t.enabled else Color8(130, 140, 148)
			var detail: Color = (Color8(64, 83, 96) if on else SOFT) if t.enabled else Color8(110, 120, 128)
			kit.text(t.label, r.position.x + w / 2, r.position.y + 158, 20, main_color, 0.5, "fact", 1.0, false)
			kit.text(t.detail, r.position.x + w / 2, r.position.y + 192, 13, detail, 0.5, "fact", 1.0, false)

## Every device in the same style: a white body with a thick dark rounded outline and dark details. Light colors are
## swapped for the dark ink; dim greys stay, so a disabled tile still reads as disabled.
static func icon(kit: RefCounted, kind: int, r: Rect2, color: Color) -> void:
	var s := minf(r.size.x, r.size.y)
	var c := r.get_center()
	var t := maxf(2.0, s * 0.045)
	var luminance := (color.r8 * 3 + color.g8 * 6 + color.b8) / 10
	var ink: Color = Color(Color8(28, 34, 40), color.a) if luminance >= 185 else color
	var paper := Color(1, 1, 1, color.a)
	var box := func(rect: Rect2, radius: float, fill: Color): kit.rounded(rect, radius, fill, false)
	var frame := func(rect: Rect2, radius: float):
		box.call(rect, radius, ink)
		box.call(rect.grow(-t), maxf(0.0, radius - t), paper)
	match kind:
		KEYBOARD:
			var w := s * 1.5
			var h := s * 0.98
			var at := c - Vector2(w, h) / 2
			frame.call(Rect2(at, Vector2(w, h)), s * 0.12)
			var pad := t + s * 0.075
			var inner := w - 2 * pad
			var gap := s * 0.03
			var row_height := (h - 2 * pad - 3 * gap) / 4
			var rows := [[1, 1, 1, 1, 1, 1, 1, 1, 1, 1], [1.6, 1, 1, 1, 1, 1, 1, 1, 1.6], [2.2, 1, 1, 1, 1, 1, 1, 2.2], [2.2, 5.6, 2.2]]
			for row in 4:
				var units: Array = rows[row]
				var total := 0.0
				for u in units:
					total += u
				var unit: float = (inner - gap * (units.size() - 1)) / total
				var x := at.x + pad
				for u in units:
					var size := Vector2(u * unit, row_height)
					box.call(Rect2(Vector2(x, at.y + pad + row * (row_height + gap)), size), minf(size.x, size.y) * 0.28, ink)
					x += u * unit + gap
		KEYBOARD_MOUSE:
			var u := minf(r.size.y, r.size.x / 2.4)
			icon(kit, KEYBOARD, Rect2(c.x - 1.2 * u, c.y - u / 2, 1.5 * u, u), color)
			icon(kit, MOUSE, Rect2(c.x - 1.2 * u + 1.6 * u, c.y - u / 2, u, u), color)
		MOUSE:
			var w := s * 0.6
			var h := s * 0.95
			var at := c - Vector2(w, h) / 2
			frame.call(Rect2(at, Vector2(w, h)), w * 0.5)
			box.call(Rect2(at.x + w / 2 - t / 2, at.y + t, t, h * 0.36), 0, ink)
			box.call(Rect2(at.x + t, at.y + h * 0.38, w - 2 * t, t), 0, ink)
			box.call(Rect2(at.x + w / 2 - s * 0.045, at.y + h * 0.12, s * 0.09, s * 0.2), s * 0.045, ink)
		CONTROLLER:
			var w := s * 1.3
			var h := s * 0.8
			var at := c - Vector2(w, h) / 2
			var parts := [[0.0, 0.1, 0.56, 0.52, 0.26], [0.44, 0.1, 0.56, 0.52, 0.26], [0.28, 0.26, 0.44, 0.4, 0.12], [0.02, 0.36, 0.31, 0.62, 0.16], [0.67, 0.36, 0.31, 0.62, 0.16]]
			for p in parts:
				box.call(Rect2(at.x + p[0] * w - t, at.y + p[1] * h - t, p[2] * w + 2 * t, p[3] * h + 2 * t), p[4] * h + t, ink)
			for p in parts:
				box.call(Rect2(at.x + p[0] * w, at.y + p[1] * h, p[2] * w, p[3] * h), p[4] * h, paper)
			var d := Vector2(at.x + 0.2 * w, at.y + 0.4 * h)
			var length := h * 0.3
			var thick := h * 0.1
			box.call(Rect2(d.x - length / 2, d.y - thick / 2, length, thick), thick * 0.3, ink)
			box.call(Rect2(d.x - thick / 2, d.y - length / 2, thick, length), thick * 0.3, ink)
			var dot := h * 0.12
			for b in [Vector2(0.69, 0.28), Vector2(0.8, 0.4), Vector2(0.69, 0.52)]:
				box.call(Rect2(at.x + b.x * w - dot / 2, at.y + b.y * h - dot / 2, dot, dot), dot / 2, ink)
		TOUCH:
			var w := s * 0.66
			var h := s * 1.02
			var at := c - Vector2(w, h) / 2
			frame.call(Rect2(at, Vector2(w, h)), s * 0.12)
			box.call(Rect2(c.x - w * 0.16, at.y + t + s * 0.04, w * 0.32, t), t / 2, ink)
			var tap := Vector2(c.x, c.y + h * 0.06)
			for ring in [1, 2]:
				var radius: float = s * 0.09 + ring * s * 0.09
				for k in 72:
					var a := k * TAU / 72
					var b := (k + 1) * TAU / 72
					kit.line(tap + Vector2(cos(a), sin(a)) * radius, tap + Vector2(cos(b), sin(b)) * radius, ink, t / 2 + 1, false)
			box.call(Rect2(tap - Vector2(s, s) * 0.06, Vector2(s, s) * 0.12), s * 0.06, ink)
		_:
			var q := s * 0.86
			frame.call(Rect2(c - Vector2(q, q) / 2, Vector2(q, q)), s * 0.14)
			kit.text("?", c.x, c.y - s * 0.27, int(s * 0.55), ink, 0.5, "fact", 1.0, false)
