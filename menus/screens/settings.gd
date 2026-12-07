## Settings (SettingsScreen.cpp): the game's own settings table, tab by tab, and Button Mapping on the Controls tab.
## Every value is saved in the C++ game's format; settings that do not apply to this version are not offered.
extends RefCounted

const Rows := preload("res://menus/rows.gd")
const Keys := preload("res://menus/keys.gd")
const Shortcuts := preload("res://menus/shortcuts.gd")
const TAB_NAMES := ["UI and Visual", "Game", "Camera", "Graphics", "Audio", "Controls", "Saves", "Advanced"]
## The settings that change something in this version.
## The buttons of the settings table this version carries out.
const ACTIONS := ["defaultTheme", "defaultShortcuts", "openGuyList", "guyGuideBtn", "importThemeBtn", "removeCustomTheme", "downloadThemeTxt", "exportProgressSave", "importProgressSave", "applyGraphicsPreset", "suddenDeathSoundUpload", "previewSuddenDeathSound", "defaultSuddenDeathSound", "openButtonPositions",
	"importGuyBtn", "createGuyBtn", "manualGuyBtn", "restoreBuiltinGuys"]
const IN_USE := ["backgroundColor", "insideColor", "outlineColor", "themeStyleInput", "themeModeInput", "showVersionLabel", "versionCorner", "graphicsVsync", "fpsInput", "graphicsShowFps", "backgroundGuysInput", "autosaveEnabledInput", "pauseScreenInput",
	"masterVolumeInput", "matchVolumeInput", "attackVolumeInput", "countdownSoundEnabled", "roundEndSoundEnabled", "suddenSoundEnabled", "attackSoundEnabled", "hitSoundEnabled", "controllerDeadzone", "challengeAssistOffer", "challengeTierHint",
	"cameraModeInput", "dynamicZoomInput", "graphicsParticles", "graphicsHitParticles", "graphicsShake", "particleDensity", "particleLimit", "graphicsCombatNumbers", "graphicsShadows", "graphicsLighting", "lightingStrength", "aimArrowMode", "aimArrowOpacity",
	"showMillisecondsInput", "alwaysMillisecondsInput", "showMinutesInput", "millisecondsDotInput", "timerUrgencyEnabled", "timerBoldInput", "timerItalicInput", "timerFollowInput", "readinessWho", "readinessUnderGuy", "readinessBesideArena", "readinessUnderArena",
	"menuMusicEnabled", "fightMusicEnabled", "musicAfterCountdown", "musicVolumeInput", "guitarSongOffset",
	"gameLanguage", "windowIconOutline", "idleFightsInput", "testGuysEnabled", "battleUiInput", "autoHideUiInput", "themeUiImage", "themeBackgroundImage", "themeInsideImage", "themeOutlineImage", "backgroundImageFit", "insideImageFit", "outlineImageFit",
	"guyListOrder", "winnerFocusEnabled", "winnerFocusDuration", "graphicsPreset", "deltaSecretDisabledInTest", "confirmQuit", "keepFocusInput", "textureFiltering", "graphicsBrightness", "graphicsContrast", "graphicsUnlimited", "colorblindModeInput", "colorblindStrengthInput", "backgroundBrightness", "insideBrightness", "outlineBrightness", "areaOutlineThickness", "controllerEnabled", "shortcutsEnabled", "debugModeInput", "balanceModeInput", "balancedCounterplayInput", "audioOutputDevice"]
const HIDDEN := ["battleUiInput", "pauseScreenInput", "timerStyleInput", "autoHideUiInput", "readinessLook",
	"menuUiInput", "menuLayoutInput", "buttonGuideLayoutInput", "importProgressFile", "importGuyFile", "gameFitInput", "gameSizeInput", "autoGameSize", "defaultGameSize", "readinessAboveAttack", "titleLayoutInput", "showTeamLineupInput", "coloredTeamNamesInput", "themeFileInput", "downloadThemeZip", "insideImageUpload", "removeInsideImage", "outlineImageUpload", "removeOutlineImage", "backgroundImageUpload", "removeBackgroundImage", "renderResolution", "menuMusicUpload", "menuMusicSelect", "clearMenuMusic", "fightMusicUpload", "fightMusicSelect", "clearFightMusic", "controllerScrollSpeed", "controllerCursorSpeed"]
