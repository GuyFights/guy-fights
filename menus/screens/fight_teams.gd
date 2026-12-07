## Step 2: the teams and Game mode of a Fight (FightFlow.cpp, fightTeams), or the rules of a Henchmen run
## (HenchmenScreens.cpp, henchmenRules).
extends RefCounted

const TEAM_NAMES := ["Blue", "Red", "Green", "Purple"]
const TEAM_COLORS := [Color8(36, 89, 166), Color8(166, 49, 49), Color8(39, 131, 72), Color8(139, 65, 173)]
const GOOD := Color8(30, 120, 60)
const BAD := Color8(176, 32, 32)

var setup: GuyFightSetup

func enter(_app: Node, data: Dictionary) -> void:
	setup = data.setup

func _slot_card(app: Node, kit: RefCounted, info: Dictionary, i: int, y: float) -> void:
	var s: Dictionary = info.slots[i]
	kit.rounded(Rect2(430, y, 440, 76), 8, kit.BORDER)
	kit.rounded(Rect2(432, y + 2, 436, 72), 6, kit.WHITE)
	if s.guy >= 0:
		kit.portrait(s.guy, Rect2(440, y + 6, 64, 64))
	kit.text("Slot %d: %s" % [i + 1, app.kit.label(s.guy) if s.guy >= 0 else "?"], 516, y + 10, 17)
	var how: String = s.device.label if s.kind == 1 else ("Computer: " + s.difficulty_name if info.coop else "Computer")
	kit.text(how, 516, y + 38, 13, kit.MUTED)

func _frame(kit: RefCounted, title: String, step: String) -> void:
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text(title, 44, 34, 34)
	kit.text(step, 1236, 44, 16, kit.MUTED, 1.0)
	kit.line(Vector2(44, 92), Vector2(1236, 92), kit.DIVIDER)

func _foot(kit: RefCounted, info: Dictionary) -> void:
	var problems: PackedStringArray = info.problems
	kit.text(problems[0] if not problems.is_empty() else "Ready for the layout.", 640, 650, 16, BAD if not problems.is_empty() else GOOD, 0.5)
	kit.button(99, "Back", Rect2(40, 700, 180, 52), true, false, 18)
	kit.button(87090, "Next", Rect2(1040, 700, 200, 52), problems.is_empty(), false, 18)

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var info := setup.info()
	if info.coop:
		_henchmen(app, kit, info)
		return
	_frame(kit, "Teams and rules", "Step 2 of 3: Teams")
	var count: int = info.participants
	kit.text("Teams", 60, 116, 22)
	var labels := ["Free-for-all", "2 vs 2", "Custom teams"]
	for i in 3:
		kit.button(87500 + i, labels[i], Rect2(60, 156 + i * 74, 330, 60), i != 1 or count == 4, info.teams == i, 18)
	kit.paragraph(["Everyone fights for themselves. The last Guy standing wins.", "Slots in order: the first two Guys against the last two.", "Give each Guy a team color. Guys with the same color are on the same team."][info.teams], 60, 386, 330, 15, kit.MUTED, 1.4)
	if count != 4:
		kit.text("2 vs 2 needs exactly 4 Guys.", 60, 470, 14, kit.MUTED)
	kit.text("Who is on which team", 430, 116, 22)
	var y := 156.0
	for i in 4:
		var team: int = info.team_of[i]
		if team < 0:
			continue
		_slot_card(app, kit, info, i, y)
		var color: Color = TEAM_COLORS[team]
		if info.teams == 2:
			kit.button(87510 + i, TEAM_NAMES[team], Rect2(720, y + 14, 140, 48), true, false, 16)
			kit.rounded(Rect2(724, y + 18, 10, 40), 0, color, false)
		else:
			kit.rounded(Rect2(720, y + 14, 140, 48), 8, color, false)
			kit.text(TEAM_NAMES[team], 790, y + 26, 16, kit.WHITE, 0.5)
		y += 86
	kit.text("Presets", 910, 116, 22)
	kit.button(87520, "Normal" if info.hp_mode else "% Mode", Rect2(910, 156, 330, 60), true, false, 18)
	kit.paragraph("Normal: damage removes HP, and a Guy is defeated at 0." if info.hp_mode else "% Mode: damage adds percentage points. The timer decides the winner.", 910, 230, 330, 15, kit.MUTED, 1.4)
	kit.text("Who fights", 910, 300, 22)
	kit.button(87522, "One at a time (Default)" if info.effective_relay else "Everyone at once", Rect2(910, 340, 330, 60), info.hp_mode, false, 18)
	var who := "% Mode has no knockouts, so nobody can hand over to a teammate. Every Guy starts in the area together."
	if info.hp_mode:
		who = "When a Guy is defeated, the next Guy on that team walks in from the side. It only matters when a team has more than one Guy (2 vs 2 or Custom teams)." if info.relay else "Every Guy on every team starts in the area together."
	kit.paragraph(who, 910, 414, 330, 14, kit.MUTED, 1.4)
	kit.button(87521, "Match Settings", Rect2(910, 520, 330, 52), true, false, 16)
	kit.paragraph("Timer, victory screen, Match Speed and the other existing rules.", 910, 584, 330, 14, kit.MUTED, 1.4)
	_foot(kit, info)

