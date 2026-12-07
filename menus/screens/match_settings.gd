## Match Preparation in the Simulation (SimSettings.cpp): General, Guys, Match, Movement, Teams and Area, with Start.
extends RefCounted

const Rows := preload("res://menus/rows.gd")
const Mini := preload("res://menus/mini_player.gd")
const TABS := [[31104, "General"], [31105, "Guys"], [31100, "Match"], [31102, "Movement"], [31103, "Teams"], [31101, "Area"]]
const SIZES := ["Small", "Medium", "Large", "Advanced"]
const CAPTIONS := ["Left", "Right", "Third", "Fourth"]

var rows := Rows.new()
var tab := 31104
var lines: Array = []
var layouts: Array = []
var p: GuyProfile
var info := {}
var setup: GuyFightSetup    # opened from a Fight or Henchmen run: only the Match section
var area_status := ""       # what the last import or export said

func enter(app: Node, data: Dictionary) -> void:
	setup = data.get("setup")
	if setup != null:
		tab = 31100
	if data.get("tab", "") == "Guys":
		tab = 31105
	layouts = app.profile.layouts()

func resume(app: Node) -> void:
	layouts = app.profile.layouts()

# ---- Rows ------------------------------------------------------------------------------------------------------------
func _section(label: String) -> void:
	lines.append({"kind": "section", "label": label})

func _note(label: String) -> void:
	lines.append({"kind": "note", "label": label})

func _option(id: int, label: String, value: String, desc: String, enabled := true, flip := false, bar := {}) -> void:
	var row := {"kind": "option", "id": id, "label": label, "value": value, "desc": desc, "enabled": enabled, "flip": flip}
	if not bar.is_empty():
		row.bar = bar
	lines.append(row)

## A slider for a number between low and high, set in steps through `key` of the match.
func _slider(app: Node, key: String, now: float, low: float, high: float, step: float) -> Dictionary:
	return {"at": (now - low) / maxf(1e-9, high - low), "apply": func(at: float):
		var value := clampf(snappedf(low + at * (high - low), step), low, high)
		if not is_equal_approx(value, now):
			_change(app, key, roundi(value) if step >= 1.0 else value)}

func _action(id: int, label: String, desc: String, enabled := true) -> void:
	lines.append({"kind": "action", "id": id, "label": label, "desc": desc, "enabled": enabled})

static func _n(v: float) -> String:
	return str(int(v)) if v == floorf(v) else str(snappedf(v, 0.000001))

func _source(team: int, slot: int) -> int:
	return (0 if team < 2 else 20) + slot * 2 + team % 2

static func _team_slot(source: int) -> Vector2i:
	var base := source % 20
	return Vector2i(base % 2 + (2 if source >= 20 else 0), base / 2)

func _who(team: int, slot: int) -> String:
	return info.names[team] + (" %d" % (slot + 1) if info.counts[team] > 1 else "")

func _guy_name(app: Node, id: int) -> String:
	return app.kit.label(id) if id >= 0 else "None"

## [[team, slot, source, pick]] of the slots in use.
func _slots() -> Array:
	var out := []
	for team in info.teams:
		for slot in info.counts[team]:
			out.append([team, slot, _source(team, slot), p.get_pick(team, slot)])
	return out

func _guy_count() -> int:
	var total := 0
	for team in info.teams:
		var inside := 0
		for slot in info.counts[team]:
			if p.get_pick(team, slot) >= 0:
				inside += 1
		total += mini(inside, 1) if info.hp_mode and info.relay else inside
	return total

var app_ref: Node            # the app, for the sliders of rows built below

func _build(app: Node) -> String:
	app_ref = app
	lines = []
	if setup != null:
		return _fight_match()
	match tab:
		31104: return _general(app)
		31105: return _guys(app)
		31100: return _match_tab(app)
		31102: return _movement(app)
		31103: return _teams(app)
		_: return _area(app)