## Whole sections that do not apply to this version: Game Balance Modes is set on the Simulation screen; the theme decides
## the area colors (Session 132); mods and themes are imported from the Mods screen and Settings.
const HIDDEN_SECTIONS := ["Game Balance Modes", "Theme Area Colors", "Mods and Themes Folders"]
const GROUPS := ["Keyboard: WASD move", "Keyboard: arrow move"]

var windowed := true
var backdrop := true
var rows := Rows.new()
var tab := 0
var tables: Array = []
var open := {}
var lines: Array = []
var capture := -1
var shortcut := ""      # the shortcut waiting for a key ("" = none)
var items := {}        # row id -> table item (and the control above, for Default and Clear)
var status := ""

func enter(_app: Node, _data: Dictionary) -> void:
	tables = GuyData.settings()

static func _n(v: float) -> String:
	return str(int(v)) if v == floorf(v) else str(snappedf(v, 0.0001))

static func _unit(id: String) -> String:
	if "Volume" in id or "Brightness" in id or id in ["gameSizeInput", "graphicsContrast", "lightingStrength", "particleDensity", "colorblindStrengthInput", "aimArrowOpacity", "dynamicZoomInput"]:
		return "%"
	return " ms" if id == "guitarSongOffset" else ""

## The slider of a number with a limited range: dragging it sets the value in whole steps.
func _bar(app: Node, item: Dictionary) -> Dictionary:
	var low: float = item.low
	var high: float = item.high
	var step: float = item.step if item.step > 0 else (1.0 if high - low > 20 else 0.01)
	var now := float(app.profile.get_setting(item.id))
	return {"at": (now - low) / maxf(1e-9, high - low), "apply": func(at: float):
		var value := clampf(snappedf(low + at * (high - low), step), low, high)
		if not is_equal_approx(value, float(app.profile.get_setting(item.id))):
			_change(app, item.id, value)}

func _value(app: Node, item: Dictionary) -> String:
	if item.get("id", "") == "audioOutputDevice":
		var device := str(app.profile.get_setting(item.id))
		return "Default" if device.is_empty() else device
	if item.id.begins_with("shortcut-"):
		if shortcut == item.id.trim_prefix("shortcut-"):
			return "Press a key..."
		return Shortcuts.label(Shortcuts.key_of(app.profile, item.id.trim_prefix("shortcut-")))
	var v = app.profile.get_setting(item.id)
	match item.kind:
		"check":
			return "On" if v else "Off"
		"select":
			for o in item.options:
				if o.value == v:
					return o.label
			return str(v)
		"color":
			return "Default (follows the theme)" if app.profile.is_default(item.id) else "#%06x" % int(v)
		"text":
			return "Not set" if str(v).is_empty() else str(v)
		"file":
			return "Choose file"
		"button":
			return ""
	return _n(float(v)) + _unit(item.id)

func _is_reset(item: Dictionary) -> bool:
	return item.kind == "button" and (item.text.begins_with("Default") or item.text.begins_with("Clear") or item.text == "Reset")

