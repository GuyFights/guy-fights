## Godot's physical keys and SDL scancodes, which the game's bindings are saved in.

const MOUSE_BASE := 512
const PAD_NAMES := ["A / Cross", "B / Circle", "X / Square", "Y / Triangle", "Left bumper", "Right bumper", "Left trigger", "Right trigger", "Back", "Start", "Left stick press", "Right stick press", "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Guide"]
const MOUSE_NAMES := ["Left mouse button", "Middle mouse button", "Right mouse button"]
## Godot's controller buttons in the game's order (index in PAD_NAMES). -1: a trigger, read from its axis.
const PAD_BUTTONS := [JOY_BUTTON_A, JOY_BUTTON_B, JOY_BUTTON_X, JOY_BUTTON_Y, JOY_BUTTON_LEFT_SHOULDER, JOY_BUTTON_RIGHT_SHOULDER, -1, -1, JOY_BUTTON_BACK, JOY_BUTTON_START, JOY_BUTTON_LEFT_STICK, JOY_BUTTON_RIGHT_STICK, JOY_BUTTON_DPAD_UP, JOY_BUTTON_DPAD_DOWN, JOY_BUTTON_DPAD_LEFT, JOY_BUTTON_DPAD_RIGHT, JOY_BUTTON_GUIDE]

## [Godot physical keycode, SDL scancode, SDL name]
static func _table() -> Array:
	var out := []
	for i in 26:
		out.append([KEY_A + i, 4 + i, char(65 + i)])
	for i in 9:
		out.append([KEY_1 + i, 30 + i, str(i + 1)])
		out.append([KEY_KP_1 + i, 89 + i, "Keypad %d" % (i + 1)])
	for i in 12:
		out.append([KEY_F1 + i, 58 + i, "F%d" % (i + 1)])
	out.append_array([[KEY_0, 39, "0"], [KEY_KP_0, 98, "Keypad 0"], [KEY_ENTER, 40, "Return"], [KEY_ESCAPE, 41, "Escape"], [KEY_BACKSPACE, 42, "Backspace"], [KEY_TAB, 43, "Tab"], [KEY_SPACE, 44, "Space"],
		[KEY_MINUS, 45, "-"], [KEY_EQUAL, 46, "="], [KEY_BRACKETLEFT, 47, "["], [KEY_BRACKETRIGHT, 48, "]"], [KEY_BACKSLASH, 49, "\\"], [KEY_SEMICOLON, 51, ";"], [KEY_APOSTROPHE, 52, "'"], [KEY_QUOTELEFT, 53, "`"],
		[KEY_COMMA, 54, ","], [KEY_PERIOD, 55, "."], [KEY_SLASH, 56, "/"], [KEY_CAPSLOCK, 57, "CapsLock"], [KEY_INSERT, 73, "Insert"], [KEY_HOME, 74, "Home"], [KEY_PAGEUP, 75, "PageUp"], [KEY_DELETE, 76, "Delete"], [KEY_END, 77, "End"], [KEY_PAGEDOWN, 78, "PageDown"],
		[KEY_RIGHT, 79, "Right"], [KEY_LEFT, 80, "Left"], [KEY_DOWN, 81, "Down"], [KEY_UP, 82, "Up"], [KEY_KP_DIVIDE, 84, "Keypad /"], [KEY_KP_MULTIPLY, 85, "Keypad *"], [KEY_KP_SUBTRACT, 86, "Keypad -"], [KEY_KP_ADD, 87, "Keypad +"], [KEY_KP_ENTER, 88, "Keypad Enter"], [KEY_KP_PERIOD, 99, "Keypad ."],
		[KEY_CTRL, 224, "Left Ctrl"], [KEY_SHIFT, 225, "Left Shift"], [KEY_ALT, 226, "Left Alt"], [KEY_META, 227, "Left GUI"]])
	return out

static func scancode(event: InputEventKey) -> int:
	for row in _table():
		if row[0] == event.physical_keycode:
			var right: bool = row[1] >= 224 and event.location == KEY_LOCATION_RIGHT
			return row[1] + (4 if right else 0)
	return -1

static func key_name(code: int) -> String:
	if code < 0:
		return "Unbound"
	if code >= MOUSE_BASE:
		return mouse_name(code - MOUSE_BASE)
	for row in _table():
		if row[1] == code:
			return row[2]
	if code >= 228 and code <= 231:
		return ["Right Ctrl", "Right Shift", "Right Alt", "Right GUI"][code - 228]
	return "Key %d" % code

static func mouse_name(button: int) -> String:
	return MOUSE_NAMES[button] if button >= 0 and button < 3 else "Unbound"

static func pad_name(index: int) -> String:
	return PAD_NAMES[index] if index >= 0 and index < PAD_NAMES.size() else "Unbound"
