## A match: a Simulation, a Fight or a Henchmen run. The heading, the arena, the countdown, the players' input, Pause,
## the pause card and the result (Frontend::battlePresentation, MatchHeading.cpp, PauseMenu.cpp, Results.cpp,
## HenchmenScreens.cpp).
extends RefCounted

const Arena := preload("res://menus/arena.gd")
const Join := preload("res://menus/join.gd")
const Keys := preload("res://menus/keys.gd")
const Mini := preload("res://menus/mini_player.gd")
const Touch := preload("res://menus/touch.gd")
const STEP := 1.0 / 120.0
const TEAM_COLORS := [Color8(36, 89, 166), Color8(166, 49, 49), Color8(39, 131, 72), Color8(139, 65, 173)]
var fill := false
var fight := GuyFight.new()
var setup: GuyFightSetup     # null in a Simulation
var snapshot := {}
var paused := false
var hidden := false
var pending := 0.0
var failed := ""
var info := {}               # teams, counts, names, colors
var picks := []              # per team: [[slot, Guy name]]
var countdown := 0.0
var fight_call := 0.0
var result_shown := false
var best := ""
var lost := []               # players whose controller left: {slot, fighter, controller}
var challenge := {}          # {id, tier, assist} in a Challenge
var creator: GuyCreator      # in a test from the layout creator
var test := {}
var outcome := {}            # a finished Challenge's result
var view_frame := Rect2()    # where the arena is drawn, as the camera has it
var hud := {}
var touch := Touch.new()
var fast := false            # the Old battle UI: Speed Up (2x)
var ui_hidden := false       # the Old battle UI: Hide UI

func enter(app: Node, data: Dictionary) -> void:
	setup = data.get("setup")
	challenge = data.get("challenge", {})
	creator = data.get("creator")
	test = data.get("test", {})
	if not test.is_empty():
		fight = data.fight
		_teams_of_fight(app, test)
	elif not challenge.is_empty():
		fight = data.fight
		_teams_of_challenge(app)
		countdown = 3.0
	elif setup == null:
		var m: Dictionary = app.profile.get_match()
		info = {"teams": m.teams, "counts": Array(m.counts), "names": Array(m.names), "colors": Array(m.colors)}
		picks = []
		for team in info.teams:
			var names := []
			for slot in info.counts[team]:
				var id: int = app.profile.get_pick(team, slot)
				if id >= 0:
					names.append([slot, app.kit.label(id)])
			picks.append(names)
		if not fight.start_simulation(app.profile, Time.get_ticks_usec(), true):
			failed = fight.get_problem()
			return
	else:
		fight = data.fight
		_teams_of_fight(app, setup.info())
		countdown = 3.0
	snapshot = fight.snapshot()
	for file in fight.get_pictures():
		app.kit.pictures.request(file)

## You against one opponent, or against the Henchmen.
func _teams_of_challenge(app: Node) -> void:
	var d: Dictionary = GuyChallenges.info(app.profile, challenge.id, challenge.tier)
	var hero: String = app.kit.label(d.left)
	var foes := []
	if d.right >= 0:
		foes.append([0, app.kit.label(d.right)])
	else:
		for i in clampi(d.wave_groups * d.wave_size, 1, 10):
			foes.append([i, app.kit.label(d.henchman)])
	picks = [[[0, hero]], foes]
	var names := ["Left Team", "Right Team"] if d.right >= 0 else [hero, "Henchmen"]
	info = {"teams": 2, "counts": [1, foes.size()], "names": names, "colors": [TEAM_COLORS[0], TEAM_COLORS[1]]}

## A person controls a Guy in this match.
func _played() -> bool:
	return setup != null or not challenge.is_empty()

## The teams as the match was built from the setup: only the teams in use, in order, each keeping its color.
func _teams_of_fight(app: Node, chosen: Dictionary) -> void:
	var labels := []
	for t in chosen.team_of:
		if t >= 0 and not t in labels:
			labels.append(t)
	labels.sort()
	var count := maxi(2, labels.size())
	info = {"teams": count, "counts": [], "names": [], "colors": []}
	picks = []
	var usual := ["Left Team", "Right Team", "Third Team", "Fourth Team"]
	if count > 2:
		usual[0] = "First Team"
		usual[1] = "Second Team"
	for team in count:
		var names := []
		for i in 4:
			if team < labels.size() and chosen.team_of[i] == labels[team]:
				names.append([names.size(), app.kit.label(chosen.slots[i].guy)])
		picks.append(names)
		info.counts.append(maxi(1, names.size()))
		info.names.append(usual[team])
		info.colors.append(TEAM_COLORS[labels[team] if team < labels.size() else team])
	if chosen.coop:
		info.names[0] = "The Guys"
		info.names[1] = "Henchmen"