func _speed_rows(desc: String) -> void:
	_section("Match")
	if info.speed > 20:
		_note("A Match Speed above 20 can make the fight look far too fast.")
	_option(31007, "Match Speed", _n(info.speed) + " x", desc)

func _timer_enable(short: bool) -> bool:
	var timer: bool = info.timer or not info.hp_mode
	if info.hp_mode:
		_option(31000, "Enable timer", "On" if info.timer else "Off", "Ends the match after a set time. % Mode always uses a timer.", true, true)
	else:
		_note("% matches always use a timer. The team with the lower average % wins when it runs out.")
	_option(31001, "Duration", _n(info.timer_duration) + " seconds", "How long the timer runs." if short else "How long the timer runs. The timer pauses with the battle and does not scale with Match Speed.", timer)
	return timer

func _mode_rows(app: Node) -> void:
	_option(32000, "Game Mode", "Normal" if info.hp_mode else "% Mode", "Normal removes HP until a Guy is defeated. % Mode adds damage as percentage points, and the timer decides the winner.")
	_option(32001, "Rules", "Balanced (Recommended)" if info.balanced else "Classic", "Classic uses the original numbers. Balanced evens out Guys that were too strong or too weak. Reset the match to change it.")

func _general(app: Node) -> String:
	_speed_rows("How fast the whole match runs. 1 is normal speed. The timer, healing and poses keep their own pace.")
	_mode_rows(app)
	_timer_enable(true)
	_section("Guys")
	var total := 0
	var computers := 0
	for s in _slots():
		if s[3] < 0:
			continue
		total += 1
		if p.get_slot(s[0], s[1]).type == 1:
			computers += 1
	_option(35000, "All Guys move as", "No Guys yet" if total == 0 else ("Ricochet" if computers == 0 else ("AI" if computers == total else "Mixed")), "Ricochet bounces every Guy around the arena. AI makes every Guy chase and fight. Press to switch them all; the Movement section sets each Guy on its own.", total > 0)
	_section("Teams")
	_team_rows()
	_section("Area")
	_option(35001, "Layout", info.area_name, "The arena layout. Press to open the Area section and choose another one.")
	_size_row()
	return "The most important options from every section. The sections on the left hold the rest."

func _same_counts() -> bool:
	for team in info.teams:
		if info.counts[team] != info.counts[0]:
			return false
	return true

func _preset(count: int) -> String:
	var out := str(count)
	for team in range(1, info.teams):
		out += "v%d" % count
	return out

func _team_rows() -> void:
	_option(30000, "Number of teams", "%d teams" % info.teams, "From two to four teams.")
	_option(30001, "Team size preset", _preset(info.counts[0]) if _same_counts() else "Custom", "Gives every team the same number of Guys.")
	var desc := "One at a time sends in the next teammate after a defeat. Everyone at once starts the whole lineup together. % Mode has no knockouts, so it always plays as Everyone at once."
	if tab == 31103:
		desc += " Built-in attacks never hurt teammates."
	_option(30002, "Who fights", "One at a time (Default)" if info.hp_mode and info.relay else "Everyone at once", desc, info.hp_mode)

func _size_row() -> void:
	_option(34040, "Area size", "%s  x%.2f" % [SIZES[info.area_size], info.area_real], "How big the area is. The world grows, the Guys do not: Small is the normal size, Medium is 1.5 times, Large is 2 times, and Advanced lets you pick the scale.")

func _guys(app: Node) -> String:
	_section("Guys")
	var any := false
	for s in _slots():
		any = true
		_option(20000 + s[2], _who(s[0], s[1]), _guy_name(app, s[3]), "Choose which Guy this is, or None to leave the slot empty.")
		if s[3] >= 0:
			_action(21000 + s[2], "Edit " + _guy_name(app, s[3]), "Opens this Guy's stats and look for editing.")
	if not any:
		_note("There are no Guy slots. Add Guys to a team in the Teams section.")
	return "Choose the Guy in every slot and edit it. Teams, sizes and movement are in their own sections."

