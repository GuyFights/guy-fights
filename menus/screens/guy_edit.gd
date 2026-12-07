## Customize Guy (GuyEdit.cpp): variant, HP, attack, size, movement speed and cooldowns of one slot.
extends RefCounted

var team := 0
var slot := 0
var guy := -1
var stats := {}
var setup: GuyFightSetup    # editing a Fight slot, otherwise a Simulation slot
var skin_status := ""

func enter(app: Node, data: Dictionary) -> void:
	team = data.get("team", 0)
	slot = data.get("slot", 0)
	setup = data.get("setup")
	if setup == null:
		guy = app.profile.get_pick(team, slot)
		stats = app.profile.get_slot(team, slot)
	else:
		var chosen: Dictionary = setup.info().slots[slot]
		guy = chosen.guy
		stats = chosen

static func _n(v: float) -> String:
	return str(int(v)) if v == floorf(v) else str(snappedf(v, 0.000001))

func _can_hp(app: Node) -> bool:
	var hp_mode: bool = app.profile.get_match().hp_mode if setup == null else setup.info().hp_mode
	return hp_mode and not app.kit.guy_data(guy).dummy

func draw(app: Node) -> void:
	if guy < 0:
		app.back()
		return
	var kit: RefCounted = app.kit
	var d: Dictionary = kit.guy_data(guy)
	var info: Dictionary = app.profile.get_match()
	var usual: Dictionary = GuyData.defaults(guy, info.balanced)
	kit.dim(115 / 255.0)
	kit.panel(Rect2(210, 24, 860, 752), 8)
	kit.text("Customize Guy", 250, 75, 24)
	kit.button(99, "Close", Rect2(966, 62, 64, 44), true, false, 14)
	kit.line(Vector2(234, 121), Vector2(1045, 121), kit.BORDER)
	kit.portrait(guy, Rect2(299, 138, 180, 210))
	kit.text(kit.label(guy), 389, 362, 20, kit.INK, 0.5)
	var variants: Array = d.variants
	var chosen: int = app.profile.get_variant(guy)
	kit.text("Variant", 568, 139, 16)
	kit.button(33020, variants[chosen - 1].name if chosen > 0 and chosen <= variants.size() else "Original", Rect2(791, 121, 254, 46), true, false, 14)
	kit.text("Only the Original variant is available for this Guy." if variants.is_empty() else "What each variant is: see this Guy in the Guypedia.", 568, 190, 13, kit.MUTED)
	kit.text("Skin", 568, 251, 16)
	var skins: Dictionary = GuySkins.info(app.profile, guy)
	var worn: int = skins.selected
	kit.button(33021, skins.names[worn] if worn >= 0 else "Default skin", Rect2(791, 235, 254, 46), true, false, 14)
	kit.button(33025, "Add skin (.pak or PNG)", Rect2(568, 293, 300, 44), true, false, 14)
	kit.button(33028, "Export skin (.pak)", Rect2(876, 293, 169, 44), worn >= 0, false, 13)
	if not skin_status.is_empty():
		kit.text(skin_status, 568, 342, 11, kit.MUTED)
	var can_hp := _can_hp(app)
	var rows := [
		["HP", 33001, "∞" if d.dummy else _n(usual.hp if stats.hp == null else stats.hp), 33003, can_hp, 365],
		["Attack", 33002, _n(usual.damage if stats.damage == null else stats.damage), 33004, usual.has_attack, 421],
		["Size (%)", 33022, _n(stats.size), 33026, true, 477],
		["Movement speed multiplier", 33023, _n(info.speed if stats.speed == null else stats.speed), 33027, true, 533]]
	for r in rows:
		kit.text(r[0], 568, r[5], 16)
		if r[1] == 33022:
			# the size runs from 10 to 200 percent: a slider under its name
			var track := Rect2(568, r[5] + 26, 280, 6)
			var at := clampf((float(stats.size) - 10.0) / 190.0, 0.0, 1.0)
			kit.rounded(track, 3, kit.DIVIDER)
			kit.rounded(Rect2(track.position, Vector2(track.size.x * at, 6)), 3, kit.INK)
			kit.rounded(Rect2(track.position.x + track.size.x * at - 6, track.position.y - 5, 12, 16), 4, kit.INK)
			app.bar(Rect2(558, track.position.y - 12, 300, 30), track, func(f: float): stats.size = roundf(10.0 + f * 190.0))
		kit.button(r[1], r[2], Rect2(864, r[5] - 16, 96, 44), r[4], false, 16)
		kit.button(r[3], "Default", Rect2(968, r[5] - 16, 77, 44), r[4], false, 14)
	kit.text("Disable attack cooldowns", 568, 588, 16)
	kit.button(33024, "On" if stats.no_cooldown else "Off", Rect2(968, 578, 77, 34), true, stats.no_cooldown, 14)
	kit.button(33005, "Reset values", Rect2(568, 629, 477, 44), true, false, 14)
	kit.button(33010, "Apply and choose", Rect2(826, 707, 219, 46), true, false, 18)