func process(app: Node, delta: float) -> void:
	if failed.is_empty() and fight.track(app.profile):
		app.changed()
	# the camera follows even while a countdown or a victory plays
	if not paused and snapshot.has("frame"):
		view_frame = fight.get_camera(app.profile, delta)
	# The match waits for its pictures, so that no Guy fights unseen.
	if paused or result_shown or not failed.is_empty() or app.kit.pictures.poll() > 0 and snapshot.get("time", 0.0) == 0.0:
		return
	fight_call = maxf(0.0, fight_call - delta)
	if countdown > 0:
		countdown -= minf(delta, 0.25)
		if countdown <= 0:
			countdown = 0.0
			fight_call = 0.8
			fight.begin()
		return
	if _played():
		_players(app)
	pending = minf(pending + delta * (2.0 if fast else 1.0), 0.25)
	var sounds := {}
	while pending >= STEP:
		pending -= STEP
		for key in fight.step():
			sounds[key] = true
		if fight.is_finished() and fight.snapshot().ready:
			pending = 0
			break
	for key in sounds:
		app.sound.play(app, key)
	snapshot = fight.snapshot()
	if snapshot.finished and snapshot.ready:
		if not challenge.is_empty():
			outcome = fight.finish_challenge(app.profile)
			if not outcome.is_empty():
				result_shown = true
				app.kit.focus = 0
				app.changed()
		elif setup == null and test.is_empty():
			var result := ("Time's up — " if snapshot.time_up else "") + _result()
			# the music hears of the finish before the match is left
			app.tick_music(0.0)
			app.reset_to("main")
			app.go("home", true, {"result": result, "snapshot": snapshot})
		else:
			result_shown = true
			app.kit.focus = 0
			if snapshot.has("henchmen"):
				best = fight.record_henchmen(app.profile)
				app.changed()

## Each player's device, read as the game reads it, for the steps that follow.
func _players(app: Node) -> void:
	var players: Array = fight.get_players()
	if players.is_empty():
		return
	fight.set_player_count(fight.get_fighter_count())
	var pads := []
	# Settings > Controls > Enable controller input off: controllers do not play
	for device in (Input.get_connected_joypads() if app.setting("controllerEnabled") != false else []):
		var held := PackedInt32Array()
		for i in Keys.PAD_BUTTONS.size():
			if Keys.PAD_BUTTONS[i] >= 0 and Input.is_joy_button_pressed(device, Keys.PAD_BUTTONS[i]):
				held.append(i)
		var triggers := Vector2(Input.get_joy_axis(device, JOY_AXIS_TRIGGER_LEFT), Input.get_joy_axis(device, JOY_AXIS_TRIGGER_RIGHT))
		if triggers.x > 0.5:
			held.append(6)
		if triggers.y > 0.5:
			held.append(7)
		pads.append({"buttons": held, "left": Vector2(Input.get_joy_axis(device, JOY_AXIS_LEFT_X), Input.get_joy_axis(device, JOY_AXIS_LEFT_Y)),
			"right": Vector2(Input.get_joy_axis(device, JOY_AXIS_RIGHT_X), Input.get_joy_axis(device, JOY_AXIS_RIGHT_Y)), "triggers": triggers})
	var keys := PackedInt32Array(app.keys_down.keys())
	var pointer = pointer_in_arena(app.kit.mouse)
	for p in players:
		var read: Dictionary = GuyInput.sample(app.profile, p, keys, app.mouse_buttons, pointer, pads, 1, p.position, touch.state(app))
		fight.set_input(p.fighter, read.move_x, read.move_y, read.aim_x, read.aim_y, read.buttons)

## A point on the screen in the arena's own coordinates.
func pointer_in_arena(at: Vector2) -> Vector2:
	var outer := view_frame if view_frame.size.x > 0 else frame(snapshot)
	var area: Rect2 = snapshot.area
	var s := outer.size.x / (area.size.x + 42.0)
	return area.position + (at - outer.position - Vector2(21, 21) * s) / s

func _result() -> String:
	if snapshot.empty:
		return "No Guys in the area"
	if snapshot.winner < 0:
		return "Draw"
	var team: int = snapshot.winner
	var many: bool = info.teams > 2
	for t in info.teams:
		many = many or info.counts[t] > 1
	if many:
		return "%s wins!" % info.names[team]
	var who: String = picks[team][0][1] if not picks[team].is_empty() else "None"
	return who + (" (Left) wins!" if team == 0 else " (Right) wins!")

func _fight_result() -> String:
	var message := ""
	if snapshot.winner < 0:
		message = "No Guys in the area." if snapshot.empty else "It is a draw."
	else:
		var team: int = snapshot.winner
		var names: String = ", ".join(picks[team].map(func(e): return e[1]))
		if picks[team].size() == 1:
			message = names + " wins!"
		else:
			message = info.names[team] + (" (%s)" % names if not picks[team].is_empty() else "") + " wins!"
	return "Time's up. " + message if snapshot.time_up else message

