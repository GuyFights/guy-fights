## The secret encounter (from the C++ game). It belongs to an installed Guy pack: the pictures, sounds and lines are the
## pack's ("secret" in its mod.json), and without a pack there is no encounter.
extends RefCounted

enum { IDLE, MAN1, MAN2, CHOICE, RECEIVED, GONE, AFTER_EGG }
const TREE := 48001
const ADVANCE := 48002
const YES := 48003
const NO := 48004
const LEAVE := 48005

var fill := false
var state := IDLE
var talking := false
var full := ""
var typed := 0
var wait := 0.0           # seconds until the next letter
var flip := false
var since_blip := 1.0
var art := {}             # app.pack_secret(): tree, panel, blip, eggSound, eggIcon, lines

func enter(app: Node, _data: Dictionary) -> void:
	art = app.pack_secret()
	state = AFTER_EGG if app.profile.get_secret().egg else IDLE

static func _delay(c: String) -> float:
	if c == "\n":
		return 0.15
	if c in [".", "!", "?"]:
		return 0.145
	if c in [",", ";", ":"]:
		return 0.08
	if c in ["…", "—"]:
		return 0.115
	return 0.028

func process(app: Node, delta: float) -> void:
	since_blip += delta
	if not talking:
		return
	wait -= minf(delta, 0.1)
	while typed < full.length() and wait <= 0:
		var c := full[typed]
		typed += 1
		wait += _delay(c)
		if c != " " and c != "\n":
			flip = not flip
			if flip and since_blip >= 0.04:
				since_blip = 0.0
				app.sound.asset(app, art.get("blip", ""), 0.9)

func _show(app: Node, english: String, next: int) -> void:
	var value: String = app.kit.say(english)
	if not value.begins_with("*"):
		value = "* " + value
	full = value
	typed = 0
	wait = 0.07
	talking = true
	state = next
	app.kit.buttons = []

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(1.0)
	var tree := Rect2(640 - 106 * 1.25, 400 - 91 * 1.25, 212 * 1.25, 182 * 1.25)
	kit.button(TREE, "", tree, not talking, false, 0)
	kit.picture(art.get("tree", ""), tree)
	kit.button(LEAVE, "Back", Rect2(16, 16, 96, 40), true, false, 13)
	if not talking:
		return
	var panel := Rect2(183, 530, 914, 263)
	kit.button(ADVANCE, "", panel, state != CHOICE, false, 0)
	kit.picture(art.get("panel", ""), panel)
	if state != CHOICE:
		var shown := full.left(typed)
		var x := panel.position.x + panel.size.x * 0.091
		var y := panel.position.y + panel.size.y * 0.275
		var width := panel.size.x * (1 - 0.091 - 0.072)
		_lines(kit, shown, x + 2, y + 2, width, Color.BLACK)
		_lines(kit, shown, x, y, width, Color.WHITE)
		return
	var cy := panel.position.y + panel.size.y * 0.47
	var yes := Rect2(panel.position.x + panel.size.x * 0.103, cy - 30, 150, 60)
	var no := Rect2(panel.position.x + panel.size.x * (1 - 0.058) - 130, cy - 30, 130, 60)
	for entry in [[YES, _line("yes"), yes], [NO, _line("no"), no]]:
		var r: Rect2 = entry[2]
		var hot: bool = r.has_point(kit.mouse) or (kit.keyboard_focus and kit.focus == kit.buttons.size())
		kit.button(entry[0], "", r, true, false, 0)
		kit.text(entry[1], r.position.x + 19, r.position.y + 8, 42, Color.BLACK, 0.0, "dialogue", 1.0, false)
		kit.text(entry[1], r.position.x + 17, r.position.y + 6, 42, Color8(254, 253, 15) if hot else Color.WHITE, 0.0, "dialogue", 1.0, false)

## One of the pack's lines.
func _line(key: String) -> String:
	return str(art.get("lines", {}).get(key, ""))

## The dialogue's wrapped text (already translated).
func _lines(kit: RefCounted, s: String, x: float, y: float, width: float, color: Color) -> void:
	var line := ""
	for word in s.split(" ", false):
		var longer: String = word if line.is_empty() else line + " " + word
		if not line.is_empty() and kit.measure(longer, 30, "dialogue").x > width:
			kit.text(line, x, y, 30, color, 0.0, "dialogue", 1.0, false)
			y += 30 * 1.18
			line = word
		else:
			line = longer
	kit.text(line, x, y, 30, color, 0.0, "dialogue", 1.0, false)

func _leave(app: Node) -> void:
	app.secret_count = 0
	app.reset_to("title")

func press(app: Node, id: int) -> void:
	var egg: bool = app.profile.get_secret().egg
	if id == LEAVE:
		_leave(app)
	elif id == TREE:
		if talking:
			return
		_show(app, _line("treeAfter") if egg else _line("tree"), GONE if egg else MAN1)
	elif id == ADVANCE:
		if talking and typed < full.length():
			typed = full.length()
		elif state == MAN1:
			_show(app, _line("offer"), MAN2)
		elif state == MAN2:
			full = ""
			typed = 0
			state = CHOICE
			app.kit.buttons = []
		elif state == RECEIVED or state == GONE:
			talking = false
			state = AFTER_EGG if egg else IDLE
			app.kit.buttons = []
	elif state == CHOICE and id == NO:
		talking = false
		state = AFTER_EGG if egg else IDLE
		app.kit.buttons = []
	elif state == CHOICE and id == YES:
		app.profile.set_secret("egg", true)
		GuyStats.event(app.profile, "egg")
		app.changed()
		app.profile.save()
		_show(app, _line("received"), RECEIVED)

func cancel(app: Node) -> void:
	_leave(app)