func _build(app: Node) -> String:
	lines = []
	items = {}
	var intro := ""
	if tab == 5:
		_bindings(app)
	if tab == 6:
		lines.append({"kind": "note", "label": "This version keeps its files in its own folder:\n" + app.profile_folder})
		var from: String = app.sdl_folder()
		lines.append({"kind": "action", "id": 48900, "label": "Copy files from the C++ version", "enabled": not from.is_empty(),
			"desc": "Copies the settings, teams, records and layouts of the C++ game on this computer into this version's folder, replacing what is here. The C++ game's own files are only read." if not from.is_empty() else "No C++ game files were found on this computer."})
		if not status.is_empty():
			lines.append({"kind": "note", "label": status})
	var visible := [true]
	var owners := []
	var target := -2        # which row the next help lines explain: -2 the tab, -1 none
	var hide_balance := false
	var table: Array = tables[tab]
	var last_control := {}
	for index in table.size():
		var item: Dictionary = table[index]
		var id := 40000 + tab * 200 + index
		var kind: String = item.kind
		if kind == "heading" and item.text in HIDDEN_SECTIONS:
			hide_balance = true
		elif hide_balance and kind == "heading":
			hide_balance = false
		if hide_balance or item.id in HIDDEN or (item.id == "windowIconOutline" and not OS.get_name() in ["Windows", "Linux"]):
			if item.id != "":
				target = -1
			continue
		if kind == "open":
			visible.append(open.get(id, item.default != 0))
			owners.append(id)
			continue
		if kind == "close":
			if visible.size() > 1:
				visible.pop_back()
				owners.pop_back()
			continue
		if kind == "summary":
			if not owners.is_empty() and not visible.slice(0, -1).has(false):
				lines.append({"kind": "option", "id": owners.back(), "label": item.text, "value": "Hide" if visible.back() else "Show", "desc": ""})
				items[owners.back()] = {"item": {"kind": "fold", "open": visible.back()}}
				target = lines.size() - 1
			continue
		if visible.has(false):
			continue
		if kind == "help":
			var help: String = item.text
			if help.begins_with("{"):
				continue
			if target == -2:
				intro += ("\n" if not intro.is_empty() else "") + help
			elif target >= 0:
				lines[target].desc += ("\n" if not lines[target].desc.is_empty() else "") + help
			continue
		if kind == "heading":
			if item.level == 3:
				target = -2
				continue
			lines.append({"kind": "section", "label": item.text, "desc": ""})
			target = lines.size() - 1
			continue
		var desc: String = item.get("describe", "")
		var enabled := true
		if kind == "button" or kind == "file":
			var resets: bool = _is_reset(item) and not last_control.is_empty()
			enabled = resets or item.id in ACTIONS or item.id.begins_with("clearShortcut-")
			if resets and desc.is_empty():
				desc = "Puts the option above back to its default."
			if not enabled:
				desc = (desc + "\n\n" if not desc.is_empty() else "") + "Not in this version yet."
			elif item.id in ["importThemeBtn", "importProgressSave", "exportProgressSave", "suddenDeathSoundUpload", "importGuyBtn", "manualGuyBtn", "restoreBuiltinGuys"] and not status.is_empty():
				desc = (desc + "\n\n" if not desc.is_empty() else "") + status
		elif item.id.begins_with("shortcut-"):
			if shortcut == item.id.trim_prefix("shortcut-") or (not status.is_empty() and status.begins_with("Shortcut")):
				desc = (desc + "\n\n" if not desc.is_empty() else "") + ("Press a letter, number, Spacebar, Enter, Backspace or arrow key. Escape cancels." if shortcut == item.id.trim_prefix("shortcut-") else status)
		elif not item.id in IN_USE:
			desc = (desc + "\n\n" if not desc.is_empty() else "") + "Saved, but this version does not use it yet."
		var row := {"kind": "action" if _is_reset(item) else "option", "id": id, "label": item.text, "desc": desc, "enabled": enabled, "flip": kind == "check"}
		if row.kind == "option":
			row.value = _value(app, item)
			if (kind == "range" or kind == "number") and item.high - item.low <= 5000.0:
				row.bar = _bar(app, item)
		lines.append(row)
		items[id] = {"item": item, "above": last_control}
		target = lines.size() - 1
		var pack_theme = app.pack_info("theme")
		if item.id == "removeCustomTheme" and app.profile.pack_unlocked() and pack_theme is Dictionary and pack_theme.has("setting"):
			# the theme of an installed Guy pack, once its Guys are found
			lines.append({"kind": "action", "id": 48910, "label": str(pack_theme.setting), "enabled": true, "desc": str(pack_theme.get("settingHelp", ""))})
		if kind != "button" and kind != "file":
			last_control = item
	return intro

