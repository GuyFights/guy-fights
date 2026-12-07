## Create a Guy (GuyMaker.cpp): a form for a Guy's data and pictures. Saving imports it like any other mod.
extends RefCounted

const WARNING := Color8(150, 70, 10)
const AREA := Rect2(20, 92, 1240, 690)
const MOVES := ["Normal", "Drunk", "Stationary"]
const ATTACKS := ["Hurts on contact", "Throws projectiles", "No attack"]
## Button id -> label, key, lowest, highest.
const NUMBERS := {
	50001: ["HP", "hp", 1.0, 1000000.0], 50002: ["Attack damage", "damage", 0.0, 1000000.0], 50003: ["Width", "width", 8.0, 1000.0],
	50004: ["Height", "height", 8.0, 1000.0], 50005: ["Slowest speed", "speed_min", 0.0, 5000.0], 50006: ["Fastest speed", "speed_max", 0.0, 5000.0],
	50007: ["Seconds between throws", "interval", 0.05, 60.0], 50008: ["Projectile speed", "speed", 1.0, 5000.0], 50009: ["Projectile size", "size", 2.0, 400.0]}

var windowed := true
var backdrop := true
var mods: RefCounted       # the Mods screen, which shows what happened
var draft := {"name": "", "description": "", "hp": 1000.0, "damage": 100.0, "width": 126.4, "height": 162.4, "speed_min": 217.5, "speed_max": 285.0,
	"interval": 1.5, "speed": 600.0, "size": 24.0, "movement": 0, "attack": 0, "sprite": PackedByteArray(), "projectile": PackedByteArray()}
var names := {"sprite": "", "projectile": ""}
var status := ""
var offset := 0.0
var most := 0.0

func enter(_app: Node, data: Dictionary) -> void:
	mods = data.get("mods")

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Create a Guy", 44, 40, 24)
	kit.button(99, "Cancel", Rect2(1156, 32, 80, 44), true, false, 14)
	kit.clip(AREA)
	var rows := [["Name", 50100, draft.name if not draft.name.is_empty() else "Not set"],
		["Description", 50101, draft.description.left(48) if not draft.description.is_empty() else "Not set"]]
	for id in range(50001, 50007):
		rows.append([NUMBERS[id][0], id, _plain(draft[NUMBERS[id][1]])])
	rows.append(["Movement", 50010, MOVES[draft.movement]])
	rows.append(["Attack", 50011, ATTACKS[draft.attack]])
	if draft.attack == 1:
		for id in range(50007, 50010):
			rows.append([NUMBERS[id][0], id, _plain(draft[NUMBERS[id][1]])])
		rows.append(["Projectile image (PNG)", 50013, names.projectile if not draft.projectile.is_empty() else "Choose file"])
	rows.append(["Sprite (PNG)", 50012, names.sprite if not draft.sprite.is_empty() else "Choose file"])
	var y := 104.0 - offset
	for row in rows:
		kit.text(row[0], 44, y + 11, 14)
		kit.button(row[1], row[2], Rect2(300, y, 420, 40), true, false, 13)
		y += 48
	y += 8
	kit.button(50014, "Create Guy", Rect2(44, y, 240, 44), true, false, 14)
	y += 60
	if not status.is_empty():
		y = kit.paragraph(status, 44, y, 1150, 13, WARNING) + 8
	kit.clip(null)
	most = maxf(0.0, y + offset - 770)
	offset = clampf(offset, 0, most)

static func _plain(v: float) -> String:
	return str(int(v)) if v == floorf(v) else str(snappedf(v, 0.001))

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif NUMBERS.has(id):
		var n: Array = NUMBERS[id]
		app.ask_number(n[0], draft[n[1]], n[2], n[3], func(v): draft[n[1]] = v)
	elif id == 50100:
		app.ask_text("Name", draft.name, "Up to 80 characters.", func(v): draft.name = v.left(80), 80)
	elif id == 50101:
		app.ask_text("Description", draft.description, "What the Guypedia says about the Guy.", func(v): draft.description = v, 400)
	elif id == 50010:
		app.choose("Movement", MOVES, draft.movement, func(i): draft.movement = i)
	elif id == 50011:
		app.choose("Attack", ATTACKS, draft.attack, func(i): draft.attack = i)
	elif id == 50012 or id == 50013:
		var key := "sprite" if id == 50012 else "projectile"
		app.pick_file("Choose a PNG picture", ["*.png ; PNG images"], false, "", func(file: String): _picture(key, file))
	elif id == 50014:
		var done := GuyMods.create(app.profile, draft)
		if done.ok:
			app.mods_changed()
			if mods != null:
				mods.message = done.message
			app.back()
		else:
			status = done.message

func _picture(key: String, file: String) -> void:
	var opened := FileAccess.open(file, FileAccess.READ)
	if opened == null or opened.get_length() > 8 * 1024 * 1024:
		status = "Choose a PNG smaller than 8 MB."
		return
	var bytes := opened.get_buffer(opened.get_length())
	if bytes.size() < 8 or bytes.slice(0, 4) != PackedByteArray([0x89, 0x50, 0x4E, 0x47]):
		status = "That file is not a PNG image."
		return
	draft[key] = bytes
	names[key] = file.get_file()
	status = ""

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step, 0, most)