## Where the arena is: the frame the C++ game works out from the match's size and its heading.
static func frame(shot: Dictionary) -> Rect2:
	if shot.has("frame"):
		return shot.frame
	return Rect2(433.4, 133.3, 413.2, 413.2)

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	if not failed.is_empty():
		kit.text(failed, 640, 380, 20, kit.WHITE, 0.5)
		kit.button(204, "Back", Rect2(540, 430, 200, 48))
		return
	var area := view_frame if view_frame.size.x > 0 else frame(snapshot)
	hud = fight.get_hud(app.profile)
	# the arena shakes with heavy hits
	var shaken := area
	if snapshot.has("area"):
		shaken.position += snapshot.get("shake", Vector2.ZERO) * area.size.x / (snapshot.area.size.x + 42.0)
	Arena.draw(kit, snapshot, shaken, fight.get_displays(app.profile))
	_heading(kit, area)
	if snapshot.has("challenge"):
		_challenge_overlay(kit, area)
	if snapshot.has("henchmen"):
		_henchmen_overlay(kit, area)
	_timer(kit, area)
	if not snapshot.finished:
		_tp(kit, area)
		_weather(kit)
	if _played() and countdown <= 0:
		_abilities(app, kit)
	_ready_bars(kit, area)
	if kit.pictures.poll() > 0 and snapshot.get("time", 0.0) == 0.0:
		kit.outlined("Loading…", 640, area.get_center().y - 14, 24)
	elif countdown > 0 or fight_call > 0:
		_countdown(kit)
	if result_shown:
		kit.buttons = []
		if not challenge.is_empty():
			_challenge_result(app, kit)
		elif snapshot.has("henchmen"):
			_henchmen_result(kit)
		else:
			_fight_dialog(kit)
		return
	touch.draw(app, self)
	if _old_ui(app):
		_old_buttons(app)
		return
	if not paused:
		if countdown <= 0:
			_floating(app, 220, "Pause", placed(app, app.profile.get_buttons().pause, Vector2(95, 47)), 17)
		return
	_pause_card(app)

## A button placed by percent of the whole window, 10 in from its edges and always on it (BattleButtons.cpp).
static func placed(app: Node, percent: Vector2, size: Vector2) -> Rect2:
	var window: Rect2 = app.kit.window_rect()
	var room: Vector2 = (window.size - size - Vector2(20, 20)).max(Vector2.ZERO)
	return Rect2(window.position + Vector2(10, 10) + room * percent / 100.0, size)

## With Automatically hide UI, a battle button shows only under the pointer or the keyboard.
func _floating(app: Node, id: int, label: String, r: Rect2, font: int) -> void:
	var kit: RefCounted = app.kit
	var focused: bool = kit.keyboard_focus and kit.focus == kit.buttons.size()
	if app.setting("autoHideUiInput") != true or focused or r.has_point(kit.mouse):
		kit.button(id, label, r, true, false, font)
	else:
		kit.button(id, label, r, true, false, 0)

func _old_ui(app: Node) -> bool:
	return str(app.setting("battleUiInput")) == "old"

## The Old battle UI: Pause or Resume, Speed Up, Reset and Hide UI instead of the pause card.
func _old_buttons(app: Node) -> void:
	if countdown > 0:
		return
	var at: Dictionary = app.profile.get_buttons()
	if ui_hidden:
		_floating(app, 52102, "Show UI", placed(app, Vector2(0, 100), Vector2(120, 47)), 15)
		return
	var first := placed(app, at.pause, Vector2(253, 47))
	_floating(app, 220, "Resume" if paused else "Pause", Rect2(first.position, Vector2(95, 47)), 15)
	if not _played():
		_floating(app, 52101, "Normal Speed (1×)" if fast else "Speed Up (2×)", Rect2(first.position + Vector2(103, 0), Vector2(150, 47)), 14)
	_floating(app, 52100, "Reset", placed(app, at.reset, Vector2(95, 47)), 15)
	_floating(app, 52102, "Hide UI", placed(app, Vector2(0, 100), Vector2(110, 47)), 14)

## The match clock as the videos show it, large inside the arena or small above it, with the Sudden Death line.
func _timer(kit: RefCounted, area: Rect2) -> void:
	var t: Dictionary = hud.get("timer", {})
	if t.is_empty() or countdown > 0:
		return
	var s: float = frame(snapshot).size.x / (snapshot.area.size.x + 42.0)
	var at := area if t.follow else frame(snapshot)
	var x: float = at.get_center().x + t.shake.x * s
	var y: float = at.end.y - 21 * s - 99 * s if t.large else at.position.y - 52 * s
	y += t.shake.y * s
	var color := Color8(255, 48, 48) if t.urgent else Color.WHITE
	if t.large:
		var family: String = "black" if t.italic else ("bold" if t.bold else "roboto")
		var o := 3 * s
		for dx in [-1, 0, 1]:
			for dy in [-1, 0, 1]:
				if dx != 0 or dy != 0:
					kit.text(t.value, x + dx * o, y + dy * o, 58, Color.BLACK, 0.5, family, s, false)
		kit.text(t.value, x, y, 58, color, 0.5, family, s, false)
	else:
		var family: String = "bold" if t.bold else "roboto"
		var width: float = (kit.measure(t.value, 30, family).x + 28) * s
		var box := Rect2(x - width / 2, y, width, 44 * s)
		kit.rounded(box, 4 * s, Color.BLACK, false)
		kit.rounded(box.grow(-3 * s), s, Color.WHITE, false)
		kit.text(t.value, x, y + 6 * s, 30, Color8(17, 17, 17), 0.5, family, s, false)
	if t.has("status"):
		var width: float = (kit.measure(t.status, 16).x + 24) * s
		var box := Rect2(x - width / 2, y - 44 * s if t.large else y + 52 * s, width, 36 * s)
		kit.rounded(box, 3, Color.WHITE, false)
		kit.text(t.status, x, box.position.y + 7 * s, 16, Color8(180, 30, 30) if t.sudden else Color8(17, 17, 17), 0.5, "fact", s, false)