func _match_tab(app: Node) -> String:
	_speed_rows("How fast the whole match runs. 1 is normal speed. The timer, healing and poses keep their own pace.")
	_mode_rows(app)
	_option(32002, "Defensive counterplay", "On" if info.counterplay else "Off", "Lets some Guys defend, like Tennis Guy hitting things back. Each rule set remembers its own choice.", true, true)
	_section("Timer")
	var timer := _timer_enable(true)
	_action(31003, "Default (1 minute)", "Puts the timer back to one minute.", timer)
	_option(31002, "When time runs out", "Sudden Death" if info.sudden_death else "End the match", "What happens at zero in an HP match: the match ends, or Sudden Death starts.", info.hp_mode and info.timer)
	_section("Sudden Death")
	if not info.hp_mode:
		_option(31006, "Sudden Death if % is equal", "On" if info.tie_sudden else "Off", "In % Mode, a tie at timeout starts Sudden Death.", true, true)
	_option(31004, "Sudden Death damage", _n(info.timer_damage), "The damage every hit does while Sudden Death is on. It does not change any Guy's saved stats.")
	_action(31005, "Default (1000)", "Puts Sudden Death damage back to 1000.")
	return "Speed, game mode, rules and the timer for this match."

func _movement(app: Node) -> String:
	_section("Movement")
	var any := false
	for s in _slots():
		if s[3] < 0:
			continue
		any = true
		var slot: Dictionary = p.get_slot(s[0], s[1])
		_option(22000 + s[2], "%s: %s" % [_who(s[0], s[1]), _guy_name(app, s[3])], "AI" if slot.type == 1 else "Ricochet", "Ricochet bounces this Guy around the arena. AI makes it chase and fight. Choose the Guys themselves on the previous screen.")
		if slot.type == 1:
			_option(23000 + s[2], "      AI difficulty", ["Easy", "Medium", "Hard"][clampi(slot.ai_level, 1, 3) - 1], "How well this Guy plays when the AI moves it. Easy makes more mistakes and reacts slowly. Hard rarely wastes a move.")
	if not any:
		_note("No Guys are chosen yet. Choose them on the previous screen.")
	return "Pick how each Guy moves in a Simulation. Ricochet bounces around the arena. AI chases and fights."

func _teams(_app: Node) -> String:
	_section("Teams")
	_team_rows()
	for team in info.teams:
		var count: int = info.counts[team]
		_option(30010 + team, CAPTIONS[team] + " team size", "%d %s" % [count, "Guy" if count == 1 else "Guys"], "How many Guys this team has, from 1 to 10. Choose None for a slot to leave it empty.")
	if (not info.relay or not info.hp_mode) and Array(info.counts).slice(0, info.teams).any(func(c): return c > 3):
		_note("More than 3 Guys on a team fighting at once can crowd the arena. Try One at a time, or make the arena bigger.")
	for team in info.teams:
		_section(info.names[team])
		_option(26120 + team, "Name", info.names[team], "The name shown in the team's heading.")
		_action(26130 + team, "Default name", "Puts the name back to its default.")
		_option(26140 + team, "Color", "#" + (info.colors[team] as Color).to_html(false), "Sets the roster arrow and the team outline. It colors the team name when that option is on in Settings.")
		_action(26150 + team, "Default color", "Puts the color back to its default.")
		_action(26100 + team, "Reset this team", "Puts this team's name and color back to the defaults.")
	return "How many teams there are, how big they are, who fights at once, and each team's name and color."

func _chosen_layout() -> Dictionary:
	for l in layouts:
		if l.id == info.area:
			return l
	return layouts[0] if not layouts.is_empty() else {}

