## The main menu (MainMenu.cpp, mainMenu).
extends RefCounted

const Mini := preload("res://menus/mini_player.gd")

var backdrop := true
const ROW := ["Mods", "Guypedia", "Stats", "Changelog", "Credits", "Settings"]
const ROW_IDS := [4, 9502, 3, 5, 6, 2]

## The menu as it shows behind the windows that open over it.
func draw_behind(app: Node) -> void:
	var was: bool = app.kit.keyboard_focus
	var mouse: Vector2 = app.kit.mouse
	app.kit.keyboard_focus = false
	app.kit.mouse = Vector2(-1e9, -1e9)
	draw(app)
	app.kit.keyboard_focus = was
	app.kit.mouse = mouse

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.logo("GUY FIGHTS", 640, 22, 60)
	_tile(kit, 1, "Simulation", "Set up a fight and watch it play out.", Rect2(44, 100, 586, 480), 6, 35)
	_tile(kit, 9501, "Game", "Fight, take on the Challenges, or hold off waves of Henchmen.", Rect2(650, 100, 586, 480), 13, 10)
	for i in ROW.size():
		kit.button(ROW_IDS[i], ROW[i], Rect2(44 + i * 200, 600, 192, 58), true, false, 17)
	# a browser tab cannot be closed by the page: no Quit on the web
	if not OS.has_feature("web"):
		kit.button(9561, "Quit Game", Rect2(24, 728, 200, 48), true, false, 16)
	Mini.draw(app, Rect2(884, 706, 372, 70))
	_egg(app)
	if app.setting("autosaveEnabledInput") == false:
		kit.text("Autosave is off. Existing saves are kept; new changes are not saved.", 640, 782, 12, kit.MUTED, 0.5)

var egg_fade := 0.0
var egg_time := 0

## The egg waits left of the music player once you have it, and is only seen under the pointer or the focus.
func _egg(app: Node) -> void:
	var secret: Dictionary = app.pack_secret()
	if secret.is_empty() or not app.profile.get_secret().egg:
		return
	var kit: RefCounted = app.kit
	var r := Rect2(796, 682, 76, 96)
	var hot: bool = r.has_point(kit.mouse) or (kit.keyboard_focus and kit.focus == kit.buttons.size())
	kit.button(48010, "", r, true, false, 0)
	var now := Time.get_ticks_msec()
	var delta := minf(0.1, (now - egg_time) / 1000.0) if egg_time > 0 else 0.0
	egg_time = now
	egg_fade = move_toward(egg_fade, 1.0 if hot else 0.0, delta / 0.18)
	var s := minf(r.size.x / 268.0, r.size.y / 305.0)
	var size := Vector2(268, 305) * s
	kit.picture(secret.eggIcon, Rect2(r.position + (r.size - size) / 2, size), Color(1, 1, 1, egg_fade))

func _tile(kit: RefCounted, id: int, label: String, caption: String, r: Rect2, left: int, right: int) -> void:
	kit.button(id, "", r)
	var art := Rect2(r.position.x + 22, r.position.y + 18, r.size.x - 44, r.size.y - 118)
	kit.portrait(left, Rect2(art.position, Vector2(art.size.x / 2, art.size.y)))
	kit.portrait(right, Rect2(art.position + Vector2(art.size.x / 2, 0), Vector2(art.size.x / 2, art.size.y)))
	kit.text(label, r.position.x + r.size.x / 2, r.end.y - 90, 40, kit.INK, 0.5)
	kit.text(caption, r.position.x + r.size.x / 2, r.end.y - 38, 15, kit.MUTED, 0.5)

func press(app: Node, id: int) -> void:
	match id:
		1:
			if not app.maybe_secret():
				app.go("home")
		48010:
			app.take_egg()
		9501:
			app.go("game")
		9502:
			app.go("guypedia")
		2:
			app.go("settings")
		6:
			app.go("credits")
		9561:
			app.quit_game()
		4:
			app.go("mods")
		3:
			app.go("stats")
		5:
			app.go("changelog")

func cancel(app: Node) -> void:
	app.reset_to("title")