## Weather Guy's report along the bottom of the screen.
func _weather(kit: RefCounted) -> void:
	if not hud.has("weather"):
		return
	var y: float = 650 + (1 - hud.weather.slide) * 150
	kit.rounded(Rect2(40, y, 230, 36), 6, Color8(210, 30, 30), false)
	kit.text("BREAKING NEWS", 54, y + 7, 20, Color.WHITE, 0.0, "fact", 1.0, false)
	kit.rounded(Rect2(40, y + 36, 1200, 70), 6, Color.WHITE, false)
	kit.rounded(Rect2(40, y + 36, 14, 70), 4, Color8(20, 60, 160), false)
	kit.text(hud.weather.caption, 74, y + 54, 32, Color8(20, 20, 20), 0.0, "fact", 1.0, false)

## A TP meter beside the arena for each team with a Guy of the installed Guy pack (its pictures are the pack's "tpMeter").
func _tp(kit: RefCounted, area: Rect2) -> void:
	var folder: String = kit.get_meta("pack_tp", "")
	if folder.is_empty():
		return
	for meter in hud.get("tp", []):
		var team: int = meter.team
		var scale: float = clampf(area.size.y / 430.0, 0.62, 1.0)
		var raw := 62 * scale
		var left: float = maxf(4.0, area.position.x - raw - 8) if team % 2 == 0 else minf(1280 - raw - 4, area.end.x + 8)
		var centre := Vector2(left + raw / 2, area.position.y + area.size.y * ((0.25 if team < 2 else 0.75) if meter.teams >= 3 else 0.5))
		var at := func(x: float, y: float) -> Vector2: return centre + Vector2(x - 31, y - 98) * scale
		var image := func(file: String, x: float, y: float, w: float, h: float, mirrored: bool):
			var texture: Texture2D = kit.pictures.texture(folder.path_join(file))
			if texture != null:
				kit.sprite(texture, Rect2(at.call(x, y), Vector2(w, h) * scale), Vector2.ZERO, 0, mirrored, Color.WHITE, Rect2(), false, true)
		image.call("tp-t.png", 1, 4, 25, 25 * 140.0 / 180.0, false)
		image.call("tp-p.png", 1, 35, 25, 25 * 140.0 / 180.0, false)
		var number: Vector2 = at.call(15.5, 78)
		kit.text(str(int(floorf(meter.value + 1e-9))), number.x, number.y, 22, Color.WHITE, 0.5, "dialogue", scale, false)
		image.call("tp-percent.png", 4, 108, 23, 23 * 172.0 / 134.0, false)
		var mirror: bool = team == 1
		image.call("tp-meter.png", 34, 0, 25, 196, mirror)
		# the orange fill rising from the bottom: a rounded top, a straight body and a pointed bottom
		var clip: float = 196.0 * (1.0 - meter.value / 100.0)
		var rows := []
		for y in range(5, 23):
			rows.append([26 - (y - 5) - 5, y, (y - 5) + 1, 1])
		rows.append([3, 23, 19, 151])
		for y in range(174, 192):
			rows.append([3, y, 18 - (y - 174), 1])
		for r in rows:
			var top: float = maxf(r[1], clip)
			var bottom: float = r[1] + r[3]
			if bottom <= top:
				continue
			var lx: float = 25 - (r[0] + r[2]) if mirror else r[0]
			var a: Vector2 = at.call(34.0 + lx, top)
			var b: Vector2 = at.call(34.0 + lx + r[2], bottom)
			kit.fill(Rect2(a.floor(), (b.ceil() - a.floor()).max(Vector2.ONE)), Color8(255, 160, 64))

## Whether each player's attack is ready, under their Guy, beside the arena or under it, as Settings say.
func _ready_bars(kit: RefCounted, area: Rect2) -> void:
	if hud.get("ready", []).is_empty() or paused or result_shown or countdown > 0:
		return
	var world: Rect2 = snapshot.area
	var s := area.size.x / (world.size.x + 42.0)
	var inner := area.grow(-21 * s)
	var side := [inner.position.y + 8, inner.position.y + 8]
	var below := 0
	for badge in hud.ready:
		var w: float = badge.width
		var h: float = badge.height
		var draw := func(x: float, y: float):
			kit.rounded(Rect2(x, y, w, h), 4, Color8(34, 34, 34, 230), false)
			kit.rounded(Rect2(x + 1.5, y + 1.5, w - 3, h - 3), 3, Color8(245, 251, 255, 235), false)
			kit.rounded(Rect2(x + 2, y + h - 6, (w - 4) * badge.progress, 4), 2, Color8(46, 125, 50) if badge.ready else Color8(214, 150, 30), false)
			kit.text(badge.text, x + w / 2, y + 3, 11, Color8(17, 17, 17), 0.5, "fact", 1.0, false)
		if hud.under_guy:
			var share: Vector2 = (badge.position - world.position) / world.size
			draw.call(inner.position.x + share.x * inner.size.x - w / 2, inner.position.y + share.y * inner.size.y + badge.body / world.size.y * inner.size.y / 2 + 4)
		if hud.beside:
			var n: int = badge.team % 2
			draw.call(inner.position.x - w - 14 if n == 0 else inner.end.x + 14, side[n])
			side[n] += h + 6
		if hud.under_arena:
			draw.call(inner.get_center().x - w / 2 + (w / 2 + 8 if below % 2 == 1 else -w / 2 - 8), inner.end.y + 14 + (below / 2) * (h + 6))
			below += 1