func _area(_app: Node) -> String:
	var guys := maxi(1, _guy_count())
	_section("Layout")
	var chosen := _chosen_layout()
	for i in layouts.size():
		var l: Dictionary = layouts[i]
		lines.append({"kind": "layout", "id": 34100 + i, "label": l.name, "layout": l, "guys": guys, "picked": l.id == chosen.get("id", ""),
			"desc": "The original box. Its width, height, terrain zones and starting positions are set below." if l.classic else "Choose this layout for the match. Its walls, zones and starting spots come with it."})
	var mine: bool = chosen.get("own", false)
	_action(34050, "Create New", "Opens the layout creator with an empty layout.")
	_action(34051, "Edit" if mine else "Edit a copy", "Opens the chosen layout in the creator." if mine else "Opens a copy of the chosen layout in the creator. Built-in layouts are never changed.")
	_action(34052, "Import", "Adds a layout from a file and chooses it.")
	_action(34053, "Export", "Saves the chosen layout to a file.")
	if not area_status.is_empty():
		_note(area_status)
	_section("Area size")
	_size_row()
	if info.area_size == 3:
		_option(34041, "Scale", "x%.2f" % info.area_advanced, "How many times bigger than normal the area is, from 0.5 to 3. A large layout cannot grow as far as a small one.", true, false, _slider(app_ref, "area_advanced", info.area_advanced, 0.5, minf(3.0, info.area_top), 0.05))
	_option(34020, "Scale Guys to fit everyone", "On" if info.auto_scale else "Off", "With Everyone at once, shrinks the Guys so each team's lineup fits. Off keeps the chosen sizes.", true, true)
	if not chosen.is_empty() and not chosen.classic:
		if chosen.capacity < guys:
			_note("This layout has room for %d Guys, but %d are playing. The plain box is used until they fit." % [chosen.capacity, guys])
	else:
		_section("Arena")
		_option(34030, "Width", "%d px" % info.width, "The plain box's width including its outline, from 360 to 2400.", true, false, _slider(app_ref, "width", info.width, 360, 2400, 1.0))
		_action(34032, "Default (600 px)", "Puts the width back to 600.")
		_option(34031, "Height", "%d px" % info.height, "The plain box's height including its outline, from 260 to 2400.", true, false, _slider(app_ref, "height", info.height, 260, 2400, 1.0))
		_action(34033, "Default (600 px)", "Puts the height back to 600.")
		if info.width > 600 or info.height > 600:
			_note("A bigger arena than 600 x 600 does not fit the screen at once. The Static camera shows all of it.")
	return "The arena, chosen the way Game Mode does it: a layout from the list and how big its area is. Walls, terrain zones and starting spots are made in the layout creator."