func _henchmen(app: Node, kit: RefCounted, info: Dictionary) -> void:
	_frame(kit, "Henchmen rules", "Step 2 of 3: Rules")
	kit.text("Henchmen Spawn Type", 60, 116, 22)
	kit.button(32011, "Keep Appearing (Default)", Rect2(60, 156, 330, 52), true, not info.waves, 17)
	kit.button(32012, "Waves", Rect2(60, 216, 330, 52), true, info.waves, 18)
	kit.paragraph("Henchmen come in waves of more and more Henchmen, with a short break between waves. The best wave is recorded." if info.waves else "Henchmen keep walking in from the sides of the area at random times, three on screen at most, and a new one comes whenever one falls.", 60, 282, 330, 14, kit.MUTED, 1.4)
	kit.text("Henchmen Amount", 60, 404, 22)
	if info.waves:
		kit.paragraph("Waves have no limit: they keep coming until every Guy is defeated.", 60, 446, 330, 14, kit.MUTED, 1.4)
	else:
		var limit: int = info.limit
		var preset: bool = limit in [10, 20, 50]
		kit.button(32030, "Endless (Default)", Rect2(60, 446, 330, 48), true, limit == 0, 16)
		kit.button(32031, "10", Rect2(60, 502, 78, 48), true, limit == 10, 16)
		kit.button(32032, "20", Rect2(144, 502, 78, 48), true, limit == 20, 16)
		kit.button(32033, "50", Rect2(228, 502, 78, 48), true, limit == 50, 16)
		var custom: bool = limit > 0 and not preset
		kit.button(32034, "Custom %d" % limit if custom else "Custom", Rect2(312, 502, 78, 48), true, custom, 11 if custom else 15)
		kit.paragraph("Henchmen keep coming until every Guy is defeated. The most Henchmen defeated is recorded." if limit == 0 else "Exactly %d Henchmen come in, and the Guys win when all of them are defeated. Custom goes up to 500." % limit, 60, 562, 330, 14, kit.MUTED, 1.4)
	kit.text("The Guys", 430, 116, 22)
	var y := 156.0
	for i in 4:
		if info.slots[i].kind != 0:
			_slot_card(app, kit, info, i, y)
			y += 86
	kit.text("Match Settings", 910, 116, 22)
	kit.button(87521, "Match Settings", Rect2(910, 156, 330, 60), true, false, 17)
	kit.paragraph("Match Speed. The Henchmen run has no timer and no Sudden Death.", 910, 230, 330, 14, kit.MUTED, 1.4)
	kit.paragraph("A Henchman has 50 HP and hits for 50 to 115. The run ends when every Guy is defeated, or, in a Limited run, when every Henchman is.", 910, 330, 330, 14, kit.MUTED, 1.4)
	_foot(kit, info)

func _change(app: Node, key: String, value) -> void:
	setup.set(key, value)
	app.changed()

func press(app: Node, id: int) -> void:
	var info := setup.info()
	if id == 99:
		app.back()
	elif id == 87090:
		if info.problems.is_empty():
			app.go("layout_select", true, {"setup": setup})
	elif id >= 87500 and id < 87503:
		_change(app, "teams", id - 87500)
	elif id >= 87510 and id < 87514:
		setup.set_slot_team(id - 87510, (info.slots[id - 87510].team + 1) % 4)
		app.changed()
	elif id == 87520:
		_change(app, "hp_mode", not info.hp_mode)
	elif id == 87522 and info.hp_mode:
		_change(app, "relay", not info.relay)
	elif id == 87521:
		app.go("match", true, {"setup": setup})
	elif id == 32011 or id == 32012:
		_change(app, "waves", id == 32012)
	elif id >= 32030 and id <= 32033:
		_change(app, "limit", [0, 10, 20, 50][id - 32030])
	elif id == 32034:
		app.ask_number("Henchmen to defeat", info.limit if info.limit > 0 else 100, 1, 500, func(v): _change(app, "limit", roundi(v)))