## Each player's abilities, their inputs and whether they are ready (AbilityHud.cpp), in the window's corners.
func _abilities(app: Node, kit: RefCounted) -> void:
	var number := 0
	for player in fight.get_abilities(app.profile):
		var corner := number % 4
		var height: float = 30 + player.rows.size() * 24 + 22
		var x := 1280.0 - 8 - 216 if corner % 2 == 1 else 8.0
		var y := 800.0 - height - 8 if corner >= 2 else 80.0
		kit.rounded(Rect2(x, y, 216, height), 5, Color8(34, 34, 34, 220), false)
		kit.rounded(Rect2(x + 2, y + 2, 212, height - 4), 3, Color8(245, 251, 255, 225), false)
		var ink := Color8(17, 17, 17)
		kit.text("Player %d · %s" % [number + 1, player.name], x + 10, y + 6, 12, ink, 0.0, "fact", 1.0, false)
		var row_y := y + 30
		for row in player.rows:
			kit.text(row.name, x + 10, row_y, 11, ink, 0.0, "fact", 1.0, false)
			kit.text(row.binding, x + 206, row_y + 12, 10, Color8(64, 83, 96), 1.0, "fact", 1.0, false)
			if player.status:
				kit.text(row.status, x + 10, row_y + 12, 10, Color8(46, 125, 50) if row.ready else Color8(170, 35, 35), 0.0, "fact", 1.0, false)
			row_y += 24
		kit.text("Start - Pause" if player.controller else "Esc / P - Pause", x + 10, row_y + 2, 10, ink, 0.0, "fact", 1.0, false)
		number += 1

## The treasure and the neutral fireworks (Challenges.cpp). No label strip along the arena: the goal is on the Challenge's card.
func _challenge_overlay(kit: RefCounted, frame_rect: Rect2) -> void:
	var c: Dictionary = snapshot.challenge
	var area: Rect2 = snapshot.area
	var s := frame_rect.size.x / (area.size.x + 42.0)
	var inner := Rect2(frame_rect.position + Vector2(21, 21) * s, area.size * s)
	var at := func(p: Vector2) -> Vector2: return inner.position + (p - area.position) * s
	if not c.overlay:
		return
	if c.has("treasure"):
		var p: Vector2 = at.call(c.treasure)
		var half := Vector2(14, 10) * s
		kit.rounded(Rect2(p - half, half * 2), 0, Color8(17, 17, 17), false)
		kit.rounded(Rect2(p - half + Vector2(1, 1), half * 2 - Vector2(2, 2)), 0, Color8(255, 218, 53), false)
		kit.fill(Rect2(p.x - half.x, p.y, half.x * 2, 1), Color8(17, 17, 17))
		kit.fill(Rect2(p - Vector2(2, 3) * s, Vector2(4, 7) * s), Color8(17, 17, 17))
	var size := int(maxf(12.0, inner.size.x * 0.022))
	for blast in c.blasts:
		var centre: Vector2 = at.call(blast.at)
		var radius: float = blast.radius * s
		var points := PackedVector2Array()
		for i in 48:
			points.append(centre + Vector2(cos(i * TAU / 48), sin(i * TAU / 48)) * radius)
		kit.polygon(points, Color(1, 1, 1, 0.07 if blast.warning else 0.65))
		for i in 48:
			# a warning is a dashed white circle
			if not blast.warning or i % 2 == 0:
				kit.line(points[i], points[(i + 1) % 48], Color.WHITE if blast.warning else Color8(17, 17, 17), 1.0, false)
		kit.outlined("Neutral firework", centre.x, centre.y - size * 0.6, size)

func _challenge_result(app: Node, kit: RefCounted) -> void:
	var r := outcome
	kit.dim(115 / 255.0)
	kit.rounded(Rect2(390, 100, 500, 600), 10, Color8(34, 34, 34))
	kit.rounded(Rect2(393, 103, 494, 594), 7, kit.WHITE)
	kit.text("Challenge Completed!" if r.won else "Challenge Failed", 414, 124, 24)
	kit.paragraph(r.message, 414, 164, 452, 16, kit.INK, 1.3)
	var stats := [["Time", r.time], ["Damage taken", r.taken], ["Damage dealt", r.dealt]]
	for i in 3:
		kit.text(stats[i][0], 414, 234 + i * 23, 14, kit.MUTED)
		kit.text(stats[i][1], 866, 234 + i * 23, 14, kit.INK, 1.0)
	var next_name: String = GuyChallenges.info(app.profile, GuyChallenges.next(app.profile, r.id, r.tier), r.tier).name
	var choices := [[37201, "Retry", 18], [37204, "Next Challenge: " + next_name, 15]]
	if r.offer_assist:
		choices.append([37205, "Retry with help (%s)" % r.assist_text, 15])
	if r.suggest_next:
		choices.append([37206, "Quick win! Try it on " + ["Easy", "Normal", "Hard", "Expert"][r.tier + 1], 15])
	if r.assist:
		choices.append([37207, "Retry without help", 15])
	choices.append_array([[37202, "Back to Challenge List", 16], [37203, "Main Menu", 16]])
	var y := 314.0
	for choice in choices:
		kit.button(choice[0], choice[1], Rect2(414, y, 452, 42), true, false, choice[2])
		y += 48