## The Match section as a Fight or a Henchmen run offers it (SimSettings.cpp).
func _fight_match() -> String:
	var fight := setup.info()
	var coop: bool = fight.coop
	_speed_rows("How fast the whole match runs. 1 is normal speed. The timer, healing and poses keep their own pace." + (" It also speeds up the Henchmen. Their health (50) and damage (50 to 115 per hit) do not change." if coop else ""))
	if coop:
		_option(32010, "Henchmen Spawn Type", "Waves" if fight.waves else "Keep Appearing (Default)", "Keep Appearing: Henchmen keep walking in from the sides of the area at random times, three on screen at most. Waves: Henchmen come in bigger and bigger waves, with a short break between them.", true, true)
		if not fight.waves:
			_option(32035, "Henchmen Amount", str(fight.limit) if fight.limit > 0 else "Endless (Default)", "Endless: Henchmen keep coming until every Guy is defeated. A number: that many Henchmen come in, and the Guys win when all of them are defeated. The presets are 10, 20 and 50; Custom is on the rules step.", true, true)
		_option(32036, "Henchmen Movement", "AI" if fight.henchmen_ai else "Ricochet (Default)", "Ricochet: Henchmen bounce around the area like Simulation Guys and hit whatever they run into. AI: Henchmen chase the Guys.", true, true)
		if fight.henchmen_ai:
			_option(32037, "      AI difficulty", ["Easy", "Medium (Default)", "Hard", "Expert"][clampi(fight.henchmen_level, 1, 4) - 1], "Easy: looks for the Guys only now and then and cannot find its way around walls. Medium: chases the nearest Guy around walls. Hard: also heads where the Guy is going. Expert: heads for the Guy with the least HP, and where that Guy is going.", true, true)
		_note("The Henchmen run has no timer and no Sudden Death.")
		return "Speed and the Henchmen Game Mode. The run has no timer: it ends when every Guy is defeated."
	var hp: bool = fight.hp_mode
	_option(32003, "HP Type", "Normal" if hp else "% Mode", "Normal removes HP until a Guy is defeated. % Mode adds damage as percentage points, and the timer decides the winner. Both are Game Modes.", true, true)
	_section("Timer")
	var timer: bool = info.timer or not hp
	if hp:
		_option(31000, "Enable timer", "On" if info.timer else "Off", "Ends the match after a set time. % Mode always uses a timer.", true, true)
	else:
		_note("% matches always use a timer. The team with the lower average % wins when it runs out.")
	_option(31001, "Duration", _n(info.timer_duration) + " seconds", "How long the timer runs. The timer pauses with the battle and does not scale with Match Speed.", timer)
	_action(31003, "Default (1 minute)", "Puts the timer back to one minute.", timer)
	_option(31002, "When time runs out", "Sudden Death" if info.sudden_death else "End the match", "What happens at zero in an HP match: the match ends (the team with more HP left wins, equal HP is a draw), or Sudden Death starts.", hp and info.timer)
	_section("Sudden Death")
	if not hp:
		_option(31006, "Sudden Death if % is equal", "On" if info.tie_sudden else "Off", "In % Mode, a tie at timeout starts Sudden Death.", true, true)
	_option(31004, "Sudden Death damage", _n(info.timer_damage), "The damage every hit does while Sudden Death is on. It does not change any Guy's saved stats.")
	_action(31005, "Default (1000)", "Puts Sudden Death damage back to 1000.")
	return "Speed, the timer and Sudden Death for this fight. The teams and who fights were chosen on the previous screen."

# ---- Drawing ---------------------------------------------------------------------------------------------------------
func draw(app: Node) -> void:
	p = app.profile
	info = p.get_match()
	var tab_text := _build(app)
	if setup != null:
		rows.draw(app, "Match Settings", "Close", [[31100, "Match"]], 31100, lines, tab_text, {"hints": [["Enter", "Select"], ["Esc", "Back"]]})
		return
	var options := {"start_id": 22, "start_enabled": _guy_count() > 0}
	if tab == 31101 or tab == 31104 or tab == 31105:
		options.preview = func(selected: Dictionary) -> float:
			var shown: Dictionary = selected.layout if selected.get("kind", "") == "layout" else _chosen_layout()
			if shown.is_empty():
				return 146.0
			var kit: RefCounted = app.kit
			kit.rounded(Rect2(904, 146, 320, 250), 8, kit.BORDER)
			kit.rounded(Rect2(906, 148, 316, 246), 6, Color.WHITE, false)
			Rows.draw_layout(kit, shown, Rect2(910, 152, 308, 238))
			kit.text("%d players · %d x %d tiles" % [shown.capacity, shown.width, shown.height], 912, 406, 12, kit.MUTED)
			return 440.0
	rows.draw(app, "Match Preparation", "Back", TABS, tab, lines, tab_text, options)
	Mini.draw(app, Rect2(824, 32, 336, 70))

func show_focus(app: Node) -> void:
	rows.show_focus(app)

func wheel(_app: Node, step: int) -> void:
	rows.wheel(step)

func tab_to(app: Node, id: int) -> void:
	tab = id
	rows.offset = 0
	app.kit.focus = 0

## Q / E and the controller's bumpers.
func change_section(app: Node, direction: int) -> void:
	if setup != null:
		return
	var at := 0
	for i in TABS.size():
		if TABS[i][0] == tab:
			at = i
	tab_to(app, TABS[posmod(at + direction, TABS.size())][0])