func _bindings(app: Node) -> void:
	var values: PackedInt32Array = app.profile.get_bindings().values
	lines.append({"kind": "section", "label": "Button Mapping"})
	lines.append({"kind": "note", "label": "Choose a key or button, then press the key or controller button to use. Escape cancels; Backspace unbinds."})
	var add := func(row: int, label: String) -> void:
		var shown := ""
		var pad := (row >= 16 and row < 22) or row >= 42
		if capture == row:
			shown = "Press a button…" if pad else ("Press a mouse button…" if row >= 37 and row < 42 else "Press a key…")
		elif pad:
			shown = Keys.pad_name(values[row])
		elif row >= 37 and row < 42:
			shown = Keys.mouse_name(values[row])
		else:
			shown = Keys.key_name(values[row])
		lines.append({"kind": "option", "id": 49000 + row, "label": label, "value": shown, "flip": true, "desc": "Press Enter or click, then press the new key or button."})
	var directions := ["up", "down", "left", "right"]
	var groups := [["Keyboard: move (WASD)", 0, 4], ["Keyboard: move (arrows)", 4, 4], ["Keyboard: actions (Z X C)", 8, 3], ["Keyboard: actions (J K L)", 11, 3], ["Mouse and keyboard specials", 14, 2], ["Controller", 16, 6],
		["Guitar Guy: keyboard (WASD side)", 22, 5], ["Guitar Guy: keyboard (arrow side)", 27, 5], ["Guitar Guy: mouse and keyboard", 32, 5], ["Guitar Guy: mouse only", 37, 5], ["Guitar Guy: controller", 42, 5]]
	for g in groups:
		lines.append({"kind": "section", "label": g[0]})
		for i in g[2]:
			var label := ""
			if g[1] < 8:
				label = "Move " + directions[i]
			elif g[1] < 14:
				label = ["Attack", "Special 1", "Special 2"][i]
			elif g[1] == 14:
				label = "Special %d key" % (i + 1)
			elif g[1] == 16:
				label = ["Attack", "Attack (second)", "Special 1", "Special 1 (second)", "Special 2", "Special 2 (second)"][i]
			else:
				label = ["Green lane", "Red lane", "Yellow lane", "Blue lane", "Orange lane"][i]
			add.call(g[1] + i, label)
	lines.append({"kind": "action", "id": 49100, "label": "Default Mapping", "desc": "Puts every key and button back to its default."})

func draw(app: Node) -> void:
	var intro := _build(app)
	var tabs := []
	for i in TAB_NAMES.size():
		tabs.append([39900 + i, TAB_NAMES[i]])
	app.kit.dim(115 / 255.0)
	rows.draw(app, "Settings", "Close", tabs, 39900 + tab, lines, intro, {"hints": [["Enter", "Select"], ["Left Right", "Change"], ["Esc", "Back"], ["Q E", "Category"]]})

func show_focus(app: Node) -> void:
	rows.show_focus(app)

func wheel(_app: Node, step: int) -> void:
	rows.wheel(step)

func change_section(app: Node, direction: int) -> void:
	_open_tab(app, posmod(tab + direction, TAB_NAMES.size()))

func _open_tab(app: Node, which: int) -> void:
	tab = which
	rows.offset = 0
	capture = -1
	shortcut = ""
	app.kit.focus = 0

func _change(app: Node, id: String, value) -> void:
	# Choosing a built-in theme ends a custom one.
	if id in ["themeStyleInput", "themeModeInput"]:
		GuyExtras.remove_theme(app.profile)
	app.profile.set_setting(id, value)
	app.changed()

