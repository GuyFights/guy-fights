## Step 1 of the Fight and of the Henchmen mode: four slots, joined by pressing a button on a device (FightFlow.cpp).
extends RefCounted

const Join := preload("res://menus/join.gd")
const Keys := preload("res://menus/keys.gd")
const GOOD := Color8(30, 120, 60)
const BAD := Color8(176, 32, 32)
## Q, E and R: the first player's actions when two share the keyboard. The game does not let them be changed.
const QER := [20, 8, 21]

var setup := GuyFightSetup.new()
var coop := false
var status := ""

func enter(app: Node, data: Dictionary) -> void:
	coop = data.get("coop", false)
	setup.open(app.profile, coop)

func resume(app: Node) -> void:
	setup.open(app.profile, coop)

static func guy_name(app: Node, id: int) -> String:
	return app.kit.label(id) if id >= 0 else "No Guy"

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var info := setup.info()
	var values: PackedInt32Array = app.profile.get_bindings().values
	var names := func(from: int, count: int) -> String:
		return " ".join(range(from, from + count).map(func(i): return Keys.key_name(values[i])))
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Henchmen" if coop else "Fight", 44, 34, 34)
	kit.text("Step 1 of 3: Guys", 1236, 44, 16, kit.MUTED, 1.0)
	if coop:
		kit.text(info.best_line, 330, 50, 13, kit.MUTED)
	var qer := " ".join(QER.map(func(k): return Keys.key_name(k)))
	kit.paragraph("Join: keyboard 1 with %s or %s, keyboard 2 with the arrow keys or %s (when two share the keyboard, the first uses %s and the second %s), a controller with its A button, or use a Join button (press a key and then click the mouse to use Keyboard + Mouse together). Leave: %s, %s, a controller's B button, or Leave." % [names.call(0, 4), names.call(11, 3), names.call(8, 3), qer, names.call(11, 3), Keys.key_name(values[13]), Keys.key_name(values[10])], 44, 102, 1192, 14, kit.MUTED, 1.35)
	for i in 4:
		var s: Dictionary = info.slots[i]
		var x := 36.0 + i * 306
		var base := 87000 + i * 10
		kit.rounded(Rect2(x, 156, 290, 470), 10, kit.BORDER)
		kit.rounded(Rect2(x + 2, 158, 286, 466), 8, kit.PANEL if s.kind == 0 else kit.WHITE)
		kit.text("Slot %d" % (i + 1), x + 16, 168, 18)
		kit.text(["Open", "Player", "Computer"][s.kind], x + 274, 170, 16, kit.MUTED if s.kind == 0 else kit.INK, 1.0)
		if s.kind == 0:
			kit.text("Open", x + 145, 286, 40, Color8(120, 135, 146), 0.5)
			kit.paragraph("Press a button on your keyboard or controller to join, or add a Computer.", x + 20, 352, 250, 15, kit.MUTED, 1.4)
			kit.button(base + 3, "Join", Rect2(x + 20, 456, 250, 48), true, false, 16)
			kit.button(base + 1, "Add Computer", Rect2(x + 20, 512, 250, 48), true, false, 16)
			continue
		if s.guy >= 0:
			kit.portrait(s.guy, Rect2(x + 40, 200, 210, 200))
		var label: String = guy_name(app, s.guy) + (" (Edited)" if s.edited else "")
		kit.text(label, x + 145, 410, 17 if s.edited else 20, kit.INK, 0.5)
		kit.text(s.device.label if s.kind == 1 else "Computer: " + s.difficulty_name, x + 145, 438, 14, kit.MUTED, 0.5)
		kit.button(base, "Change Guy", Rect2(x + 20, 466, 158, 44), true, false, 16)
		kit.button(base + 5, "Edit", Rect2(x + 186, 466, 84, 44), s.guy >= 0, false, 16)
		kit.button(base + 1, "Make Computer" if s.kind == 1 else "Remove", Rect2(x + 20, 518, 250, 44), true, false, 16)
		if s.kind == 1:
			kit.button(base + 2, "Leave", Rect2(x + 20, 570, 250, 44), true, false, 16)
		else:
			kit.button(base + 4, "Difficulty: " + s.difficulty_name, Rect2(x + 20, 570, 250, 44), true, false, 16)
	var problem: String = info.guy_problem
	if coop:
		kit.text("Everyone you add is on one team against the Henchmen. Computers play as Ricochet unless you give them a difficulty.", 640, 676, 14, kit.MUTED, 0.5)
	if not status.is_empty():
		kit.text(status, 640, 650, 16, GOOD if "joined" in status or "open again" in status else BAD, 0.5)
	elif not problem.is_empty():
		kit.text(problem, 640, 650, 16, kit.MUTED, 0.5)
	else:
		kit.text("%d Guys ready." % info.participants, 640, 650, 16, GOOD, 0.5)
	kit.button(99, "Back", Rect2(40, 700, 180, 52), true, false, 18)
	kit.button(87095, "Set Up Inputs", Rect2(480, 700, 320, 52), true, false, 18)
	kit.button(87090, "Next", Rect2(1040, 700, 200, 52), problem.is_empty(), false, 18)

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif id == 87095:
		app.go("input_setup", true, {"setup": setup})
	elif id == 87090:
		var problem: String = setup.info().guy_problem
		if problem.is_empty():
			status = ""
			app.go("fight_teams", true, {"setup": setup})
		else:
			status = problem
	elif id >= 87000 and id < 87040:
		var slot := (id - 87000) / 10
		var what := (id - 87000) % 10
		status = ""
		match what:
			0:
				app.go("picker", true, {"setup": setup, "slot": slot})
				return
			5:
				if setup.info().slots[slot].guy >= 0:
					app.go("guy", true, {"setup": setup, "slot": slot})
				return
			1:
				setup.set_computer(slot, setup.info().slots[slot].kind != 2)
			2:
				setup.leave(slot)
			4:
				setup.cycle_difficulty(slot)
			3:
				app.open_join(slot, setup, func(device):
					if setup.join_at(slot, device):
						status = "%s joined in slot %d." % [device.label, slot + 1]
						app.changed()
					else:
						status = "That input is already used by another slot.")
				return
		app.changed()

