## The Changelog (AchievementsScreen.cpp, changelogScreen): one block per version of Information/Changelog.txt.
extends "res://menus/article.gd"

var entries: Array = []      # {version, name, lines}
var selected := 0

func enter(app: Node, _data: Dictionary) -> void:
	var text := FileAccess.get_file_as_string("res://assets/UI/Information/Changelog.txt").replace("↗", "").replace("\r", "")
	var version := RegEx.create_from_string("^([0-9]+(?:\\.[0-9.]*)+) +[-—–] *(.*)$")
	entries = []
	for raw in text.split("\n"):
		var line: String = raw.rstrip(" ")
		var found := version.search(line)
		if found != null:
			entries.append({"version": found.get_string(1), "name": found.get_string(2).strip_edges(), "lines": []})
		elif not entries.is_empty() and not line.is_empty():
			entries.back().lines.append(line)
	# the changelog lines of an installed Guy pack, once its Guys are found, under their versions
	var own = app.pack_info("changelog", {})
	if app.profile.pack_unlocked() and own is Dictionary:
		for entry in entries:
			if own.get(entry.version) is Array:
				entry.lines.append_array(own[entry.version].map(func(line): return str(line)))

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	frame(app, "Changelog")
	if entries.is_empty():
		kit.text("The changelog could not be read.", 44, 130, 16, kit.MUTED)
		return
	selected = clampi(selected, 0, entries.size() - 1)
	var rows := [{"header": "Versions"}]
	for i in entries.size():
		rows.append({"id": 43000 + i, "label": entries[i].version, "sub": entries[i].name})
	list.draw(app, rows, 43000 + selected)
	var entry: Dictionary = entries[selected]
	kit.clip(BOX)
	var x := BOX.position.x
	var y := BOX.position.y + 4 - scroll
	kit.text("Version " + entry.version, x, y, 34)
	kit.line(Vector2(x, y + 50), Vector2(BOX.end.x - 12, y + 50), RULE)
	if not entry.name.is_empty():
		kit.text(entry.name, x, y + 58, 15, kit.MUTED)
	y += 92
	for line in entry.lines:
		var seen: bool = y > -300 and y < 800
		var is_heading: bool = line.length() <= 60 and not ". " in line and not line.right(1) in [".", ",", ";"]
		if is_heading:
			y += 10
			if seen:
				heading(kit, line, y, 20)
			y += 40
		else:
			if seen:
				kit.text("•", x + 4, y, 15, kit.MUTED)
			y = kit.paragraph(line, x + 24, y, BOX.size.x - 60, 15, kit.INK, 1.45, seen) + 8
	finish(app, y)

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif id >= 43000 and id < 43100:
		selected = id - 43000
		scroll = 0