# ---- Presses ---------------------------------------------------------------------------------------------------------
func _change(app: Node, key: String, value) -> void:
	app.profile.set_match(key, value)
	app.changed()

func _set_slot(app: Node, source: int, key: String, value) -> void:
	var at := _team_slot(source)
	app.profile.set_slot(at.x, at.y, key, value)
	app.changed()

func press(app: Node, id: int) -> void:
	p = app.profile
	info = p.get_match()
	if setup != null and id >= 32000:
		var fight := setup.info()
		match id:
			32003:
				setup.set("hp_mode", not fight.hp_mode)
				_change(app, "hp_mode", not fight.hp_mode)
			32010:
				setup.set("waves", not fight.waves)
			32035:
				setup.set("limit", {0: 10, 10: 20, 20: 50}.get(fight.limit, 0))
			32036:
				setup.set("henchmen_ai", not fight.henchmen_ai)
			32037:
				setup.set("henchmen_level", 1 if fight.henchmen_level >= 4 else fight.henchmen_level + 1)
		app.changed()
	elif id == 99:
		app.back()
	elif id >= 31100 and id <= 31105:
		tab_to(app, id)
	elif id == 22:
		app.go("battle")
	elif id >= 20000 and id < 20040:
		var at := _team_slot(id - 20000)
		app.go("picker", true, {"team": at.x, "slot": at.y})
	elif id >= 21000 and id < 21040:
		var at := _team_slot(id - 21000)
		app.go("guy", true, {"team": at.x, "slot": at.y})
	elif id >= 22000 and id < 22040:
		var at := _team_slot(id - 22000)
		_set_slot(app, id - 22000, "type", 0 if p.get_slot(at.x, at.y).type == 1 else 1)
	elif id >= 23000 and id < 23040:
		var at := _team_slot(id - 23000)
		app.choose("AI difficulty", ["Easy", "Medium", "Hard"], p.get_slot(at.x, at.y).ai_level - 1, func(i): _set_slot(app, id - 23000, "ai_level", i + 1))
	elif id == 35000:
		var all_ai := true
		for s in _slots():
			if s[3] >= 0 and p.get_slot(s[0], s[1]).type != 1:
				all_ai = false
		for s in _slots():
			if s[3] >= 0:
				_set_slot(app, s[2], "type", 0 if all_ai else 1)
	elif id == 35001:
		tab_to(app, 31101)
	elif id == 31007:
		app.ask_number("Match Speed", info.speed, 0.1, 1000000, func(v): _change(app, "speed", v))
	elif id == 31001:
		app.ask_number("Duration (seconds)", info.timer_duration, 1, 86400, func(v): _change(app, "timer_duration", v))
	elif id == 31004:
		app.ask_number("Sudden Death damage", info.timer_damage, 1, 1000000, func(v): _change(app, "timer_damage", v))
	elif id == 31000:
		_change(app, "timer", not info.timer)
	elif id == 31006:
		_change(app, "tie_sudden", not info.tie_sudden)
	elif id == 31003:
		_change(app, "timer_duration", 60)
	elif id == 31005:
		_change(app, "timer_damage", 1000)
	elif id == 31002:
		app.choose("When time runs out", ["End the match", "Sudden Death"], int(info.sudden_death), func(i): _change(app, "sudden_death", i == 1))
	elif id == 32000:
		app.choose("Game Mode", ["Normal", "% Mode"], 0 if info.hp_mode else 1, func(i): _change(app, "hp_mode", i == 0))
	elif id == 32001:
		_change(app, "balanced", not info.balanced)
	elif id == 32002:
		_change(app, "counterplay", not info.counterplay)
	elif id == 30000:
		app.choose("Number of teams", ["2 teams", "3 teams", "4 teams"], info.teams - 2, func(i): _set_teams(app, i + 2))
	elif id == 30001:
		var options := []
		for n in range(1, 11):
			options.append(_preset(n) + (" (Default)" if n == 1 and info.teams == 2 else ""))
		app.choose("Team size preset", options, info.counts[0] - 1 if _same_counts() else -1, func(i):
			for team in 4:
				_change(app, "count%d" % team, i + 1))
	elif id == 30002:
		if info.hp_mode:
			app.choose("Who fights", ["One at a time (Default)", "Everyone at once"], 0 if info.relay else 1, func(i): _change(app, "relay", i == 0))
	elif id >= 30010 and id < 30014:
		var team := id - 30010
		var options := range(1, 11).map(func(n): return "%d %s" % [n, "Guy" if n == 1 else "Guys"])
		app.choose(CAPTIONS[team] + " team size", options, info.counts[team] - 1, func(i): _change(app, "count%d" % team, i + 1))
	elif id >= 26100 and id < 26104:
		_change(app, "reset_team", id - 26100)
	elif id >= 26120 and id < 26124:
		app.ask_text("Team name", info.names[id - 26120], "Type a team name (up to 40 characters).", func(v): _change(app, "name%d" % (id - 26120), v))
	elif id >= 26130 and id < 26134:
		_change(app, "name%d" % (id - 26130), "")
	elif id >= 26140 and id < 26144:
		var team := id - 26140
		app.ask_text("Team color", "#" + (info.colors[team] as Color).to_html(false), "Type a six-digit color, for example #279bea.", func(v):
			var hex: String = v.strip_edges().trim_prefix("#")
			if hex.length() == 6 and hex.is_valid_hex_number():
				_change(app, "color%d" % team, hex.hex_to_int()))
	elif id >= 26150 and id < 26154:
		_change(app, "color%d" % (id - 26150), null)
	elif id == 34050:
		area_status = ""
		app.open_creator("", 0, "simulation")
	elif id == 34051:
		area_status = ""
		var chosen := _chosen_layout()
		app.open_creator(chosen.id, 1 if chosen.own else 2, "simulation")
	elif id == 34052:
		app.pick_file("Import a layout", PackedStringArray(["*.json ; Area layout"]), false, "", func(file):
			var made: Dictionary = GuyCreator.import_file(app.profile, file)
			area_status = made.message
			layouts = app.profile.layouts()
			if made.ok:
				_change(app, "area", made.id))
	elif id == 34053:
		var chosen := _chosen_layout()
		app.pick_file("Export the layout", PackedStringArray(["*.json ; Area layout"]), true, chosen.name.validate_filename() + ".json", func(file):
			area_status = GuyCreator.export_layout(app.profile, chosen.id, file).message)
	elif id >= 34100 and id < 34300:
		if id - 34100 < layouts.size():
			_change(app, "area", layouts[id - 34100].id)
	elif id == 34040:
		app.choose("Area size", SIZES, info.area_size, func(i): _change(app, "area_size", i))
	elif id == 34041:
		app.ask_number("Area scale (x)", info.area_advanced, 0.5, minf(3.0, info.area_top), func(v): _change(app, "area_advanced", snappedf(v, 0.05)), true)
	elif id == 34020:
		_change(app, "auto_scale", not info.auto_scale)
	elif id == 34030:
		app.ask_number("Arena width (px)", info.width, 360, 2400, func(v): _change(app, "width", roundi(v)), true)
	elif id == 34031:
		app.ask_number("Arena height (px)", info.height, 260, 2400, func(v): _change(app, "height", roundi(v)), true)
	elif id == 34032:
		_change(app, "width", 600)
	elif id == 34033:
		_change(app, "height", 600)

## Teams that join with no Guys get one, as in the C++ game.
func _set_teams(app: Node, count: int) -> void:
	_change(app, "teams", count)
	if count < 3:
		return
	var usual := [5, 6, 11, 8]
	var now: Dictionary = app.profile.get_match()
	for team in count:
		var any := false
		for slot in now.counts[team]:
			any = any or app.profile.get_pick(team, slot) >= 0
		if not any:
			app.profile.set_pick(team, 0, usual[team])
	app.changed()