## A skin changed: the pictures are asked for again.
func _dressed(app: Node) -> void:
	app.kit.forget_guys()
	app.changed()

func press(app: Node, id: int) -> void:
	var info: Dictionary = app.profile.get_match()
	var usual: Dictionary = GuyData.defaults(guy, info.balanced)
	match id:
		99:
			app.back()
		33020:
			var variants: Array = app.kit.guy_data(guy).variants
			var options := ["Original"]
			for v in variants:
				options.append(v.name)
			app.choose("Variant", options, app.profile.get_variant(guy), func(i):
				app.profile.set_variant(guy, i)
				app.changed())
		33021:
			var skins: Dictionary = GuySkins.info(app.profile, guy)
			var options := ["Default skin"]
			options.append_array(Array(skins.names))
			if skins.selected >= 0:
				options.append("Remove this skin")
			app.choose("Skin", options, skins.selected + 1, func(i):
				# one past the last skin removes the chosen one
				GuySkins.choose(app.profile, guy, i)
				_dressed(app))
		33025:
			app.pick_files("Add a skin", PackedStringArray(["*.pak, *.png ; Skin package (.pak) or PNG images"]), func(files):
				skin_status = GuySkins.add(app.profile, guy, files)
				_dressed(app))
		33028:
			app.pick_file("Export the skin", PackedStringArray(["*.pak ; Skin package"]), true, GuySkins.export_name(app.profile, guy), func(file):
				skin_status = GuySkins.export_to(app.profile, guy, file))
		33001:
			app.ask_number("Starting HP", usual.hp if stats.hp == null else stats.hp, 1, 1000000, func(v): stats.hp = roundf(v))
		33002:
			app.ask_number("Default Attack", usual.damage if stats.damage == null else stats.damage, 0, 1000000, func(v): stats.damage = snappedf(v, 0.1))
		33022:
			app.ask_number("Size (%)", stats.size, 10, 200, func(v): stats.size = v, true)
		33023:
			app.ask_number("Movement speed multiplier", info.speed if stats.speed == null else stats.speed, 0.1, 1000, func(v): stats.speed = v)
		33003:
			stats.hp = null
		33004:
			stats.damage = null
		33026:
			stats.size = 100
		33027:
			stats.speed = null
		33024:
			stats.no_cooldown = not stats.no_cooldown
		33005:
			stats.hp = null
			stats.damage = null
			stats.speed = null
			stats.size = 100
			stats.no_cooldown = false
		33010:
			if setup == null:
				for key in ["hp", "damage", "speed", "size", "no_cooldown"]:
					app.profile.set_slot(team, slot, key, stats[key])
			else:
				setup.set_slot_edit(slot, stats)
			app.changed()
			app.back()
