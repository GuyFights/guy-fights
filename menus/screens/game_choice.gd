## Game: Fight, Challenges or Henchmen (MainMenu.cpp, gameChoice).
extends RefCounted

const Mini := preload("res://menus/mini_player.gd")

var backdrop := true

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.logo("GAME", 640, 60, 64)
	_tile(kit, 9511, "Fight", "Choose a Guy for each side and fight.", Rect2(210, 210, 400, 170))
	_tile(kit, 9512, "Challenges", "Special fights with rules of their own.", Rect2(670, 210, 400, 170))
	_tile(kit, 9513, "Henchmen", "Up to four Guys together against waves of Henchmen.", Rect2(440, 440, 400, 170))
	kit.button(99, "Back", Rect2(24, 728, 160, 48), true, false, 16)
	Mini.draw(app, Rect2(884, 706, 372, 70))

func _tile(kit: RefCounted, id: int, label: String, caption: String, r: Rect2) -> void:
	kit.button(id, label, r, true, false, 34)
	kit.text(caption, r.position.x + r.size.x / 2, r.end.y + 14, 15, kit.WHITE, 0.5)

func press(app: Node, id: int) -> void:
	match id:
		99:
			app.back()
		9511:
			if not app.maybe_secret():
				app.go("fight_select", true, {"coop": false})
		9512:
			app.open_challenges()
		9513:
			if not app.maybe_secret():
				app.go("fight_select", true, {"coop": true})