func _countdown(kit: RefCounted) -> void:
	var calling := countdown <= 0
	var word := "Fight!" if calling else str(int(ceil(countdown)))
	var into := 1 - fight_call / 0.8 if calling else 1 - (1.0 if countdown == floorf(countdown) else countdown - floorf(countdown))
	var size := int((150 if calling else 190) * (1.0 + (0.12 * into if calling else 0.25 * (1 - into))))
	if not calling:
		kit.dim(70 / 255.0)
	kit.logo(word, 640, 300, size, Color8(255, 226, 102) if calling else Color.WHITE)

func _pause_card(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.buttons = []
	kit.dim(92 / 255.0)
	if hidden:
		kit.text("Paused", 642, 22, 44, Color(0, 0, 0, 0.8), 0.5, "fact", 1.0, false)
		kit.text("Paused", 640, 20, 44, kit.WHITE, 0.5)
		return
	if not lost.is_empty():
		kit.rounded(Rect2(290, 30, 700, 150), 10, Color8(34, 34, 34), false)
		kit.rounded(Rect2(293, 33, 694, 144), 8, Color8(255, 246, 214), false)
		kit.text("Controller %d was disconnected (slot %d). The match is paused." % [lost[0].controller + 1, lost[0].slot + 1], 640, 50, 20, Color8(17, 17, 17), 0.5, "fact", 1.0, false)
		kit.text("Pick another input for the player, or reconnect the controller.", 640, 86, 15, Color8(64, 83, 96), 0.5, "fact", 1.0, false)
		for i in lost.size():
			kit.button(9900 + lost[i].slot, "Choose input for slot %d" % (lost[i].slot + 1), Rect2(320 + i * 320, 120, 300, 46), true, false, 15)
	var height := 24.0 + 44 + 78 + 4 * 46 + 3 * 10 + 22 + 38 + 24
	var y := floorf((800 - height) / 2)
	kit.rounded(Rect2(460, y, 360, height), 12, Color8(185, 203, 214))
	kit.rounded(Rect2(462, y + 2, 356, height - 4), 10, kit.SURFACE)
	kit.text("Paused", 484, y + 24, 24)
	Mini.draw(app, Rect2(484, y + 68, 312, 70))
	var at := y + 146
	for entry in [[203, "Resume"], [207, "Reset"], [204, "Quit to Challenge List" if not challenge.is_empty() else ("Quit to Match Prep" if setup == null and test.is_empty() else "Quit to Match Setup")], [9, "Quit to Title"]]:
		kit.button(entry[0], entry[1], Rect2(484, at, 312, 46), entry[0] != 203 or lost.is_empty(), false, 16)
		at += 56
	kit.button(208, "Hide pause screen", Rect2(626, at + 12, 170, 38), true, false, 13)

func _fight_dialog(kit: RefCounted) -> void:
	kit.dim(115 / 255.0)
	kit.rounded(Rect2(410, 210, 460, 380), 10, Color8(34, 34, 34))
	kit.rounded(Rect2(413, 213, 454, 374), 7, kit.WHITE)
	kit.text("Fight Over" if test.is_empty() else "Test Over", 434, 237, 24)
	kit.paragraph(_fight_result(), 434, 278, 412, 18, kit.INK, 1.3)
	if not test.is_empty():
		kit.button(37301, "Back to the Editor", Rect2(434, 330, 412, 46), true, false, 18)
		return
	var labels := ["Rematch", "Guys Set Up", "Teams and Rules", "Area Layout", "Main Menu"]
	for i in 5:
		kit.button(37300 + i, labels[i], Rect2(434, 330 + i * 50, 412, 42), true, false, 18 if i == 0 else 16)

static func _clock(seconds: float) -> String:
	return "%d:%02d" % [int(seconds) / 60, int(seconds) % 60]

func _henchmen_overlay(kit: RefCounted, area: Rect2) -> void:
	var h: Dictionary = snapshot.henchmen
	if countdown > 0:
		return
	var size := int(maxf(13.0, area.size.x * 0.035))
	var stats := ""
	if h.waves:
		stats = "Wave %d    Henchmen %d    Kills %d" % [maxi(1, h.wave), h.left, h.kills]
	elif h.limit > 0:
		stats = "Defeated %d / %d" % [h.kills, h.limit]
	else:
		stats = "Kills %d" % h.kills
	var y := area.end.y - 21 * area.size.x / 600.0 - size - 8
	kit.outlined(stats, area.get_center().x, y, size)
	kit.outlined(_clock(h.time), area.get_center().x, y - size * 2 - 4, size * 2)
	if h.waves:
		if h.call_out > 0:
			kit.outlined("WAVE %d" % h.wave, area.get_center().x, area.position.y + area.size.y * 0.28, int(maxf(22.0, area.size.x * 0.07)), Color8(255, 226, 120))
		elif h.counting:
			kit.outlined(("First wave in " if h.wave == 0 else "Next wave in ") + str(int(ceil(maxf(0.0, h.stage_time)))), area.get_center().x, area.position.y + area.size.y * 0.3, int(maxf(16.0, area.size.x * 0.04)))

func _henchmen_result(kit: RefCounted) -> void:
	var h: Dictionary = snapshot.henchmen
	kit.dim(150 / 255.0)
	kit.rounded(Rect2(330, 60, 620, 680), 10, Color8(34, 34, 34))
	kit.rounded(Rect2(333, 63, 614, 674), 7, kit.WHITE)
	kit.text("All Henchmen Defeated!" if h.cleared else "Henchmen Over", 640, 86, 34, kit.INK, 0.5)
	kit.text(best, 640, 128, 16, Color8(30, 120, 60), 0.5)
	var rows := []
	if h.waves:
		rows.append(["Wave reached", str(h.reached)])
	rows.append(["Henchmen defeated", "%d / %d" % [h.kills, h.limit] if not h.waves and h.limit > 0 else str(h.kills)])
	rows.append(["Time taken" if h.cleared else "Time survived", _clock(h.time)])
	for i in rows.size():
		kit.text(rows[i][0], 380, 168 + i * 30, 17, kit.MUTED)
		kit.text(rows[i][1], 900, 168 + i * 30, 17, kit.INK, 1.0)
	kit.line(Vector2(380, 268), Vector2(900, 268), kit.DIVIDER)
	kit.text("Each Guy", 380, 278, 17)
	kit.text("Defeated", 690, 282, 13, kit.MUTED, 1.0)
	kit.text("Damage dealt", 800, 282, 13, kit.MUTED, 1.0)
	kit.text("Damage taken", 900, 282, 13, kit.MUTED, 1.0)
	var y := 310.0
	for g in h.guys:
		kit.text(g.name, 380, y, 15)
		kit.text(str(g.kills), 690, y, 15, kit.INK, 1.0)
		kit.text(str(roundi(g.dealt)), 800, y, 15, kit.INK, 1.0)
		kit.text(str(roundi(g.taken)), 900, y, 15, kit.INK, 1.0)
		y += 30
	var buttons := [[37300, "Retry"], [37301, "Guys Set Up"], [37303, "Area Layout"], [37304, "Main Menu"]]
	for i in 4:
		kit.button(buttons[i][0], buttons[i][1], Rect2(440, 470 + i * 58, 400, 48), true, false, 18 if i == 0 else 16)

func _heading(kit: RefCounted, area: Rect2) -> void:
	var teams: int = info.teams
	if snapshot.has("henchmen"):
		var h: Dictionary = snapshot.henchmen
		var left: String = picks[0][0][1] if picks[0].size() == 1 else "%d Guys" % picks[0].size()
		_versus(kit, area, left, "%s Henchmen Guys" % (str(h.limit) if not h.waves and h.limit > 0 else "Endless"))
		return
	if teams == 2 and info.counts[0] == 1 and info.counts[1] == 1:
		var left: String = picks[0][0][1] if not picks[0].is_empty() else "None"
		var right: String = picks[1][0][1] if not picks[1].is_empty() else "None"
		_versus(kit, area, left, right)
		return
	_teams_heading(kit, area)

## "<left> vs" over the right side's name.
func _versus(kit: RefCounted, area: Rect2, left: String, right: String) -> void:
	var scale: float = snapshot.get("heading_scale", 1.0)
	var size := int(30 * scale * 413.2 / 600.0)
	var top: float = area.position.y - (snapshot.get("heading_height", 47.0) + 8.3) * scale
	kit.outlined(left + " vs", area.get_center().x, top, size)
	kit.outlined(right, area.get_center().x, top + 24 * scale, size)

## More than one Guy on a side, or more than two teams: each team's name and lineup above the arena (MatchHeading.cpp).
func _teams_heading(kit: RefCounted, area: Rect2) -> void:
	var scale: float = snapshot.get("heading_scale", 1.0)
	var size := scale * 413.2 / 600.0
	var top: float = area.position.y - (snapshot.get("heading_height", 47.0) + 8.3) * scale
	var columns: int = snapshot.get("heading_columns", 2)
	for team in info.teams:
		var x: float = 426 + (team % columns) * 428.0 / columns
		var y: float = 78 + (snapshot.get("heading_first_row", 0.0) + 10 if team / columns > 0 else 0.0)
		var at := Vector2(area.get_center().x + (x - 640) * scale, top + (y - 78) * scale)
		kit.outlined(info.names[team], at.x, at.y, int(30 * size), info.colors[team], 0.0)
		var line := 0
		for entry in picks[team]:
			var present := false
			var defeated := false
			for f in snapshot.get("fighters", []):
				if f.team == team and f.slot == entry[0]:
					present = f.hp > 0
					defeated = f.hp <= 0
			var row := at.y + (26.5 + line * 19) * scale
			kit.outlined(entry[1], at.x + 18 * scale, row, maxi(7, int(30 * size * 0.84)), Color8(153, 153, 153) if defeated else Color.WHITE, 0.0)
			if present:
				var corner := Vector2(at.x + 2 * scale, row + 5 * scale)
				kit.polygon(PackedVector2Array([corner, corner + Vector2(0, 10) * scale, corner + Vector2(8, 5) * scale]), info.colors[team])
			line += 1

func _pause(app: Node, on: bool) -> void:
	if on and (countdown > 0 or result_shown):
		return
	paused = on
	touch.release()
	hidden = on and app.setting("pauseScreenInput") == "minimal" and lost.is_empty()
	app.sound.pause(on)
	app.kit.focus = 0
	app.keys_down.clear()

func _leave(app: Node, chain: Array) -> void:
	app.sound.stop()
	app.open_chain(chain)

func press(app: Node, id: int) -> void:
	if id == 220 and _old_ui(app):
		_pause(app, not paused)
	elif id == 220:
		_pause(app, true)
	elif id == 52100:
		# Reset: back to where the match was set up
		press(app, 204)
	elif id == 52101:
		fast = not fast
	elif id == 52102:
		ui_hidden = not ui_hidden
	elif id == 203:
		_pause(app, false)
	elif id == 208:
		hidden = true
	elif id >= 9900 and id < 9904:
		_reassign(app, id - 9900)
	elif not challenge.is_empty():
		_challenge_press(app, id)
	elif not test.is_empty():
		# Every way out of a test leads back to the creator; Reset plays it again.
		if id == 207:
			app.sound.stop()
			failed = app.start_test(creator, true)
		elif id == 204 or id == 9 or id == 37301:
			app.sound.stop()
			app.back()
	elif setup == null:
		if id == 207 or id == 204:
			_leave(app, [["main"], ["home"]])
		elif id == 9:
			_leave(app, [["main"]])
	else:
		var chain := [["main"], ["game"], ["fight_select", {"coop": setup.info().coop}]]
		var data := {"setup": setup}
		if id == 207 or id == 37300:
			app.sound.stop()
			failed = app.start_fight(setup)
		elif id == 204 or id == 37301:
			_leave(app, chain)
		elif id == 37302:
			_leave(app, chain + [["fight_teams", data]])
		elif id == 37303:
			_leave(app, chain + [["fight_teams", data], ["layout_select", data]])
		elif id == 9 or id == 37304:
			_leave(app, [["main"]])

func _challenge_press(app: Node, id: int) -> void:
	var list := [["main"], ["game"], ["challenges", {"selected": challenge.id}]]
	var again := challenge.duplicate()
	match id:
		207, 37201:
			pass
		37204:
			again = {"id": GuyChallenges.next(app.profile, outcome.id, outcome.tier), "tier": outcome.tier, "assist": false}
		37205:
			if not outcome.offer_assist:
				return
			again.assist = true
		37206:
			if not outcome.suggest_next:
				return
			again = {"id": challenge.id, "tier": challenge.tier + 1, "assist": false}
		37207:
			if not outcome.assist:
				return
			again.assist = false
		204, 37202:
			_leave(app, list)
			return
		9, 37203:
			_leave(app, [["main"]])
			return
		_:
			return
	app.sound.stop()
	failed = app.start_challenge(again.id, again.tier, again.assist)

func cancel(app: Node) -> void:
	_pause(app, not paused)

func input(app: Node, event: InputEvent) -> bool:
	if touch.input(app, self, event):
		return true
	if paused and hidden and (event is InputEventKey or event is InputEventMouseButton or event is InputEventJoypadButton) and event.pressed:
		hidden = false
		return true
	if event is InputEventJoypadButton and event.pressed and event.button_index == JOY_BUTTON_START:
		_pause(app, not paused)
		return true
	# While the match is played, the players' keys and buttons are theirs: only Escape and Pause act on the menu.
	if not paused and not result_shown and _played():
		if event is InputEventKey:
			if event.pressed and not event.echo and event.physical_keycode == KEY_ESCAPE:
				_pause(app, true)
			return true
		if event is InputEventJoypadButton or event is InputEventJoypadMotion:
			return true
		if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_RIGHT:
			return true
	return false

## A controller was taken out during a Fight (Frontend::controllerRemoved): the match pauses, its player keeps the slot
## but needs another input, and the players on the controllers after it move down a number with them.
func pad_removed(app: Node, index: int) -> void:
	if setup == null or result_shown:
		return
	var missing := {}
	for p in fight.get_players():
		if p.device != 4:
			continue
		if p.controller == index:
			missing = {"fighter": p.fighter, "controller": index}
		elif p.controller > index:
			fight.set_device(p.fighter, {"device": 4, "controller": p.controller - 1})
	var slots: Array = setup.info().slots
	for i in 4:
		var s: Dictionary = slots[i]
		if s.kind != 1 or s.device.device != 4:
			continue
		if s.device.controller == index and not missing.is_empty():
			missing.slot = i
		elif s.device.controller > index:
			setup.join_at(i, {"device": 4, "controller": s.device.controller - 1})
	if not missing.has("slot"):
		return
	lost.append(missing)
	paused = true
	hidden = false
	app.sound.pause(true)
	app.kit.focus = 0

func _reassign(app: Node, slot: int) -> void:
	app.open_join(slot, setup, func(device):
		if setup.join_at(slot, device):
			for entry in lost:
				if entry.slot == slot:
					fight.set_device(entry.fighter, device)
			lost = lost.filter(func(e): return e.slot != slot)
			app.changed())

## The window lost focus: the match waits.
func focus_lost(app: Node) -> void:
	if not paused and app.shot_path.is_empty():
		_pause(app, true)