## The buttons that do something of their own. False for a Default, Reset or Clear button.
func _action(app: Node, id: String) -> bool:
	if id.begins_with("clearShortcut-"):
		app.profile.set_setting("shortcut-" + id.trim_prefix("clearShortcut-"), "None")
		app.changed()
		return true
	match id:
		"openGuyList":
			app.go("guy_list")
		"openButtonPositions":
			app.go("button_positions")
		"importGuyBtn":
			app.pick_file("Import a Guy", ["*.zip,*.pak ; Mod files (.zip, or an old .pak Guy)", "* ; All files"], false, "", func(file: String):
				var done := GuyMods.install(app.profile, file)
				status = done.message
				if done.ok:
					app.music.add_mod(GuyMods.music(done.id))
				app.mods_changed())
		"createGuyBtn":
			app.go("maker", true, {"mods": null})
		"manualGuyBtn":
			app.pick_file("Save the Guy template", ["*.zip ; Mod"], true, "guy_template.zip", func(file: String):
				var problem := GuyMods.save_to("__template", file)
				status = "Template saved. Fill it in, then use Import Guy (.zip)." if problem.is_empty() else "Could not save the template: " + problem)
		"restoreBuiltinGuys":
			app.choose("Show every built-in Guy again and put the Guy list back in its default order?", ["Restore", "Cancel"], 1, func(i):
				if i == 0:
					GuyExtras.reset_guy_list(app.profile)
					status = "Built-in Guys restored."
					app.changed())
		"guyGuideBtn":
			app.go("credits", true, {"title": "Guy Guide", "text": GuyMods.data("__manual")})
		"importThemeBtn":
			app.pick_file("Import a theme", ["*.zip,*.txt,*.json ; Theme files"], false, "", func(file: String):
				status = GuyExtras.load_theme(app.profile, file).message
				app.changed())
		"removeCustomTheme":
			status = GuyExtras.remove_theme(app.profile)
			app.changed()
		"downloadThemeTxt":
			app.pick_file("Save the example theme", ["*.txt ; Text file"], true, "theme_example.txt", func(file: String):
				var problem := GuyExtras.save_theme_example(file)
				status = "Example theme saved." if problem.is_empty() else problem)
		"defaultTheme":
			status = ""
			GuyExtras.remove_theme(app.profile)
			return false
		"exportProgressSave":
			app.pick_file("Export a progress save", ["*.json ; Progress save"], true, "guy_fights_progress_save.json", func(file: String):
				var problem := GuyExtras.export_progress(app.profile, file)
				status = "Progress save exported." if problem.is_empty() else "Could not export progress save. " + problem)
		"importProgressSave":
			app.pick_file("Import a progress save", ["*.json ; Progress save"], false, "", func(file: String): _import_progress(app, file))
		"suddenDeathSoundUpload":
			app.pick_file("Choose a Sudden Death sound", ["*.mp3,*.ogg,*.wav,*.flac ; Sound files"], false, "", func(file: String):
				status = GuyExtras.set_sudden_sound(app.profile, file).message
				app.sound.load_own(app.profile))
		"previewSuddenDeathSound":
			app.sound.play(app, "suddenDeath")
		"defaultSuddenDeathSound":
			status = GuyExtras.clear_sudden_sound(app.profile)
			app.sound.load_own(app.profile)
		"applyGraphicsPreset":
			var presets := {"low": [false, false, false, false, true, false, 0, 40, 100], "standard": [false, false, true, true, true, true, 2, 100, 300], "high": [true, true, true, true, true, true, 3, 150, 600]}
			var names := ["graphicsLighting", "graphicsShadows", "graphicsParticles", "graphicsHitParticles", "graphicsCombatNumbers", "graphicsShake", "renderResolution", "particleDensity", "particleLimit"]
			var chosen = app.profile.get_setting("graphicsPreset")
			if presets.has(chosen):
				for i in names.size():
					var value = presets[chosen][i]
					if names[i] == "renderResolution":
						value = _option_value(names[i], value)
					app.profile.set_setting(names[i], value)
				app.changed()
		_:
			return false
	return true

