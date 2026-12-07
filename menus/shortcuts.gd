## Keyboard shortcuts (Settings > Controls > Keyboard Shortcuts), as in the web game: one key each, no modifiers.
## Stored as settings "shortcut-<action>": empty = the default key, "None" = cleared, otherwise a key code like "KeyR".
extends RefCounted

const ACTIONS := ["start", "pause", "reset", "settings", "match", "ui", "back"]
const DEFAULTS := {"start": "Space", "pause": "Space", "reset": "KeyR", "settings": "KeyM", "match": "KeyN", "ui": "KeyH", "back": "Backspace"}
const ARROWS := {KEY_UP: "ArrowUp", KEY_DOWN: "ArrowDown", KEY_LEFT: "ArrowLeft", KEY_RIGHT: "ArrowRight"}

## The web key code of a key press, or "" when it cannot be a shortcut (modifiers, other keys).
static func code(event: InputEventKey) -> String:
	if event.shift_pressed or event.ctrl_pressed or event.alt_pressed or event.meta_pressed:
		return ""
	var key := event.physical_keycode
	if key == KEY_SPACE:
		return "Space"
	if key == KEY_ENTER or key == KEY_KP_ENTER:
		return "Enter"
	if key == KEY_BACKSPACE:
		return "Backspace"
	if key >= KEY_A and key <= KEY_Z:
		return "Key" + char(key)
	if key >= KEY_0 and key <= KEY_9:
		return "Digit" + char(key)
	return ARROWS.get(key, "")

## The key an action uses now ("" = none).
static func key_of(profile, action: String) -> String:
	var v := str(profile.get_setting("shortcut-" + action))
	if v.is_empty():
		return DEFAULTS[action]
	if v == "None" or not _valid(v):
		return ""
	return v

static func _valid(v: String) -> bool:
	var r := RegEx.create_from_string("^(Space|Enter|Backspace|Key[A-Z]|Digit[0-9]|Arrow(Up|Down|Left|Right))$")
	return r.search(v) != null

## How a key is shown: "None", "Spacebar", "R", "5", "Arrow Up".
static func label(v: String) -> String:
	if v.is_empty():
		return "None"
	if v == "Space":
		return "Spacebar"
	if v.begins_with("Key"):
		return v.trim_prefix("Key")
	if v.begins_with("Digit"):
		return v.trim_prefix("Digit")
	if v.begins_with("Arrow"):
		return "Arrow " + v.trim_prefix("Arrow")
	return v

## The other action already using a key, or "" (Start and Pause / Resume may share one).
static func conflict(profile, action: String, v: String) -> String:
	for other in ACTIONS:
		if other == action or key_of(profile, other) != v:
			continue
		if (other == "start" and action == "pause") or (other == "pause" and action == "start"):
			continue
		return other
	return ""

## Runs the shortcut of a key press when one applies; true when it was used.
static func handle(app: Node, event: InputEvent) -> bool:
	if not (event is InputEventKey) or not event.pressed or event.echo:
		return false
	if app.setting("shortcutsEnabled") == false or not app.popup.is_empty() or app.join.is_open():
		return false
	var v := code(event)
	if v.is_empty():
		return false
	# Space and Enter press the focused button while moving through a menu with the keyboard.
	if (v == "Space" or v == "Enter") and app.kit.keyboard_focus:
		return false
	var battle: bool = app.screen_name == "battle"
	if battle and not app.screen.paused and not app.screen.result_shown and app.screen._played():
		return false   # the players' keys are theirs while they play
	for action in ACTIONS:
		if key_of(app.profile, action) != v:
			continue
		if _run(app, action, battle):
			return true
	return false

static func _run(app: Node, action: String, battle: bool) -> bool:
	match action:
		"start":
			if app.screen_name == "home":
				app.press(22)
				return true
			if battle:
				app.screen._pause(app, not app.screen.paused)
				return true
		"pause":
			if battle:
				app.screen._pause(app, not app.screen.paused)
				return true
		"reset":
			if battle:
				app.press(52100)
				return true
		"settings":
			if app.screen_name == "settings":
				return false
			if battle and not app.screen.paused:
				app.screen._pause(app, true)
			app.go("settings")
			return true
		"match":
			if app.screen_name == "home":
				app.go("match")
				return true
		"ui":
			if battle:
				app.press(52102)
				return true
		"back":
			if app.screen_name in ["main", "title", "settings"]:
				return false
			if battle:
				app.sound.stop()
			app.reset_to("main")
			return true
	return false