## A device's own keys join it (and its second action leaves) before they move through the menu.
func input(app: Node, event: InputEvent) -> bool:
	var device := {}
	var join := false
	var leave := false
	if event is InputEventKey and event.pressed and not event.echo:
		var key := Keys.scancode(event)
		var values: PackedInt32Array = app.profile.get_bindings().values
		var wasd := values.slice(0, 4)
		var arrows := values.slice(4, 8)
		var zxc := values.slice(8, 11)
		var jkl := values.slice(11, 14)
		var first_used: bool = setup.slot_of({"device": 1}) >= 0
		if key < 0:
			return false
		if key in wasd or key in QER:
			device = {"device": 1}
			join = true
			leave = key == QER[2]
		elif key in jkl:
			device = {"device": 1, "arrow_keys": first_used, "zxc_keys": first_used}
			join = true
			leave = key == jkl[2]
		elif key in arrows or key in zxc:
			device = {"device": 1, "arrow_keys": true, "zxc_keys": true}
			join = true
			leave = key == zxc[2]
		else:
			return false
	elif event is InputEventJoypadButton and event.pressed:
		device = {"device": 4, "controller": Join.pad_index(event.device)}
		if event.button_index == JOY_BUTTON_A:
			join = true
		elif event.button_index == JOY_BUTTON_B and setup.slot_of(device) >= 0:
			leave = true
		else:
			return false
	else:
		return false
	var slot := setup.slot_of(device)
	if leave and slot >= 0:
		setup.leave(slot)
		status = "Slot %d is open again." % (slot + 1)
		app.changed()
		return true
	if join:
		if slot >= 0:
			# A joined player's own keys do not move the menu; a controller's A still confirms.
			return event is InputEventKey
		var joined := setup.join(device)
		if joined >= 0:
			status = "%s joined in slot %d." % [setup.info().slots[joined].device.label, joined + 1]
			app.changed()
		else:
			status = "All four slots are taken."
		return true
	return false
