## Idle fights (IdleFights.cpp and MainMenu.cpp): after five quiet minutes on the title screen or the main menu the screen
## fades to black and two random Guys fight for the viewer. They never touch records, achievements, unlocks or saves.
extends RefCounted

const Arena := preload("res://menus/arena.gd")
const FADE_TO_DARK := 1
const MENU_IN := 5

var fight := GuyFight.new()
var state := {}
var grace := 0.0          # the input that started a fight is still going up
var swallowing := false   # the release of the waking press belongs to the wake-up
var chord := 0.0
var hold := -1.0          # seconds an empty spot has been held, -1 when it is not
var hold_at := Vector2.ZERO
var pads := {}
var force := false

func _eligible(app: Node) -> bool:
	return app.screen_name in ["title", "main"] and app.popup.is_empty() and not app.join.is_open()

func update(app: Node, delta: float) -> void:
	grace = maxf(0.0, grace - delta)
	var eligible := _eligible(app)
	if app.setting("testGuysEnabled") == true and eligible and not state.get("active", false):
		# Test Mode starts one at once: Z + X, A + B on a controller, or five seconds on an empty spot.
		var zx: bool = app.keys_down.has(29) and app.keys_down.has(27) and not app.keys_down.has(6) and not app.keys_down.has(19)
		chord = chord + delta if zx else 0.0
		if hold >= 0:
			hold += delta
		var secret_off: bool = app.setting("deltaSecretDisabledInTest") == true
		if (zx and chord >= (0.0 if secret_off else 0.5)) or (pads.has(JOY_BUTTON_A) and pads.has(JOY_BUTTON_B)) or hold >= 5.0:
			force = true
			grace = 1.0
			swallowing = true
			hold = -1.0
			chord = 0.0
			pads.clear()
	else:
		hold = -1.0
		chord = 0.0
	var before: int = state.get("started", 0)
	state = fight.idle_update(app.profile, delta, eligible, force)
	force = false
	if state.get("started", 0) != before:
		for file in fight.get_pictures():
			app.kit.pictures.request(file)

## Whether the screen underneath is hidden.
func covers(_app: Node) -> bool:
	return state.get("shows", false)

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	if state.get("shows", false):
		kit.buttons = []
		var shot: Dictionary = fight.snapshot()
		var area: Rect2 = shot.area
		var outer := area.size + Vector2(42, 42)
		var s := minf(1160.0 / outer.x, 600.0 / outer.y)
		var frame := Rect2(Vector2(640 - outer.x * s / 2, 118), outer * s)
		kit.rounded(kit.window_rect(), 0, kit.theme_colors.get("background", kit.BLUE), false)
		kit.outlined(state.left + " vs", 640, 26, 30)
		kit.outlined(state.right, 640, 62, 30)
		Arena.draw(kit, shot, frame, fight.get_displays(app.profile))
	if state.get("fade", 0.0) > 0:
		kit.dim(clampf(state.fade, 0.0, 1.0))

static func _real(event: InputEvent) -> bool:
	if event is InputEventMouseMotion:
		return absf(event.relative.x) + absf(event.relative.y) >= 1
	return (event is InputEventKey or event is InputEventMouseButton or event is InputEventJoypadButton or event is InputEventScreenTouch) and event.is_pressed()

## True when the event is used up here.
func input(app: Node, event: InputEvent) -> bool:
	if event is InputEventJoypadButton:
		if event.pressed:
			pads[event.button_index] = true
		else:
			pads.erase(event.button_index)
	var press: bool = event is InputEventScreenTouch or (event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT)
	if press:
		if event.is_pressed() and app.setting("testGuysEnabled") == true and _eligible(app) and not state.get("active", false) and app.kit.button_at(app.kit.mouse) == null:
			hold = 0.0
			hold_at = app.kit.mouse
		else:
			hold = -1.0
	elif event is InputEventMouseMotion and hold >= 0 and app.kit.mouse.distance_to(hold_at) > 40:
		hold = -1.0
	var real := _real(event)
	if grace > 0 and state.get("active", false) and real:
		return true
	if real:
		if fight.idle_wake():
			swallowing = not event is InputEventMouseMotion
			return true
		fight.idle_input()
	if swallowing and (event is InputEventKey or event is InputEventMouseButton or event is InputEventJoypadButton or event is InputEventScreenTouch) and not event.is_pressed():
		swallowing = false
		return true
	return false
