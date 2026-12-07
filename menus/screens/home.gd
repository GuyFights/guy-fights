## The Simulation's home screen (Preparation.cpp, simHomeScreen): the arena, Quit and Settings in the window's corners,
## Change Guy and Edit for each side, Start and Match Settings.
extends RefCounted

const Arena := preload("res://menus/arena.gd")
const Mini := preload("res://menus/mini_player.gd")
var fill := false
var preview := GuyFight.new()
var seed_value := 0
var stale := true
var result := ""
var finished := {}     # the match that just ended, shown until the setup changes

func enter(_app: Node, data: Dictionary) -> void:
	result = data.get("result", "")
	finished = data.get("snapshot", {})
	seed_value = Time.get_ticks_usec()

func resume(_app: Node) -> void:
	stale = true
	finished = {}
	result = ""

func _refresh(app: Node) -> void:
	stale = false
	if preview.start_simulation(app.profile, seed_value, false):
		var files: PackedStringArray = preview.get_pictures()
		for file in files:
			app.kit.pictures.request(file)

func draw(app: Node) -> void:
	if stale:
		_refresh(app)
	var kit: RefCounted = app.kit
	var window: Rect2 = kit.window_rect()
	var corner = app.setting("versionCorner")
	var foot := 28.0 if app.setting("showVersionLabel") != false and (corner == "bottom-left" or corner == "bottom-right") else 12.0
	var panel := Rect2(window.position.x + 12, window.end.y - foot - 164, window.size.x - 24, 164)
	var room := Rect2(window.position.x + 12, window.position.y + 64, window.size.x - 24, panel.position.y - 12 - window.position.y - 64)
	var snapshot: Dictionary = finished if not finished.is_empty() else preview.snapshot()
	Arena.draw(kit, snapshot, Arena.fit(snapshot, room), preview.get_displays(app.profile))
	kit.button(9, "Quit", Rect2(window.position + Vector2(12, 12), Vector2(180, 44)), true, false, 15)
	kit.button(2, "Settings", Rect2(window.end.x - 192, window.position.y + 12, 180, 44), true, false, 15)
	if not result.is_empty():
		var width: float = minf(620.0, kit.measure(result, 16).x + 70)
		var banner := Rect2(window.get_center().x - width / 2, window.position.y + 12, width, 40)
		kit.rounded(banner, 4, Color.BLACK, false)
		kit.rounded(banner.grow(-3), 1, kit.WHITE)
		kit.text(result, banner.position.x + 16, banner.position.y + 10, 16)
		kit.button(26000, "x", Rect2(banner.end.x - 38, banner.position.y + 5, 30, 30), true, false, 14)
	kit.panel(panel, 10)
	var top := panel.position.y + 10
	var match_info: Dictionary = app.profile.get_match()
	var counts: PackedInt32Array = match_info.counts
	var teams: int = match_info.teams
	var simple := teams == 2 and counts[0] == 1 and counts[1] == 1
	var guys := 0
	for team in teams:
		guys += counts[team]
	for team in 2:
		var cx := panel.position.x + 194 if team == 0 else panel.end.x - 194
		if simple:
			var pick: int = app.profile.get_pick(team, 0)
			kit.text(kit.label(pick) if pick >= 0 else "None", cx, top, 20, kit.INK, 0.5)
			kit.button(20000 + team, "Change Guy", Rect2(cx - 170, top + 30, 340, 62), true, false, 18)
			kit.button(21000 + team, "Edit", Rect2(cx - 60, top + 100, 120, 44), pick >= 0, false, 16)
			continue
		if teams > 2 and team == 1:
			continue
		var label := "%s: %d %s" % [match_info.names[team], counts[team], "Guy" if counts[team] == 1 else "Guys"] if teams == 2 else "%d teams, %d Guys" % [teams, guys]
		kit.text(label, cx, top, 20, kit.INK, 0.5)
		kit.button(31112 if team == 0 else 31113, "Change Guys", Rect2(cx - 170, top + 30, 340, 62), true, false, 18)
	var centre := window.get_center().x
	kit.button(22, "Start", Rect2(centre - 170, top + 30, 340, 62), guys > 0, false, 20)
	kit.button(31110, "Match Settings", Rect2(centre - 170, top + 100, 340, 44), true, false, 16)
	Mini.draw(app, Rect2(952, 64, 304, 70))

func press(app: Node, id: int) -> void:
	if id == 9:
		if not app.maybe_secret():
			app.back()
	elif id == 2:
		app.go("settings")
	elif id == 26000:
		result = ""
	elif id == 22:
		result = ""
		app.go("battle")
	elif id == 31110:
		app.go("match")
	elif id == 31112 or id == 31113:
		app.go("match", true, {"tab": "Guys"})
	elif id >= 20000 and id < 20004:
		app.go("picker", true, {"team": id - 20000, "slot": 0})
	elif id >= 21000 and id < 21004:
		app.go("guy", true, {"team": id - 21000, "slot": 0})