## The value of a list setting's option, by its place in the list.
func _option_value(id: String, at: int):
	for table in tables:
		for item in table:
			if item.id == id and item.has("options"):
				return item.options[clampi(at, 0, item.options.size() - 1)].value
	return at

## The file is checked first; replacing what is here is asked about.
func _import_progress(app: Node, file: String) -> void:
	var checked := GuyExtras.check_progress(file)
	if not checked.ok:
		status = "Could not import progress save. " + checked.message
		return
	app.choose("Import this progress save? Settings, Challenge progress and records are replaced.", ["Import", "Cancel"], 1, func(i):
		if i == 0:
			var done := GuyExtras.import_progress(app.profile, file)
			status = done.message if done.ok else "Could not import progress save. " + done.message
			app.mods_changed())

## Left and Right on the focused row.
func adjust(app: Node, direction: int) -> bool:
	if app.kit.focus >= app.kit.buttons.size():
		return false
	var id: int = app.kit.buttons[app.kit.focus].id
	if not items.has(id):
		return false
	var item: Dictionary = items[id].item
	match item.kind:
		"check":
			_change(app, item.id, direction > 0)
		"select":
			var now = app.profile.get_setting(item.id)
			for i in item.options.size():
				if item.options[i].value == now:
					_change(app, item.id, item.options[clampi(i + direction, 0, item.options.size() - 1)].value)
					break
		"range", "number":
			var step: float = item.step if item.step > 0 else 1.0
			_change(app, item.id, clampf(float(app.profile.get_setting(item.id)) + direction * step, item.low, item.high))
		_:
			return false
	return true

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
		return
	if id >= 39900 and id < 39900 + TAB_NAMES.size():
		_open_tab(app, id - 39900)
		return
	if id == 48910:
		var pack_theme = app.pack_info("theme")
		if not pack_theme is Dictionary:
			return
		var file := FileAccess.open("user://pack-theme.json", FileAccess.WRITE)
		file.store_string(JSON.stringify({"name": str(pack_theme.get("name", pack_theme.get("label", "Pack"))), "base": str(pack_theme.get("id", ""))}))
		file.close()
		status = GuyExtras.load_theme(app.profile, ProjectSettings.globalize_path("user://pack-theme.json")).message
		app.changed()
		return
	if id == 48900:
		app.choose("Copy files from the C++ version? What this version has now is replaced.", ["Copy", "Cancel"], 1, func(i):
			if i == 0:
				status = "Copied %d files." % app.import_saves(app.sdl_folder()))
		return
	if id == 49100:
		app.profile.reset_bindings()
		capture = -1
		app.changed()
		return
	if id >= 49000 and id < 49100:
		capture = -1 if capture == id - 49000 else id - 49000
		return
	if not items.has(id):
		return
	var item: Dictionary = items[id].item
	if item.get("id", "") == "audioOutputDevice":
		# the computer's own sound outputs; Default follows the system
		var devices := Array(AudioServer.get_output_device_list())
		var now := str(app.profile.get_setting(item.id))
		app.choose(item.text, devices, maxi(0, devices.find(now if not now.is_empty() else "Default")), func(i):
			_change(app, item.id, "" if devices[i] == "Default" else devices[i]))
		return
	if str(item.get("id", "")).begins_with("shortcut-"):
		var action: String = item.id.trim_prefix("shortcut-")
		shortcut = "" if shortcut == action else action
		status = ""
		return
	match item.kind:
		"fold":
			open[id] = not item.open
		"check":
			_change(app, item.id, not app.profile.get_setting(item.id))
		"select":
			var labels: Array = item.options.map(func(o): return o.label)
			var now = app.profile.get_setting(item.id)
			var at := 0
			for i in item.options.size():
				if item.options[i].value == now:
					at = i
			app.choose(item.text, labels, at, func(i): _change(app, item.id, item.options[i].value))
		"range", "number":
			app.ask_number(item.text, float(app.profile.get_setting(item.id)), item.low, item.high, func(v): _change(app, item.id, v), true)
		"color":
			app.ask_text(item.text, _value(app, item), "Type a six-digit color, for example #279bea.", func(v):
				var hex: String = v.strip_edges().trim_prefix("#")
				if hex.length() == 6 and hex.is_valid_hex_number():
					_change(app, item.id, hex.hex_to_int()))
		"button", "file":
			if _action(app, item.id):
				return
			var targets := []
			if item.id == "defaultTheme":
				targets = ["themeStyleInput", "themeModeInput"]
			elif item.id == "defaultShortcuts":
				for a in ["start", "pause", "reset", "settings", "match", "ui", "back"]:
					targets.append("shortcut-" + a)
			elif not items[id].above.is_empty():
				targets = [items[id].above.id]
			for target in targets:
				app.profile.reset_setting(target)
			app.changed()

