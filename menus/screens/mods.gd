## Mods (ModsScreen.cpp): the installed mods, import of mod .zip files (a 0.7.1 .pak Guy is turned into one; the code in
## them is never run), export, enable, disable, uninstall and their settings.
extends RefCounted

const WARNING := Color8(150, 70, 10)
const AREA := Rect2(20, 148, 1240, 630)
const FILTERS := ["*.zip,*.pak ; Mod files (.zip, or an old .pak Guy)", "* ; All files"]

var windowed := true
var backdrop := true
var confirm := -1          # the mod whose Uninstall was pressed once
var message := ""
var offset := 0.0
var most := 0.0
var shown: Array = []
var rows := {}             # button index -> its y, to keep the focused button in view

func enter(_app: Node, _data: Dictionary) -> void:
	pass

func resume(_app: Node) -> void:
	confirm = -1

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Mods", 44, 40, 24)
	kit.button(99, "Close", Rect2(1172, 32, 64, 44), true, false, 14)
	kit.text("Installed mods", 44, 100, 18)
	kit.line(Vector2(44, 142), Vector2(1236, 142), kit.DIVIDER)
	shown = GuyMods.list()
	rows = {}
	kit.clip(AREA)
	var y := 164.0 - offset
	y = _installed(app, kit, y)
	kit.clip(null)
	most = maxf(0.0, y + offset - 770)
	offset = clampf(offset, 0, most)

func _button(kit: RefCounted, id: int, label: String, r: Rect2, enabled := true, selected := false, size := 13) -> void:
	rows[kit.buttons.size()] = r.position.y + offset
	kit.button(id, label, r, enabled, selected, size)

func _import(app: Node, file: String) -> void:
	var done := GuyMods.install(app.profile, file)
	message = done.message
	if done.ok:
		app.music.add_mod(GuyMods.music(done.id))
	app.mods_changed()

