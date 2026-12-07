## Set Up Inputs: all four slots at once (JoinFlow.cpp, inputSetupScreen).
extends RefCounted

const Join := preload("res://menus/join.gd")
const Keys := preload("res://menus/keys.gd")

var setup: GuyFightSetup
var status := ""

func enter(_app: Node, data: Dictionary) -> void:
	setup = data.setup

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var info := setup.info()
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Set Up Inputs", 44, 34, 34)
	kit.line(Vector2(44, 92), Vector2(1236, 92), kit.DIVIDER)
	kit.text("Press anything on your input device.", 44, 124, 26)
	kit.rounded(Rect2(818, 112, 380, 64), 8, kit.BORDER)
	kit.rounded(Rect2(820, 114, 376, 60), 6, kit.PANEL)
	kit.paragraph("Keyboard, mouse, controller and touch all work. Tip: press a key and click the mouse to use Keyboard + Mouse together.", 834, 120, 350, 13, kit.MUTED, 1.3)
	var x0 := 640 - (4 * 270 + 3 * 40) / 2.0
	for i in 4:
		var s: Dictionary = info.slots[i]
		var x := x0 + i * 310
		var filled: bool = s.kind == 1
		kit.rounded(Rect2(x, 230, 270, 330), 10, kit.BORDER if filled else Color8(150, 168, 180))
		kit.rounded(Rect2(x + 3, 233, 264, 324), 8, kit.WHITE if filled else Color8(240, 246, 250), filled)
		if filled:
			Join.icon(kit, s.device.kind, Rect2(x + 30, 256, 210, 130), Color8(34, 60, 76))
			kit.text(s.device.name, x + 135, 406, 17, kit.INK, 0.5)
			kit.text("Slot %d" % (i + 1), x + 135, 436, 14, kit.MUTED, 0.5)
			kit.button(87950 + i, "Unassign", Rect2(x + 20, 470, 230, 38), true, false, 14)
			var other := _other(info, i)
			if other >= 0:
				kit.button(87960 + i, "Swap with slot %d" % (other + 1), Rect2(x + 20, 514, 230, 38), true, false, 13)
		else:
			kit.text(str(i + 1), x + 135, 316, 90, Color8(170, 186, 198), 0.5, "fact", 1.0, false)
			kit.text("Computer" if s.kind == 2 else "Empty", x + 135, 436, 18, Color8(120, 135, 146), 0.5, "fact", 1.0, false)
			kit.paragraph("This slot is a Computer. Remove it on the Guy select screen to give it a player." if s.kind == 2 else "Waiting for a device.", x + 22, 470, 226, 13, Color8(120, 135, 146), 1.3)
	if not status.is_empty():
		kit.text(status, 640, 596, 16, Color8(176, 32, 32) if "already" in status or "taken" in status else Color8(30, 120, 60), 0.5)
	kit.text("Press A, Z (or click Done) when you are ready.", 640, 640, 18, kit.MUTED, 0.5)
	kit.button(87990, "Done", Rect2(540, 684, 200, 56), true, false, 20)

static func _other(info: Dictionary, slot: int) -> int:
	for step in range(1, 4):
		var j := (slot + step) % 4
		if info.slots[j].kind == 1:
			return j
	return -1

func press(app: Node, id: int) -> void:
	if id == 99 or id == 87990:
		app.back()
	elif id >= 87950 and id < 87954:
		setup.leave(id - 87950)
		status = "Slot %d is open again." % (id - 87949)
		app.changed()
	elif id >= 87960 and id < 87964:
		var slot := id - 87960
		var other := _other(setup.info(), slot)
		if other >= 0 and setup.swap_devices(slot, other):
			status = "Slots %d and %d swapped inputs." % [slot + 1, other + 1]
			app.changed()

## A press on a device that no slot has yet starts the join for the next open slot; that press is the first step of it.
func input(app: Node, event: InputEvent) -> bool:
	var found := Join.signal_of(event, app.kit.mouse)
	if found.is_empty():
		return false
	var fresh := false
	match found.kind:
		Join.KEYBOARD:
			# Escape, Enter, Space and Tab still move through the screen.
			if found.key < 0 or found.key in [41, 40, 44, 43]:
				return false
			var values: PackedInt32Array = app.profile.get_bindings().values
			var first: int = setup.slot_of({"device": 1})
			var second: int = setup.slot_of({"device": 1, "arrow_keys": true, "zxc_keys": true})
			var scheme := -1
			if found.key in values.slice(11, 14):
				scheme = 1 if first >= 0 and second < 0 else 0
			elif found.key in values.slice(0, 4) or found.key in [20, 8, 21]:
				scheme = 0
			elif found.key in values.slice(4, 8) or found.key in values.slice(8, 11):
				scheme = 1
			fresh = first < 0 if scheme == 0 else (second < 0 if scheme == 1 else first < 0 or second < 0)
		Join.CONTROLLER:
			if found.back:
				return false
			fresh = setup.slot_of({"device": 4, "controller": found.pad}) < 0
		Join.MOUSE, Join.TOUCH:
			if app.kit.button_at(app.kit.mouse) != null:
				return false
			fresh = setup.slot_of({"device": 5 if found.kind == Join.TOUCH else 2}) < 0
		_:
			return false
	if not fresh:
		return false
	var slots: Array = setup.info().slots
	var slot := -1
	for i in 4:
		if slot < 0 and slots[i].kind == 0:
			slot = i
	if slot < 0:
		status = "All four slots are taken. Unassign one first."
		return true
	status = ""
	app.open_join(slot, setup, func(device):
		if setup.join_at(slot, device):
			status = "%s is now slot %d." % [device.label, slot + 1]
			app.changed()
		else:
			status = "That input is already used by another slot.")
	app.join.input(app, event)
	return true
