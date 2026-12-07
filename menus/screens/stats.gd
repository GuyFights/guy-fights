## Stats and Achievements (AchievementsScreen.cpp, achievementsScreen).
extends "res://menus/article.gd"

const SECTIONS := ["Overview", "Fights", "Results", "Time", "Guys"]
const SUBTITLES := ["Your progress at a glance", "Every fight that was started", "How the first player did", "How long the fights lasted", "Which Guys you played"]
const MONTHS := ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]

var selected := 200      # 200 + a section, or an achievement's index

static func whole(n: int) -> String:
	var digits := str(n)
	var out := ""
	for i in digits.length():
		if i > 0 and (digits.length() - i) % 3 == 0:
			out += ","
		out += digits[i]
	return out

static func span(seconds: float) -> String:
	var total := int(seconds + 0.5)
	var h := total / 3600
	var m := total / 60 % 60
	var s := total % 60
	if h > 0:
		return "%dh %02dm %02ds" % [h, m, s]
	return "%dm %02ds" % [m, s] if m > 0 else "%ds" % s

static func date(ms: float, with_time := false) -> String:
	if ms <= 0:
		return "Not yet"
	var local: int = int(ms / 1000.0) + int(Time.get_time_zone_from_system().bias) * 60
	var d := Time.get_datetime_dict_from_unix_time(local)
	var out := "%02d %s %d" % [d.day, MONTHS[d.month - 1], d.year]
	return out + ", %02d:%02d" % [d.hour, d.minute] if with_time else out

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	var s := GuyStats.info(app.profile)
	frame(app, "Stats")
	var rows := [{"header": "Stats"}]
	for k in 5:
		rows.append({"id": 42200 + k, "label": SECTIONS[k]})
	rows.append({"header": "Achievements  %d / %d" % [s.unlocked, s.visible]})
	var chosen := {}
	for a in s.achievements:
		rows.append({"id": 42000 + a.index, "label": a.name, "mark": 1 if a.done else 2})
		if a.index == selected:
			chosen = a
	if selected < 200 and chosen.is_empty():
		selected = 200
	list.draw(app, rows, 42000 + selected)
	kit.clip(BOX)
	var x := BOX.position.x
	var top := BOX.position.y + 4 - scroll
	var title: String = SECTIONS[selected - 200] if selected >= 200 else chosen.name
	kit.text(title, x, top, 34)
	kit.line(Vector2(x, top + 50), Vector2(BOX.end.x - 12, top + 50), RULE)
	if selected >= 200:
		kit.text(SUBTITLES[selected - 200], x, top + 58, 13, kit.MUTED)
		finish(app, _page(app, kit, s, selected - 200, top + 92))
	else:
		kit.text("Unlocked" if chosen.done else "Not unlocked yet", x, top + 58, 13, Color8(5, 120, 153) if chosen.done else kit.MUTED)
		finish(app, _achievement(kit, chosen, top + 90))

func _page(app: Node, kit: RefCounted, s: Dictionary, page: int, from: float) -> float:
	var x := BOX.position.x
	var y := [from]
	var line := func(label: String, value: String):
		kit.text(label, x, y[0], 16, kit.MUTED)
		kit.text(value, BOX.end.x - 40, y[0], 16, kit.INK, 1.0)
		kit.line(Vector2(x, y[0] + 28), Vector2(BOX.end.x - 12, y[0] + 28), kit.DIVIDER)
		y[0] += 36
	var note := func(words: String):
		y[0] = kit.paragraph(words, x, y[0] + 4, BOX.size.x - 40, 14, kit.MUTED, 1.45) + 14
	var cards := func(three: Array):
		var width := (BOX.size.x - 12 - 28) / 3
		for i in 3:
			var r := Rect2(x + i * (width + 14), y[0], width, 92)
			kit.rounded(r, 6, kit.DIVIDER)
			kit.rounded(r.grow(-2), 5, kit.PANEL)
			kit.text(three[i][1], r.get_center().x, r.position.y + 14, 32, kit.INK, 0.5)
			kit.text(three[i][0], r.get_center().x, r.position.y + 60, 13, kit.MUTED, 0.5)
		y[0] += 112
	var rate: String = "%.1f%%" % s.win_rate if s.played > 0 else "No fights with a player yet"
	match page:
		0:
			cards.call([["Fights started", whole(s.started)], ["Won", whole(s.won)], ["Lost", whole(s.lost)]])
			line.call("Win rate", rate)
			line.call("Fights finished", whole(s.finished))
			line.call("Time in fights", span(s.seconds))
			line.call("Achievements", "%d of %d" % [s.unlocked, s.visible])
			line.call("Challenges completed", str(s.challenges_done))
			y[0] += 6
			note.call("These stats are kept in this version's own folder. Signing in and syncing are not in this version yet.")
		1:
			line.call("Fights started", whole(s.started))
			line.call("With a player (Game Mode)", whole(s.fights))
			line.call("Simulations", whole(s.simulations))
			line.call("Finished", whole(s.finished))
			line.call("Not finished", whole(maxi(0, s.started - s.finished)))
			line.call("Sudden Death reached", whole(s.sudden_deaths))
			y[0] += 6
			note.call("A fight counts as started when its battle begins. A fight is finished when it ends with a winner or a draw; leaving early leaves it unfinished.")
		2:
			cards.call([["Won", whole(s.won)], ["Lost", whole(s.lost)], ["Draws", whole(s.drawn)]])
			line.call("Fights with a result", whole(s.played))
			line.call("Win rate", rate)
			line.call("Current win streak", whole(s.streak))
			line.call("Best win streak", whole(s.best_streak))
			y[0] += 6
			note.call("Wins and losses are counted for the first player: the first Guy a person controls. If that Guy's team wins it is a win, if another team wins it is a loss, and no winner is a draw. Simulations have no player, so they never count here.")
		3:
			line.call("Time in finished fights", span(s.seconds))
			line.call("Longest fight", span(s.longest) if s.longest > 0 else "None yet")
			line.call("Average fight", span(s.average) if s.finished > 0 else "None yet")
			line.call("Playing since", date(s.since))
			y[0] += 6
			note.call("Time counts the fight's own clock, so pausing does not add to it.")
		_:
			line.call("Most played Guy", "%s (%s)" % [s.favourite, whole(s.favourite_count)] if s.favourite_count > 0 else "None yet")
			if s.guys.is_empty():
				note.call("Play a fight with a controller, keyboard or touch to see which Guys you play most.")
			else:
				kit.text("Fights per Guy", x, y[0] + 4, 20)
				y[0] += 40
				for i in mini(12, s.guys.size()):
					line.call(s.guys[i].name, whole(s.guys[i].count))
	return y[0]

func _achievement(kit: RefCounted, a: Dictionary, from: float) -> float:
	var x := BOX.position.x
	var width := BOX.size.x - 40
	var y := heading(kit, "Description", from)
	y = kit.paragraph(a.description, x, y, width, 16) + 22
	y = heading(kit, "Progress", y) + 4
	kit.text("Done" if a.done else "%d / %d" % [a.value, a.max], x, y, 16)
	y += 30
	kit.rounded(Rect2(x, y, width, 12), 5, Color8(176, 196, 208), false)
	kit.rounded(Rect2(x, y, width * clampf(float(a.value) / a.max, 0.0, 1.0), 12), 5, Color8(5, 120, 153), false)
	y += 34
	if a.done and a.when > 0:
		y = heading(kit, "Unlocked on", y)
		kit.text(date(a.when, true), x, y, 16)
		y += 40
	return y

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif id >= 42000 and id < 42300:
		selected = id - 42000
		scroll = 0
