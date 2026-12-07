## "Press anything to play." (MainMenu.cpp, titleCard)
extends RefCounted

const CREDIT_URL := "https://www.tiktok.com/@spenntf2"
var backdrop := true

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.logo("GUY FIGHTS", 640, 170, 150)
	var pulse := 0.65 + 0.35 * sin(app.time * 1000.0 / 420.0)
	kit.outlined("Press anything to play.", 640, 428, 30, Color(1, 1, 1, pulse))
	var credit := "A fan version of spenntf2's Guy Fights"
	var size: Vector2 = kit.measure(credit, 24)
	var r := Rect2(640 - size.x / 2 - 12, 682, size.x + 24, size.y + 16)
	kit.button(9551, "", r, true, false, 0)
	var hot: bool = r.has_point(kit.mouse)
	kit.outlined(credit, 640, 690, 24, Color8(255, 226, 120) if hot else kit.GOLD)
	if hot:
		kit.fill(Rect2(640 - size.x / 2, 690 + size.y + 2, size.x, 2), kit.GOLD)
	kit.text("tiktok.com/@spenntf2", 640, 724, 13, kit.WHITE, 0.5)

func press(app: Node, id: int) -> void:
	if id == 9551:
		OS.shell_open(CREDIT_URL)

func input(app: Node, event: InputEvent) -> bool:
	var go := false
	if event is InputEventKey:
		go = event.pressed and not event.echo and not event.physical_keycode in [KEY_SHIFT, KEY_CTRL, KEY_ALT, KEY_META, KEY_CAPSLOCK, KEY_NUMLOCK, KEY_SCROLLLOCK]
		if go:
			app.kit.keyboard_focus = true
	elif event is InputEventJoypadButton:
		go = event.pressed
		if go:
			app.kit.keyboard_focus = true
	elif event is InputEventMouseButton:
		go = event.pressed and event.button_index <= MOUSE_BUTTON_MIDDLE
		if go and event.button_index == MOUSE_BUTTON_LEFT:
			var b = app.kit.button_at(app.kit.mouse)
			if b != null:
				press(app, b.id)
				return true
	elif event is InputEventScreenTouch:
		go = event.pressed
	if go:
		app.reset_to("main")
	return event is InputEventKey or event is InputEventJoypadButton or go