func _installed(app: Node, kit: RefCounted, y: float) -> float:
	_button(kit, 46001, "Import .zip", Rect2(44, y, 200, 40))
	_button(kit, 46010, "Download Template (.zip)", Rect2(252, y, 260, 40))
	_button(kit, 46011, "Download Manual (.md)", Rect2(520, y, 260, 40))
	_button(kit, 46012, "Create a Guy", Rect2(788, y, 200, 40))
	y += 52
	y = kit.paragraph("Mods are .zip files (an old 0.7.1 .pak Guy is turned into one when you import it). Imported Guys are converted to plain data. Their JavaScript is never run: patterns the game understands become weapon data, and anything else is listed below and left out. Changes to a Guy that is already in this session apply after a restart.", 44, y, 1150, 12, kit.MUTED) + 8
	if not message.is_empty():
		y = kit.paragraph(message, 44, y, 1150, 13) + 10
	if shown.is_empty():
		kit.text("No mods installed.", 44, y + 6, 14, kit.MUTED)
	for index in shown.size():
		var mod: Dictionary = shown[index]
		kit.rounded(Rect2(44, y, 1192, 66), 6, kit.DIVIDER)
		kit.rounded(Rect2(46, y + 2, 1188, 62), 5, kit.WHITE)
		var status := "Guy pack (in the Mods folder beside the game)" if mod.get("pack", false) else "Built in" if mod.built_in else ("Enabled" if mod.enabled else "Disabled")
		var words := "%s · %d %s" % [status, mod.guys, "Guy" if mod.guys == 1 else "Guys"]
		if not mod.problem.is_empty():
			words += " · " + mod.problem
		kit.text(mod.name, 60, y + 8, 16)
		kit.text(words, 60, y + 36, 12, kit.MUTED if mod.problem.is_empty() else WARNING)
		if not mod.built_in:
			var base := 46100 + index * 4
			if mod.themes:
				_button(kit, 46500 + index, "Use theme", Rect2(582, y + 14, 100, 38), true, false, 12)
			_button(kit, base + 3, "View data", Rect2(690, y + 14, 100, 38), true, false, 12)
			_button(kit, base, "Disable" if mod.enabled else "Enable", Rect2(798, y + 14, 110, 38), true, false, 12)
			_button(kit, base + 1, "Export .zip", Rect2(916, y + 14, 130, 38), mod.problem.is_empty(), false, 12)
			_button(kit, base + 2, "Confirm uninstall" if confirm == index else "Uninstall", Rect2(1056, y + 14, 170, 38), true, confirm == index, 12)
		y += 74
		for note in mod.notes:
			y = kit.paragraph("• " + note, 64, y, 1150, 12, WARNING) + 4
		if not mod.controls.is_empty():
			kit.text("Mod settings", 64, y, 14)
			y += 26
			for c in mod.controls.size():
				var control: Dictionary = mod.controls[c]
				kit.text(control.label, 80, y + 10, 13)
				_button(kit, 53000 + index * 32 + c, control.shown, Rect2(560, y, 260, 38), true, false, 12)
				y += 44
				if not control.help.is_empty():
					y = kit.paragraph(control.help, 80, y - 4, 1100, 11, kit.MUTED) + 6
	return y

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif id == 46001:
		app.pick_file("Import a mod", FILTERS, false, "", func(file: String): _import(app, file))
	elif id == 46010:
		_save(app, "__template", "guy_template.zip", "Template saved.")
	elif id == 46011:
		_save(app, "__manual", "guy-fights-manual.md", "Manual saved.")
	elif id == 46012:
		app.go("maker", true, {"mods": self})
	elif id >= 53000 and id < 56200:
		_setting(app, id - 53000)
	elif id >= 46500 and id < 46700:
		var at := id - 46500
		if at < shown.size():
			var loaded := GuyExtras.load_theme(app.profile, GuyMods.theme_file(shown[at].id))
			message = loaded.message.replace(" loaded.", " is now the theme.") if loaded.ok else loaded.message.replace("Could not load theme", "Could not use the theme")
			app.changed()
	elif id >= 46100 and id < 46500:
		var index := (id - 46100) / 4
		if index >= shown.size():
			return
		var mod: Dictionary = shown[index]
		match (id - 46100) % 4:
			0:
				GuyMods.set_enabled(app.profile, mod.id, not mod.enabled)
				message = mod.name + (" disabled. Roster slots that used its Guys were cleared." if mod.enabled else " enabled.")
				confirm = -1
				app.mods_changed()
			1:
				_save(app, mod.id, mod.id + ".zip", mod.id + " exported.")
			3:
				app.go("credits", true, {"title": mod.name + " - data", "text": GuyMods.data(mod.id)})
			_:
				if confirm != index:
					confirm = index
				else:
					app.music.remove_under(GuyMods.music(mod.id).get("folder", ""))
					GuyMods.uninstall(app.profile, mod.id)
					confirm = -1
					message = mod.name + " uninstalled. Roster slots that used its Guys were cleared."
					app.mods_changed()

func _save(app: Node, what: String, suggested: String, done: String) -> void:
	var filters := ["*.md ; Manual"] if what == "__manual" else ["*.zip ; Mod"]
	app.pick_file("Save", filters, true, suggested, func(file: String):
		var problem := GuyMods.save_to(what, file)
		message = done if problem.is_empty() else "Export failed: " + problem)

func _setting(app: Node, at: int) -> void:
	var index := at / 32
	if index >= shown.size() or at % 32 >= shown[index].controls.size():
		return
	var mod: String = shown[index].id
	var c: Dictionary = shown[index].controls[at % 32]
	var apply := func(value):
		GuyMods.set_setting(mod, c.id, value)
		app.mods_changed()
	match c.type:
		"checkbox":
			apply.call(not c.value)
		"select":
			app.choose(c.label, Array(c.options), c.selected, apply)
		"number", "range":
			app.ask_number(c.label, c.value, c.low, c.high, apply)
		_:
			app.ask_text(c.label, c.value, "Type the new value.", apply, 100)

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step, 0, most)

func show_focus(app: Node) -> void:
	var focus: int = app.kit.focus
	if rows.has(focus):
		offset = clampf(offset, rows[focus] - 700, rows[focus] - AREA.position.y - 8)
		offset = clampf(offset, 0, most)