func cancel(app: Node) -> void:
	if not shortcut.is_empty():
		shortcut = ""
	elif capture >= 0:
		capture = -1
	else:
		app.back()

## Takes the next key or button while a binding waits for one.
func input(app: Node, event: InputEvent) -> bool:
	if not shortcut.is_empty():
		return _shortcut_key(app, event)
	if capture < 0:
		return false
	var pad := (capture >= 16 and capture < 22) or capture >= 42
	var mouse_only := capture >= 37 and capture < 42
	var code := -2
	if event is InputEventKey and event.pressed and not event.echo:
		if event.physical_keycode == KEY_ESCAPE:
			capture = -1
			return true
		if not pad and not mouse_only:
			code = -1 if event.physical_keycode == KEY_BACKSPACE else Keys.scancode(event)
			if code == -1 and event.physical_keycode != KEY_BACKSPACE:
				return true
	elif event is InputEventMouseButton and event.pressed and capture >= 32 and capture < 42 and event.button_index <= MOUSE_BUTTON_MIDDLE:
		var button: int = {MOUSE_BUTTON_LEFT: 0, MOUSE_BUTTON_MIDDLE: 1, MOUSE_BUTTON_RIGHT: 2}[event.button_index]
		code = button if mouse_only else Keys.MOUSE_BASE + button
	elif pad and event is InputEventJoypadButton and event.pressed:
		code = Keys.PAD_BUTTONS.find(event.button_index)
		if code < 0:
			return true
	elif pad and event is InputEventJoypadMotion and event.axis_value > 0.6 and event.axis in [JOY_AXIS_TRIGGER_LEFT, JOY_AXIS_TRIGGER_RIGHT]:
		code = 6 if event.axis == JOY_AXIS_TRIGGER_LEFT else 7
	if code == -2:
		return event is InputEventKey or event is InputEventJoypadButton
	app.profile.set_binding(capture, code)
	capture = -1
	app.changed()
	return true

## Takes the key of the shortcut that waits for one (the web game's rules: no modifiers, no duplicates but Start and Pause).
func _shortcut_key(app: Node, event: InputEvent) -> bool:
	if not (event is InputEventKey):
		return false
	if not event.pressed or event.echo:
		return true
	if event.physical_keycode == KEY_ESCAPE:
		shortcut = ""
		return true
	var code := Shortcuts.code(event)
	if code.is_empty():
		status = "Shortcut not changed: use a letter, number, Spacebar, Enter, Backspace or arrow key without Shift, Ctrl or Alt."
	else:
		var other := Shortcuts.conflict(app.profile, shortcut, code)
		if not other.is_empty():
			status = "Shortcut not changed: %s is already used by %s." % [Shortcuts.label(code), other.capitalize()]
		else:
			app.profile.set_setting("shortcut-" + shortcut, "" if code == Shortcuts.DEFAULTS[shortcut] else code)
			status = ""
	shortcut = ""
	app.changed()
	return true
