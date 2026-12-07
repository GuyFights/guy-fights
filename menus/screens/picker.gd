## Choose a Guy (GuyPicker.cpp): None and Random, then Classic, Special, the Guy pack's group, WIP and Mod Guys.
extends RefCounted

var team := 0
var slot := 0
var setup: GuyFightSetup    # choosing for a Fight slot, otherwise for the Simulation
var offset := 0.0
var most := 0.0
var rows := {}      # button index -> top of its row, to keep the focus in view

func enter(_app: Node, data: Dictionary) -> void:
	team = data.get("team", 0)
	slot = data.get("slot", 0)
	setup = data.get("setup")

func _ordered(app: Node) -> PackedInt32Array:
	var all := GuyExtras.guy_list(app.profile, false)
	if setup == null:
		return all
	# The Guys a Fight may offer (Frontend::fightPickable).
	return PackedInt32Array(Array(all).filter(func(id):
		var d: Dictionary = app.kit.guy_data(id)
		return d.available and not d.dummy and not d.summon and (not d.secret or app.profile.pack_unlocked()) and (d.name != "Suspicious Cactus" or app.profile.cactus_unlocked())))

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var selected: int = app.profile.get_pick(team, slot) if setup == null else setup.info().slots[slot].guy
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Choose a Guy" if setup == null else "Choose a Guy for Slot %d" % (slot + 1), 36, 42, 24)
	kit.button(99, "Close", Rect2(1180, 34, 64, 44), true, false, 14)
	kit.line(Vector2(20, 93), Vector2(1260, 93), kit.BORDER)
	var area := Rect2(24, 100, 1232, 678)
	kit.clip(area)
	rows = {}
	rows[kit.buttons.size()] = 108.0
	kit.button(300, "None", Rect2(34, 108 - offset, 601, 44), true, selected < 0, 14)
	rows[kit.buttons.size()] = 108.0
	kit.button(301, "Random", Rect2(645, 108 - offset, 601, 44), true, false, 14)
	var classic := []
	var special := []
	var group := []
	var wip := []
	var mods := []
	for id in _ordered(app):
		var d: Dictionary = kit.guy_data(id)
		if d.wip:
			wip.append(id)
		elif id == 4 or id == 39:
			special.append(id)
		elif d.pack or id == 44:
			group.append(id)
		elif d.mod:
			mods.append(id)
		elif id >= 5:
			classic.append(id)
	var cursor := 170.0
	for section in [["Classic Guys", classic], ["Special Guys", special], [str(app.pack_info("group", "Secret Guys")), group], ["WIP Guys", wip], ["Mod Guys", mods]]:
		var ids: Array = section[1]
		if ids.is_empty():
			continue
		kit.text(section[0], 34, cursor - offset, 18)
		for index in ids.size():
			var id: int = ids[index]
			var y: float = cursor + 32 + (index / 7) * 82
			var r := Rect2(34 + (index % 7) * (166.2857 + 8), y - offset, 166.2857, 74)
			rows[kit.buttons.size()] = y
			kit.button(1000 + id, "", r, true, selected == id, 14)
			if r.end.y > area.position.y and r.position.y < area.end.y:
				kit.portrait(id, Rect2(r.position + Vector2(9, 8), Vector2(54, 58)))
				kit.paragraph(kit.label(id), r.position.x + 71, r.position.y + 17, r.size.x - 76, 14, kit.INK, 1.25)
		cursor += 32 + ceilf(ids.size() / 7.0) * 82 + 18
	kit.clip(null)
	most = maxf(0.0, cursor - 778)
	offset = clampf(offset, 0, most)

func show_focus(app: Node) -> void:
	if rows.has(app.kit.focus):
		var y: float = rows[app.kit.focus]
		offset = clampf(offset, y + 74 - 770, y - 108)
		offset = clampf(offset, 0, most)

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step, 0, most)

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
		return
	var chosen := -1
	if id == 301:
		var choices := Array(_ordered(app)).filter(func(g): return not app.kit.guy_data(g).dummy)
		chosen = choices[randi() % choices.size()]
	elif id >= 1000:
		chosen = id - 1000
	elif id != 300:
		return
	if setup == null:
		app.profile.set_pick(team, slot, chosen)
	else:
		setup.set_guy(slot, chosen)
	app.changed()
	app.back()
