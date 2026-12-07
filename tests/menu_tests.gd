extends SceneTree
## The menus, driven headless: the app is opened on an empty profile folder, buttons are pressed by their ids, and what the
## player's files then hold is checked. Any script error fails the run.
##   godot --headless --path . --script res://tests/menu_tests.gd
const FOLDER := "user://menu-test"
## Buttons the sweep leaves alone: they leave the program (browser, quit) or read the C++ game's real folder.
const LEAVE_ALONE := [9551, 9561, 48900]
const CHEF := 10
const KNIGHT := 9

class Errors extends Logger:
	var found := PackedStringArray()
	func _log_error(function: String, file: String, line: int, code: String, rationale: String, _editor_notify: bool, error_type: int, _backtraces: Array) -> void:
		# The stand-in renderer of --headless is not safe to create textures on while pictures load on other threads, and
		# reports this now and then. It is not part of the game; a window uses a real renderer.
		if error_type != ERROR_TYPE_WARNING and not "rendering/dummy/" in file:
			found.append("%s:%d %s: %s %s" % [file, line, function, code, rationale])

var errors := Errors.new()
var app: Node
var folder := ""
var failures := PackedStringArray()
var checks := 0

func _init() -> void:
	OS.add_logger(errors)
	# the tests' Guy pack, found by the game as a pack in Mods beside it would be
	preload("res://tests/test_pack.gd").install()
	_run.call_deferred()

func check(ok: bool, message: String) -> void:
	checks += 1
	if not ok:
		failures.append(message)

func frames(count := 2) -> void:
	for i in count:
		await process_frame

func button(id: int):
	return app.kit.find(id)

## Presses a button that is on the screen and enabled.
func press(id: int) -> void:
	var b = button(id)
	check(b != null and b.enabled, "button %d is not there to press on '%s'" % [id, app.screen_name])
	if b != null and b.enabled:
		app.press(id)
	await frames()

func key(code: int, unicode := 0) -> void:
	var event := InputEventKey.new()
	event.physical_keycode = code
	event.keycode = code
	event.unicode = unicode
	event.pressed = true
	app._input(event)
	await frames()

func reread() -> GuyProfile:
	var profile := GuyProfile.new()
	profile.open(folder)
	return profile

func _empty(path: String) -> void:
	for sub in DirAccess.get_directories_at(path):
		_empty(path.path_join(sub))
		DirAccess.remove_absolute(path.path_join(sub))
	for file in DirAccess.get_files_at(path):
		DirAccess.remove_absolute(path.path_join(file))

func _run() -> void:
	if not ClassDB.class_exists("GuyProfile"):
		print("FAIL the extension is not loaded (build it first: tools/build.ps1)")
		quit(1)
		return
	folder = ProjectSettings.globalize_path(FOLDER)
	DirAccess.make_dir_recursive_absolute(folder)
	_empty(folder)
	app = load("res://menus/app.gd").new()
	app.profile_folder = folder
	root.add_child(app)
	await frames(3)
	# the secret encounter starts by chance: the other checks switch screens quickly
	app.secret_allowed = false
	# Nothing may leave this computer: if there is network code, stop before any other check runs.
	if not network_blocked():
		print("FAIL there is network code in the game: stopped")
		app.free()
		quit(1)
		return
	if want("menus"): await test_menus()
	if want("simulation"): await test_simulation()
	if want("match_settings"): await test_match_settings()
	if want("fight"): await test_fight()
	if want("game_fight"): await test_game_fight()
	if want("henchmen"): await test_henchmen()
	if want("challenges"): await test_challenges()
	if want("stats"): await test_stats()
	if want("mods"): await test_mods()
	if want("extras"): await test_extras()
	if want("layouts"): await test_layouts()
	if want("music"): await test_music()
	if want("skins"): await test_skins()
	if want("same_guys"): test_same_guys()
	if want("number_dialog"): await test_number_dialog()
	if want("row_sliders"): await test_row_sliders()
	if want("sudden_sound"): await test_sudden_sound()
	if want("languages"): await test_languages()
	if want("theme_pictures"): await test_theme_pictures()
	if want("idle"): await test_idle()
	if want("battle_buttons"): await test_battle_buttons()
	if want("touch"): await test_touch()
	if want("secret"): await test_secret()
	if want("no_pack"): await test_no_pack()
	if want("video"): await test_video()
	if want("settings"): await test_settings()
	if want("settings_wired"): await test_settings_wired()
	if want("shortcuts"): await test_shortcuts()
	if want("touch_scroll"): await test_touch_scroll()
	if want("sweep"): await sweep()
	app.sound.stop()
	app.free()
	_empty(folder)
	for error in errors.found:
		failures.append("script error: " + error)
	for failure in failures:
		print("FAIL ", failure)
	print("%d menu checks, %d failed" % [checks, failures.size()])
	quit(0 if failures.is_empty() and checks > 0 else 1)

## Asks for an address that cannot exist, and expects the game's own refusal.
## 1.0.0 has no online features: no script or extension source may use the engine's network classes or a web API.
func network_blocked() -> bool:
	var words := ["HTTPRequest", "HTTPClient", "StreamPeerTCP", "StreamPeerTLS", "PacketPeerUDP", "WebSocketPeer", "WebRTC", "TCPServer", "UDPServer", "ENetMultiplayerPeer",
		"winhttp", "WinHttp", "wininet", "InternetOpen", "URLDownloadToFile", "curl_easy", "getaddrinfo", "socket(", "JavaScriptBridge"]
	var found := []
	for dir in ["res://menus", "res://menus/screens", "res://extension", "res://sim/Shared", "res://sim/Assets/UI"]:
		_scan(dir, words, found)
	for hit in found:
		print("network code: ", hit)
	return found.is_empty()

func _scan(dir: String, words: Array, found: Array) -> void:
	for name in DirAccess.get_files_at(dir):
		if not (name.ends_with(".gd") or name.ends_with(".cpp") or name.ends_with(".hpp") or name.ends_with(".c")):
			continue
		var body := FileAccess.get_file_as_string(dir.path_join(name))
		for w in words:
			if w in body:
				found.append("%s: %s" % [dir.path_join(name), w])
	if dir.begins_with("res://sim/Shared") or dir == "res://extension":
		for sub in DirAccess.get_directories_at(dir):
			_scan(dir.path_join(sub), words, found)

func test_menus() -> void:
	check(app.screen_name == "title", "the game opens on the title card")
	await key(KEY_G)
	check(app.screen_name == "main", "any key leaves the title card")
	for id in [1, 9501, 9502, 4, 3, 5, 6, 2, 9561]:
		check(button(id) != null, "main menu button %d" % id)
	for entry in [[9501, "game"], [6, "credits"], [5, "changelog"], [3, "stats"], [9502, "guypedia"], [2, "settings"], [4, "mods"]]:
		await press(entry[0])
		check(app.screen_name == entry[1], "button %d opens %s" % [entry[0], entry[1]])
		app.cancel()
		await frames()
		check(app.screen_name == "main", "Escape returns from %s" % entry[1])
	await press(9561)
	check(not app.popup.is_empty(), "Quit Game asks first")
	app.cancel()
	await frames()
	check(app.popup.is_empty(), "Escape cancels quitting")
	app.cancel()
	await frames()
	check(app.screen_name == "title", "Escape on the main menu returns to the title card")
	await key(KEY_G)
	# keyboard focus moves between buttons and Enter presses one
	await key(KEY_RIGHT)
	await key(KEY_LEFT)
	check(app.kit.keyboard_focus, "arrow keys give the keyboard the focus")
	await key(KEY_ENTER)
	check(app.screen_name == "home", "Enter opens the focused tile (Simulation)")

func test_simulation() -> void:
	check(app.profile.get_pick(0, 0) == -1, "a new player has no Guy chosen")
	await press(20000)
	check(app.screen_name == "picker", "Change Guy opens the picker")
	check(button(300) != null and button(301) != null and button(1000 + CHEF) != null, "the picker offers None, Random and the Guys")
	await press(1000 + CHEF)
	check(app.screen_name == "home" and app.profile.get_pick(0, 0) == CHEF, "choosing a Guy returns home with it")
	await press(20001)
	await press(1000 + KNIGHT)
	check(reread().get_pick(1, 0) == KNIGHT, "the chosen Guy is saved")
	await press(21000)
	check(app.screen_name == "guy", "Edit opens Customize Guy")
	await press(33001)
	check(app.popup.has("number"), "HP asks for a number")
	app.popup.number = "500"
	app.accept()
	await frames()
	await press(33010)
	check(app.screen_name == "home" and reread().get_slot(0, 0).hp == 500.0, "Apply saves the edited HP")
	await press(21000)
	await press(33005)
	await press(33010)
	check(reread().get_slot(0, 0).hp == null, "Reset values restores the default HP")

func test_match_settings() -> void:
	await press(31110)
	check(app.screen_name == "match", "Match Settings opens")
	for id in [31105, 31100, 31102, 31103, 31101, 31104]:
		await press(id)
		check(app.screen.tab == id, "section %d opens" % id)
	await key(KEY_E)
	check(app.screen.tab == 31105, "E moves to the next section")
	await key(KEY_Q)
	await press(31007)
	app.popup.number = "2.5"
	app.accept()
	await frames()
	check(reread().get_match().speed == 2.5, "Match Speed is saved")
	await press(31007)
	app.popup.number = "1"
	app.accept()
	await frames()
	await press(30000)
	app.press(90001)
	await frames()
	var now := reread()
	check(now.get_match().teams == 3 and now.get_pick(0, 0) == CHEF and now.get_pick(2, 0) >= 0, "a third team joins with a Guy")
	await press(30000)
	app.press(90000)
	await frames()
	await press(31102)
	await press(22000)
	check(reread().get_slot(0, 0).type == 1, "a Guy can be moved by the AI")
	await press(23000)
	app.press(90002)
	await frames()
	check(reread().get_slot(0, 0).ai_level == 3, "AI difficulty is saved")
	await press(22000)
	await press(31101)
	await press(34101)
	var wanted: String = app.screen.layouts[1].id
	check(reread().get_match().area == wanted, "a layout can be chosen")
	await press(34100)
	app.screen.rows.offset = 100000.0
	await frames(3)
	await press(34040)
	app.press(90002)
	await frames()
	check(reread().get_match().area_size == 2, "the area size is saved")
	await press(34040)
	app.press(90000)
	await frames()
	await press(31103)
	await press(26120)
	app.popup.number = "Reds"
	app.accept()
	await frames()
	check(reread().get_match().names[0] == "Reds", "a team can be renamed")
	await press(26130)
	check(reread().get_match().names[0] == "Left Team", "and the name reset")
	app.cancel()
	await frames()
	check(app.screen_name == "home", "Back returns to the home screen")

func test_fight() -> void:
	await press(22)
	check(app.screen_name == "battle", "Start begins the match")
	for i in 600:
		if app.kit.pictures.poll() == 0:
			break
		await process_frame
	app.screen.process(app, 0.2)
	await frames()
	check(app.screen.fight.get_tick() > 0, "the match runs")
	app.cancel()
	await frames()
	var at: int = app.screen.fight.get_tick()
	app.screen.process(app, 0.2)
	check(app.screen.paused and app.screen.fight.get_tick() == at, "a paused match stands still")
	for id in [203, 207, 204, 9, 208]:
		check(button(id) != null, "pause card button %d" % id)
	await press(203)
	check(not app.screen.paused, "Resume continues")
	var turns := 0
	while app.screen_name == "battle" and turns < 20000:
		app.screen.process(app, 0.25)
		turns += 1
	await frames()
	check(app.screen_name == "home", "a finished match returns to the home screen")
	if app.screen_name == "home":
		var result: String = app.screen.result
		check(result.ends_with("wins!") or result == "Draw", "with the result: '%s'" % result)
		check(button(26000) != null, "the result can be closed")
	await press(22)
	app.cancel()
	await frames()
	await press(204)
	check(app.screen_name == "home" and app.screen.result.is_empty(), "Quit to Match Prep leaves without a result")
	await press(9)
	check(app.screen_name == "main", "Quit returns to the main menu")

func test_settings() -> void:
	await press(2)
	for i in 8:
		await press(39900 + i)
		check(app.screen.tab == i and app.screen.lines.size() > 0, "settings tab %d has rows" % i)
	await press(39900)
	app.profile.set_setting("themeStyleInput", "classic")
	app.profile.set_setting("themeModeInput", "dark")
	app.changed()
	await frames()
	check(app.kit.theme_colors.dark, "the dark theme applies at once")
	check(reread().get_setting("themeModeInput") == "dark", "and is saved")
	app.profile.reset_setting("themeModeInput")
	app.changed()
	await press(39905)
	await press(49008)
	check(app.screen.capture == 8, "a binding waits for a key")
	await key(KEY_P)
	check(app.screen.capture < 0 and reread().get_bindings().values[8] == 19, "the new key is saved as its SDL scancode")
	app.screen.rows.offset = 100000.0
	await frames(3)
	await press(49100)
	check(reread().get_bindings().values[8] == 29, "Default Mapping puts Z back")
	await press(99)
	check(app.screen_name == "main", "Close leaves Settings")

func tap(code: int) -> void:
	await key(code)
	await release(code)

func release(code: int) -> void:
	var event := InputEventKey.new()
	event.physical_keycode = code
	event.pressed = false
	app._input(event)
	await frames()

func click(at: Vector2) -> void:
	for down in [true, false]:
		var event := InputEventMouseButton.new()
		event.button_index = MOUSE_BUTTON_LEFT
		event.pressed = down
		event.position = app.kit.point(at)
		app._input(event)
		await frames()

## Runs the match on the screen until the pictures are in and the countdown is over.
func play_to_start() -> void:
	for i in 900:
		if app.kit.pictures.poll() == 0:
			break
		await process_frame
	for i in 20:
		app.screen.process(app, 0.25)
		if app.screen.countdown <= 0:
			break
	await frames()
	check(app.screen.countdown == 0.0, "the countdown ends")

func play_to_result() -> void:
	var turns := 0
	while app.screen_name == "battle" and not app.screen.result_shown and turns < 20000:
		app.screen.process(app, 0.25)
		turns += 1
	await frames()
	check(app.screen_name == "battle" and app.screen.result_shown, "the match ends with a result")

func fighter(team: int) -> Dictionary:
	for f in app.screen.fight.snapshot().fighters:
		if f.team == team:
			return f
	return {}

func test_game_fight() -> void:
	await press(9501)
	await press(9511)
	check(app.screen_name == "fight_select", "Fight opens the Guy select")
	var setup: GuyFightSetup = app.screen.setup
	check(setup.info().participants == 0 and not button(87090).enabled, "nobody has joined, so there is no Next")
	await tap(KEY_W)
	check(setup.info().slots[0].kind == 1 and setup.info().slots[0].device.device == 1, "W joins the first keyboard player")
	await tap(KEY_J)
	check(setup.info().slots[1].kind == 1 and setup.info().slots[1].device.arrow_keys, "J then joins the second player on the arrow keys' side")
	await tap(KEY_C)
	check(setup.info().slots[1].kind == 0, "that player's second action key leaves again")
	await press(87013)
	check(app.join.is_open(), "Join asks for a device")
	await tap(KEY_UP)
	check(app.join.rules.info().state == 2, "an arrow key is recognised as a keyboard")
	await tap(KEY_Z)
	check(not app.join.is_open() and setup.info().slots[1].kind == 1, "and its action key confirms")
	await press(87012)
	await press(87011)
	check(setup.info().slots[1].kind == 2, "a slot can be a Computer")
	var level: int = setup.info().slots[1].difficulty
	await press(87014)
	check(setup.info().slots[1].difficulty != level, "the difficulty cycles")
	await press(87000)
	check(app.screen_name == "picker" and button(1004) == null, "the Fight picker leaves the Dummy out")
	await press(1000 + CHEF)
	await press(87005)
	await press(33001)
	app.popup.number = "300"
	app.accept()
	await frames()
	await press(33010)
	check(app.screen_name == "fight_select" and setup.info().slots[0].hp == 300.0 and setup.info().slots[0].guy == CHEF, "Guy and edits are kept")
	await press(87095)
	check(app.screen_name == "input_setup", "Set Up Inputs opens")
	await click(Vector2(640, 600))
	check(app.join.is_open(), "a click from an unused device starts joining")
	await click(Vector2(640, 600))
	check(setup.info().slots[2].kind == 1 and setup.info().slots[2].device.device == 2, "and a second click joins the mouse")
	await press(87952)
	check(setup.info().slots[2].kind == 0, "Unassign opens the slot")
	await press(87990)
	await press(87090)
	check(app.screen_name == "fight_teams", "Next goes to teams")
	await press(87502)
	await press(87511)
	await press(87510)
	await press(87500)
	await press(87520)
	check(not setup.info().hp_mode and not button(87522).enabled, "% Mode locks Everyone at once")
	await press(87521)
	check(app.screen_name == "match" and button(31103) == null, "a Fight's Match Settings has only the Match section")
	await press(32003)
	check(setup.info().hp_mode, "the HP type changes there too")
	await press(99)
	await press(87090)
	check(app.screen_name == "layout_select", "Next goes to the layouts")
	await press(87601)
	check(setup.info().layout != "classic", "a layout can be chosen")
	await press(87600)
	await press(87865)
	await press(87873)
	app.kit.keyboard_focus = true
	app.kit.focus = app.kit.buttons.find(button(87880))
	var before: float = setup.info().area_advanced
	await key(KEY_RIGHT)
	check(setup.info().area_advanced > before, "the scale slider moves with the arrows")
	await press(87874)
	await press(87865)
	await press(87800)
	check(app.screen_name == "battle" and app.screen.countdown > 0, "Start begins with the countdown")
	check(app.screen.fight.get_players().size() == 1, "one Guy is played")
	await play_to_start()
	var start: float = fighter(0).position.x
	await key(KEY_D)
	for i in 4:
		app.screen.process(app, 0.1)
	var right: float = fighter(0).position.x
	await release(KEY_D)
	await key(KEY_A)
	for i in 4:
		app.screen.process(app, 0.1)
	await release(KEY_A)
	var left: float = fighter(0).position.x
	check(right > start and left < right, "D moves the player's Guy right and A moves it left (%.0f, %.0f, %.0f)" % [start, right, left])
	await tap(KEY_SPACE)
	check(not app.screen.paused, "the players' keys do not press menu buttons")
	await tap(KEY_ESCAPE)
	check(app.screen.paused and button(204).label == "Quit to Match Setup", "Escape pauses the Fight")
	await press(207)
	check(app.screen_name == "battle" and app.screen.countdown > 0, "Reset starts the same Fight again")
	await tap(KEY_ESCAPE)
	check(not app.screen.paused, "the countdown cannot be paused")
	await play_to_start()
	await tap(KEY_ESCAPE)
	await press(204)
	check(app.screen_name == "fight_select", "Quit to Match Setup returns to the Guy select")
	# two Computers play it out
	setup = app.screen.setup
	await press(87002)
	await press(87001)
	await press(87090)
	await press(87090)
	await press(87800)
	await play_to_start()
	await play_to_result()
	for id in [37300, 37301, 37302, 37303, 37304]:
		check(button(id) != null, "result button %d" % id)
	await press(37303)
	check(app.screen_name == "layout_select", "Area Layout goes back to the layouts")
	app.cancel()
	await frames()
	check(app.screen_name == "fight_teams", "and Back walks the steps")
	app.reset_to("main")
	await frames()

func test_henchmen() -> void:
	await press(9501)
	await press(9513)
	var setup: GuyFightSetup = app.screen.setup
	check(setup.info().coop and setup.info().best_line.begins_with("Most defeated: 1 Guy -"), "Henchmen shows its records")
	await press(87001)
	await press(87090)
	check(app.screen_name == "fight_teams" and button(32012) != null, "Henchmen has its rules step")
	await press(32012)
	await press(32011)
	await press(32031)
	check(setup.info().limit == 10, "the amount is chosen")
	await press(87521)
	await press(32036)
	await press(32037)
	await press(32036)
	await press(99)
	await press(87090)
	await press(87800)
	await play_to_start()
	check(app.screen.fight.snapshot().has("henchmen"), "the run has Henchmen")
	await play_to_result()
	check(button(37300) != null and button(37302) == null, "the run's result offers Retry")
	await press(37304)
	check(app.screen_name == "main", "Main Menu returns")
	# an endless run keeps a record
	await press(9501)
	await press(9513)
	await press(87090)
	await press(32030)
	await press(87090)
	await press(87800)
	await play_to_start()
	await play_to_result()
	check(not app.screen.best.is_empty(), "a first endless run is a new best")
	var saved := FileAccess.get_file_as_string(folder.path_join("henchmen-records-v1.txt"))
	check(saved.begins_with("GuyFightsHenchmen"), "and is saved")
	await press(37304)

## A simple player: holds the attack and runs at the opponent, or away from it, until the attempt ends.
func play_challenge(chase: bool) -> void:
	await play_to_start()
	await key(KEY_J)
	var held := {}
	var turns := 0
	while app.screen_name == "battle" and not app.screen.result_shown and turns < 6000:
		var shot: Dictionary = app.screen.fight.snapshot()
		var me := {}
		var foe := {}
		for f in shot.fighters:
			if f.controlled:
				me = f
			elif f.team == 1 and (foe.is_empty() or f.position.distance_to(me.get("position", Vector2.ZERO)) < foe.position.distance_to(me.get("position", Vector2.ZERO))):
				foe = f
		if not me.is_empty() and not foe.is_empty():
			var toward: Vector2 = foe.position - me.position
			if not chase:
				toward = -toward if toward.length() < 260 else Vector2(-toward.y, toward.x)
			var wanted := {KEY_D: toward.x > 20, KEY_A: toward.x < -20, KEY_S: toward.y > 20, KEY_W: toward.y < -20, KEY_K: turns % 40 < 3, KEY_L: turns % 70 < 3}
			for code in wanted:
				if wanted[code] != held.get(code, false):
					held[code] = wanted[code]
					var event := InputEventKey.new()
					event.physical_keycode = code
					event.pressed = wanted[code]
					app._input(event)
		app.screen.process(app, 0.1)
		turns += 1
	app.keys_down.clear()
	await frames()

func test_challenges() -> void:
	app.reset_to("main")
	await frames()
	app.challenge_input = {}
	await press(9501)
	await press(9512)
	check(app.join.is_open(), "the Challenges first ask which input to play with")
	await tap(KEY_J)
	await tap(KEY_J)
	check(app.screen_name == "challenges" and app.challenge_input.get("device") == 1, "and open with the chosen one")
	var all: Array = GuyChallenges.list(app.profile)
	check(all.size() == 12, "there are twelve Challenges")
	for i in all.size() - 1:
		check(all[i].rating <= all[i + 1].rating, "listed from gentle to brutal")
	await press(37161)
	check(not button(37100).enabled, "nothing is completed on a new profile")
	await press(37160)
	await press(37173)
	check(GuyChallenges.selected_tier(app.profile) == 3 and "Expert" in button(37100).label, "the tier is chosen")
	check(FileAccess.get_file_as_string(folder.path_join("challenge-tiers-v1.json")).contains("selectedTier"), "and saved")
	await press(37171)
	await press(37180)
	await press(37180)
	await press(37150)
	check(app.join.is_open(), "Change input asks again")
	app.join.rules.cancel()
	await frames()
	# every Challenge starts, runs and can be left
	for i in all.size():
		app.screen.offset = i * 48.0
		await frames()
		await press(37000 + i)
		check(app.screen.selected == all[i].id, "%s can be selected" % all[i].name)
		await press(37100)
		check(app.screen_name == "battle" and app.screen.countdown > 0, "%s starts" % all[i].name)
		await play_to_start()
		for turn in 24:
			app.screen.process(app, 0.25)
			if app.screen.result_shown:
				break
			if turn % 6 == 0:
				await frames(1)
		check(app.screen.snapshot.has("challenge"), "%s shows its goal" % all[i].name)
		if app.screen.result_shown:
			await press(37202)
		else:
			check(not app.screen.fight.get_abilities(app.profile).is_empty(), "%s shows the player's abilities" % all[i].name)
			await tap(KEY_ESCAPE)
			check(app.screen.paused and button(204).label == "Quit to Challenge List", "%s pauses" % all[i].name)
			await press(204)
		check(app.screen_name == "challenges" and app.screen.selected == all[i].id, "leaving %s returns to it" % all[i].name)
	# three losses in a row offer help
	var hardest := "abusive-relationship"
	app.screen.selected = hardest
	await press(37173)
	await press(37100)
	for attempt in 3:
		await play_to_start()
		await play_to_result()
		check(not app.screen.outcome.won, "standing still loses on Expert")
		if attempt < 2:
			check(button(37205) == null, "no offer of help yet")
			await press(37201)
	check(button(37205) != null, "three losses offer help")
	await press(37205)
	check(app.screen_name == "battle" and app.screen.challenge.assist, "help starts the attempt again")
	await tap(KEY_ESCAPE)
	await play_to_start()
	await tap(KEY_ESCAPE)
	await press(9)
	check(app.screen_name == "main", "Quit to Title leaves a Challenge")
	# a win is recorded
	await press(9501)
	await press(9512)
	check(app.screen_name == "challenges", "the chosen input is remembered")
	await press(37170)
	var won := ""
	var tried := []
	for chase in [true, false]:
		for c in all:
			if not won.is_empty():
				break
			app.screen.selected = c.id
			await frames()
			await press(37100)
			await play_challenge(chase)
			if app.screen_name == "battle" and app.screen.result_shown:
				tried.append("%s %s" % [c.id, app.screen.outcome.won])
				if app.screen.outcome.won:
					won = c.id
					break
				await press(37202)
			else:
				await tap(KEY_ESCAPE)
				await press(204)
	check(not won.is_empty(), "the simple player wins one Challenge on Easy (%s)" % ", ".join(tried))
	if not won.is_empty():
		check(button(37204) != null, "a win offers the next Challenge")
		var info: Dictionary = GuyChallenges.info(reread(), won, 0)
		check(info.done and info.tiers[0].cleared and info.wins == 1 and info.times.size() == 1, "the win and its time are saved")
		await press(37202)
		check("Replay" in button(37100).label, "and the Challenge can be replayed")
		await press(37161)
		check(button(37100).enabled and app.screen.shown_ids == [won], "it is listed as completed")
		await press(37160)
	app.reset_to("main")
	await frames()

## The matches played by the tests above are what the Stats screen counts.
func test_stats() -> void:
	var counted: Dictionary = GuyStats.info(reread())
	check(counted.started > 5 and counted.simulations >= 1 and counted.fights >= 3, "started matches are counted (%d, %d, %d)" % [counted.started, counted.simulations, counted.fights])
	check(counted.finished >= 3 and counted.finished <= counted.started, "and finished ones")
	check(counted.won + counted.lost + counted.drawn >= 1 and counted.won >= 1, "a player's wins and losses too")
	check(not counted.guys.is_empty() and counted.seconds > 0, "with the Guys played and the time")
	var done: Array = counted.achievements.filter(func(a): return a.done).map(func(a): return a.name)
	check("Ready to Rumble" in done and "Winner Winner" in done, "achievements unlock (%s)" % ", ".join(done))
	check(FileAccess.get_file_as_string(folder.path_join("stats-v1.txt")).begins_with("Stats1 ") and FileAccess.get_file_as_string(folder.path_join("achievements-v1.txt")).begins_with("Achievements1 "), "both files are saved in the game's formats")
	app.reset_to("main")
	await frames()
	await press(3)
	for id in [42200, 42201, 42202, 42203, 42204, 42000]:
		await press(id)
		check(app.screen.selected == id - 42000, "Stats row %d opens" % id)
	await press(99)
	await press(5)
	check(app.screen.entries.size() > 3 and not app.screen.entries[0].lines.is_empty(), "the Changelog lists its versions")
	await press(43001)
	check(app.screen.selected == 1, "and opens one")
	await press(99)

## The sample mods of the C++ game's tests (sim/Tests/Fixtures/pak).
func test_mods() -> void:
	var fixtures := ProjectSettings.globalize_path("res://sim/Tests/Fixtures/pak")
	app.reset_to("main")
	await frames()
	await press(4)
	var built_in: int = GuyMods.list().size()
	var guys_before: int = GuyData.guy_list(true, true, false).size()
	app.chosen_file = fixtures.path_join("secret-pack.zip")
	var locked: bool = not app.profile.pack_unlocked()
	await press(46001)
	if locked:
		check(GuyMods.list().size() == built_in and "locked" in app.screen.message, "a locked pack is refused (%s)" % app.screen.message)
	app.chosen_file = fixtures.path_join("shooter.pak")
	await press(46001)
	var listed: Array = GuyMods.list()
	check(listed.size() == built_in + 1 and "imported" in app.screen.message, "a .pak imports (%s)" % app.screen.message)
	var ids: PackedInt32Array = GuyData.guy_list(true, true, false)
	check(ids.size() == guys_before + 1, "its Guy joins the Guy list")
	var guy: int = ids[ids.size() - 1]
	var data: Dictionary = GuyData.guy(guy)
	check(data.mod and FileAccess.file_exists(data.picture), "as a mod Guy with its picture (%s)" % data.get("picture", ""))
	var index := -1
	for i in listed.size():
		if not listed[i].built_in:
			index = i
	var base := 46100 + index * 4
	var mod: Dictionary = listed[index]
	await press(base + 3)
	check(app.screen_name == "credits" and app.screen.lines.size() > 3, "View data shows mod.json")
	await press(99)
	var out := folder.path_join("exported.zip")
	app.chosen_file = out
	await press(base + 1)
	check(FileAccess.file_exists(out) and "exported" in app.screen.message, "Export .zip writes the mod")
	for saved in [[46010, "template.zip"], [46011, "manual.md"]]:
		app.chosen_file = folder.path_join(saved[1])
		await press(saved[0])
		check(FileAccess.file_exists(folder.path_join(saved[1])), "%s is saved" % saved[1])
	app.profile.set_pick(0, 0, guy)
	app.profile.set_pick(1, 0, CHEF)
	app.changed()
	await frames()
	check(reread().get_pick(0, 0) == guy, "a mod Guy's pick is saved")
	app.reset_to("main")
	await frames()
	await press(4)
	await press(base)
	check(not GuyMods.list()[index].enabled and app.profile.get_pick(0, 0) == -1 and app.profile.get_pick(1, 0) == CHEF, "Disable clears the picks of its Guys only")
	check(GuyData.guy_list(true, true, false).size() == guys_before, "and takes them off the list")
	check(mod.id in FileAccess.get_file_as_string(folder.path_join("mods-state-v1.txt")), "which is remembered")
	app.changed()
	await frames()
	check(mod.id in FileAccess.get_file_as_string(folder.path_join("mods-state-v1.txt")), "also after the player files are saved")
	await press(base)
	check(GuyMods.list()[index].enabled and GuyData.guy_list(true, true, false).size() == guys_before + 1, "Enable brings them back")
	await press(base + 2)
	check(GuyMods.list().size() == built_in + 1, "Uninstall asks first")
	await press(base + 2)
	check(GuyMods.list().size() == built_in and not DirAccess.dir_exists_absolute(folder.path_join("Mods").path_join(mod.id)), "and then removes the mod")
	app.chosen_file = fixtures.path_join("portal-pack.zip")
	await press(46001)
	var pack: Array = GuyMods.list().filter(func(m): return not m.built_in)
	check(pack.size() == 1, "a mod .zip imports (%s)" % app.screen.message)
	if pack.size() == 1 and not pack[0].controls.is_empty():
		var at := -1
		for i in GuyMods.list().size():
			if GuyMods.list()[i].id == pack[0].id:
				at = i
		for c in pack[0].controls.size():
			var control: Dictionary = pack[0].controls[c]
			await press(53000 + at * 32 + c)
			if control.type == "checkbox":
				check(GuyMods.list()[at].controls[c].value != control.value, "the setting '%s' switches" % control.label)
			elif not app.popup.is_empty():
				app.cancel()
				await frames()
	app.chosen_file = out.get_base_dir().path_join("missing.zip")
	await press(46001)
	check("missing.zip" in app.screen.message, "a file that cannot be read is reported")
	check(button(46003) == null and button(46002) == null, "there is no Mod Browser, only the installed mods")
	# Create a Guy
	await press(46012)
	check(app.screen_name == "maker", "Create a Guy opens the form")
	await press(50014)
	check("name" in app.screen.status, "a name is asked for")
	await press(50100)
	for letter in "Test Maker Guy":
		await key(KEY_SPACE if letter == " " else OS.find_keycode_from_string(letter.to_upper()), letter.unicode_at(0))
	await key(KEY_ENTER)
	check(app.screen.draft.name == "Test Maker Guy", "the name is typed in (%s)" % app.screen.draft.name)
	app.chosen_file = ProjectSettings.globalize_path("res://assets/Guys/ChefGuy/Sprites/idle.png")
	await press(50012)
	check(not app.screen.draft.sprite.is_empty(), "the sprite is read (%s)" % app.screen.status)
	await press(50014)
	check(app.screen_name == "mods" and "created" in app.screen.message, "Create Guy makes the mod (%s)" % app.screen.message)
	var made := Array(GuyData.guy_list(true, true, false)).filter(func(i): return GuyData.guy(i).name == "Test Maker Guy")
	check(made.size() == 1, "with its Guy")
	if made.size() == 1:
		app.profile.set_pick(0, 0, made[0])
		app.profile.set_pick(1, 0, CHEF)
		var fight := GuyFight.new()
		check(fight.start_simulation(app.profile, 7, true), "a match with the made Guy starts (%s)" % fight.get_problem())
		app.go("battle", true, {"fight": fight})
		await frames(240)
		check(app.screen_name == "battle", "and runs")
	for m in GuyMods.list():
		if not m.built_in:
			GuyMods.uninstall(app.profile, m.id)
	app.mods_changed()
	app.profile.set_pick(0, 0, CHEF)
	app.changed()
	app.reset_to("main")
	await frames()

## The Guy List, progress saves, custom themes and the other Settings buttons.
func test_extras() -> void:
	app.reset_to("main")
	await frames()
	var before := GuyExtras.guy_list(app.profile, false)
	app.go("guy_list")
	await frames()
	var first: int = before[0]
	var second: int = before[1]
	await press(4000 + first)
	check(GuyExtras.guy_hidden(app.profile, first) and not first in GuyExtras.guy_list(app.profile, false), "unticking Show hides a Guy from the lists")
	check(first in GuyExtras.guy_list(app.profile, true), "the Guy List still shows him")
	await press(4000 + first)
	await press(4200 + first)
	var moved := GuyExtras.guy_list(app.profile, true)
	check(moved[0] == second and moved[1] == first and app.setting("guyListOrder") == "custom", "an arrow moves him and the order becomes Custom")
	check(GuyExtras.guy_list(reread(), true)[0] == second, "which is saved")
	await press(4301)
	check(GuyExtras.guy_list(app.profile, false) == before and app.setting("guyListOrder") == "series", "Reset List restores it")
	app.profile.set_setting("guyListOrder", "alpha")
	var sorted := GuyExtras.guy_list(app.profile, false)
	check(app.setting("guyListOrder") == "alpha" and GuyData.guy(sorted[0]).name < GuyData.guy(sorted[1]).name, "the order can be chosen in Settings")
	app.profile.reset_setting("guyListOrder")
	await press(99)
	for id in [44, 50]:
		GuyExtras.toggle_hidden(app.profile, id)
		check(GuyExtras.guy_hidden(app.profile, id) and not id in GuyExtras.guy_list(app.profile, false), "Show works for Guy %d" % id)
		app.changed()
		await frames()
		check(GuyExtras.guy_hidden(reread(), id), "and is saved")
		GuyExtras.toggle_hidden(app.profile, id)
	app.changed()
	await frames()
	# progress saves
	var save := folder.path_join("progress.json")
	app.profile.set_setting("graphicsShake", false)
	var done_before: int = GuyStats.info(app.profile).challenges_done
	var started: int = GuyStats.info(app.profile).started
	check(GuyExtras.export_progress(app.profile, save).is_empty() and FileAccess.get_file_as_string(save).contains("guy-fights.progress-save"), "a progress save is exported")
	app.profile.set_setting("graphicsShake", true)
	var imported := GuyExtras.import_progress(app.profile, save)
	check(imported.ok and app.setting("graphicsShake") == false, "and imported again (%s)" % imported.message)
	check(GuyStats.info(app.profile).challenges_done == done_before and GuyStats.info(app.profile).started == started, "with the records")
	var junk := folder.path_join("junk.json")
	FileAccess.open(junk, FileAccess.WRITE).store_string("{\"format\":\"other\"}")
	check(not GuyExtras.check_progress(junk).ok and not GuyExtras.import_progress(app.profile, junk).ok and app.setting("graphicsShake") == false, "another file is refused")
	app.profile.reset_setting("graphicsShake")
	# custom themes
	var example := folder.path_join("theme_example.txt")
	check(GuyExtras.save_theme_example(example).is_empty(), "the example theme is saved")
	var loaded := GuyExtras.load_theme(app.profile, example)
	app.changed()
	await frames()
	check(loaded.ok and app.kit.theme_colors.id == "custom" and app.kit.theme_colors.surface.to_html(false) == "182238", "and loads with its colors (%s)" % loaded.message)
	check(FileAccess.file_exists(folder.path_join("custom-theme-v1.json")) and GuyExtras.theme(reread()).name == "My Theme", "and is saved")
	check(not GuyExtras.load_theme(app.profile, junk).ok and GuyExtras.theme(app.profile).name == "My Theme", "a bad theme leaves it alone")
	GuyExtras.remove_theme(app.profile)
	app.changed()
	await frames()
	check(app.kit.theme_colors.id != "custom" and not FileAccess.file_exists(folder.path_join("custom-theme-v1.json")), "Remove deletes it")
	# winner focus is part of the match
	app.profile.set_setting("winnerFocusEnabled", false)
	check(app.profile.get_match().victory == false, "turning winner focus off reaches the match")
	app.profile.reset_setting("winnerFocusEnabled")
	check(app.profile.get_match().victory == app.setting("winnerFocusEnabled"), "and its default too")
	# the Settings buttons that act
	var found := {}
	app.go("settings")
	await frames()
	for tab in 7:
		app.screen._open_tab(app, tab)
		# every fold is opened, the inner ones as they appear
		for depth in 4:
			for id in app.screen.items.keys():
				if app.screen.items[id].item.get("kind", "") == "fold":
					app.screen.open[id] = true
			await frames()
		for id in app.screen.items:
			var item: Dictionary = app.screen.items[id].item
			if item.kind in ["button", "file"] and item.id in app.screen.ACTIONS:
				found[item.id] = [tab, id]
	if found.has("openGuyList"):
		app.screen._open_tab(app, found.openGuyList[0])
		await frames()
		app.press(found.openGuyList[1])
		await frames()
		check(app.screen_name == "guy_list", "Settings opens the Guy List")
		await press(99)
	check(found.has("openGuyList") and found.has("exportProgressSave") and found.has("importProgressSave") and found.has("importThemeBtn"), "the Settings buttons are there (%s)" % ", ".join(found.keys()))
	if found.has("exportProgressSave"):
		app.screen._open_tab(app, found.exportProgressSave[0])
		await frames()
		app.chosen_file = folder.path_join("from-settings.json")
		app.press(found.exportProgressSave[1])
		await frames()
		check(FileAccess.file_exists(folder.path_join("from-settings.json")), "Export Progress Save writes the file")
		app.screen._open_tab(app, found.importProgressSave[0])
		await frames()
		app.chosen_file = folder.path_join("from-settings.json")
		app.press(found.importProgressSave[1])
		await frames()
		check(not app.popup.is_empty(), "Import Progress Save asks first")
		app.press(90000)
		await frames()
		check("imported" in app.screen.status, "and imports (%s)" % app.screen.status)
	app.reset_to("main")
	await frames()

## The middle of a tile of the creator's canvas.
func spot(x: int, y: int) -> Vector2:
	return app.screen.grid().position + Vector2(x + 0.5, y + 0.5) * app.screen.cell()

func mouse(down: bool, at: Vector2, which := MOUSE_BUTTON_LEFT) -> void:
	var event := InputEventMouseButton.new()
	event.button_index = which
	event.pressed = down
	event.position = app.kit.point(at)
	app._input(event)
	await frames()

func move(at: Vector2) -> void:
	var event := InputEventMouseMotion.new()
	event.position = app.kit.point(at)
	event.relative = Vector2(4, 0)
	app._input(event)
	await frames()

func tile(x: int, y: int) -> Color:
	var info: Dictionary = app.screen.creator.info()
	return info.tiles[y * info.width + x]

func own_layouts() -> Array:
	return app.profile.layouts().filter(func(l): return l.own)

## The layout creator and the layout lists of the Fight and the Simulation.
func test_layouts() -> void:
	app.reset_to("main")
	await frames()
	var setup := GuyFightSetup.new()
	setup.open(app.profile, false)
	setup.set("layout", "classic")
	app.go("layout_select", true, {"setup": setup})
	await frames()
	check(button(87803) != null and button(87802) == null and button(87804) == null, "a built-in layout offers a copy only")
	await press(87801)
	check(app.screen_name == "creator", "Create New opens the creator")
	var info: Dictionary = app.screen.creator.info()
	check(info.width == 16 and info.height == 12 and info.spawns.size() == 4 and info.valid and not info.dirty and not button(88575).enabled, "on a new layout with four starts")
	await click(spot(0, 0))
	check(tile(0, 0).a == 1.0 and app.screen.creator.info().dirty, "a click paints a wall")
	await press(88560)
	check(tile(0, 0).a == 0.0 and button(88561).enabled, "Undo takes it back")
	await press(88561)
	check(tile(0, 0).a == 1.0, "and Redo returns it")
	await mouse(true, spot(2, 0))
	await move(spot(8, 0))
	await mouse(false, spot(8, 0))
	check(range(2, 9).all(func(x): return tile(x, 0).a == 1.0), "a fast drag leaves no gaps")
	await press(88560)
	check(range(2, 9).all(func(x): return tile(x, 0).a == 0.0), "and is one step to undo")
	await mouse(true, spot(0, 0), MOUSE_BUTTON_RIGHT)
	await mouse(false, spot(0, 0), MOUSE_BUTTON_RIGHT)
	check(tile(0, 0).a == 0.0 and app.screen_name == "creator", "the right button erases")
	app.kit.focus = 0
	app.screen.cursor = Vector2i(3, 3)
	await key(KEY_RIGHT)
	await key(KEY_DOWN)
	await key(KEY_ENTER)
	check(app.screen.cursor == Vector2i(4, 4) and tile(4, 4).a == 1.0, "the keyboard moves a cursor and places")
	await key(KEY_DELETE)
	check(tile(4, 4).a == 0.0, "and erases")
	await key(KEY_E)
	check(app.screen.tool == 1, "E takes the next tool")
	await key(KEY_Q)
	var undo := InputEventKey.new()
	undo.physical_keycode = KEY_Z
	undo.ctrl_pressed = true
	undo.pressed = true
	app._input(undo)
	await frames()
	check(app.screen.tool == 0 and tile(4, 4).a == 1.0, "Q goes back and Ctrl+Z undoes")
	app.kit.keyboard_focus = false
	await press(88560)
	await press(88522)
	await click(spot(5, 5))
	check(app.screen.tool == 2 and app.screen.zone == 2 and tile(5, 5).a > 0.0 and tile(5, 5).a < 1.0, "a zone is painted")
	await press(88541)
	await press(88552)
	await click(spot(7, 7))
	check(app.screen.creator.info().spawns.size() == 5, "and a start marker placed")
	await press(88567)
	await press(88569)
	await press(88570)
	info = app.screen.creator.info()
	check(info.width == 17 and info.height == 13 and info.wind == 90, "size and wind change")
	await press(88563)
	await press(88564)
	await press(88562)
	await press(88560)
	await press(88573)
	app.popup.number = "Test Yard"
	app.accept()
	await frames()
	check(app.screen.creator.info().name == "Test Yard", "it can be renamed")
	await press(88572)
	check(app.screen.status.begins_with("Saved") and FileAccess.file_exists(folder.path_join("layouts/custom-1.json")), "Save writes the file (%s)" % app.screen.status)
	check(not app.screen.creator.info().dirty and button(88575).enabled, "and nothing is unsaved")
	app.chosen_file = folder.path_join("exported-layout.json")
	await press(88576)
	check(app.screen.status == "Layout exported." and FileAccess.file_exists(folder.path_join("exported-layout.json")), "Export writes a copy")
	# the test match
	var kept: GuyCreator = app.screen.creator
	check(button(88571).enabled, "a layout without problems can be tested")
	await press(88571)
	check(app.screen_name == "battle" and app.screen.countdown == 0.0 and app.screen.info.teams >= 2, "Test starts a match at once")
	if app.screen_name == "battle":
		for i in 900:
			if app.kit.pictures.poll() == 0:
				break
			await process_frame
		app.screen.process(app, 0.2)
		check(app.screen.fight.get_tick() > 0, "which runs")
		app.cancel()
		await frames()
		await press(207)
		check(app.screen_name == "battle" and app.screen.creator == kept, "Reset plays the test again")
		app.cancel()
		await frames()
		await press(204)
		check(app.screen_name == "creator" and app.screen.creator == kept, "leaving it returns to the creator")
		await press(88571)
		await play_to_result()
		check(button(37301) != null and button(37300) == null, "a finished test only leads back")
		await press(37301)
		check(app.screen_name == "creator", "to the creator")
	await press(88578)
	check(app.screen_name == "layout_select" and setup.info().layout == "custom-1", "Close returns to the list with the layout chosen")
	check(button(87802) != null and button(87804) != null, "your own layout can be edited and deleted")
	await press(87802)
	await click(spot(1, 1))
	await press(88578)
	check(app.screen.confirm == "leave", "unsaved changes are asked about")
	await press(88582)
	check(app.screen.confirm.is_empty() and app.screen_name == "creator", "Keep editing stays")
	await press(88578)
	await press(88581)
	check(app.screen_name == "layout_select", "Discard leaves")
	await press(87802)
	check(tile(1, 1).a == 0.0, "without saving")
	await press(88574)
	check(own_layouts().size() == 2 and app.screen.creator.info().name == "Test Yard copy", "Duplicate edits a saved copy")
	await press(88575)
	await press(88584)
	check(own_layouts().size() == 2, "Keep it keeps")
	await press(88575)
	await press(88583)
	check(app.screen_name == "layout_select" and own_layouts().size() == 1 and setup.info().layout == "classic" and app.screen.status == "Layout deleted.", "Delete removes it")
	app.chosen_file = folder.path_join("exported-layout.json")
	await press(87805)
	check(own_layouts().size() == 2 and setup.info().layout != "classic" and app.screen.status.begins_with("Imported"), "Import adds and chooses a layout (%s)" % app.screen.status)
	var junk := folder.path_join("junk-layout.json")
	FileAccess.open(junk, FileAccess.WRITE).store_string("{}")
	app.chosen_file = junk
	await press(87805)
	check(own_layouts().size() == 2 and app.screen.status.begins_with("Could not import"), "another file is refused")
	await press(87803)
	check(own_layouts().size() == 3 and app.screen.status == "Layout duplicated.", "the list duplicates")
	app.chosen_file = folder.path_join("from-list.json")
	await press(87806)
	check(FileAccess.file_exists(folder.path_join("from-list.json")), "and exports")
	await press(87804)
	await press(87850)
	check(own_layouts().size() == 2 and setup.info().layout == "classic", "and deletes after asking")
	await press(87803)
	check(app.screen_name == "creator" and app.screen.creator.info().name.ends_with(" copy") and own_layouts().size() == 2, "Edit a copy opens an unsaved copy")
	await press(88578)
	# the Simulation's Area section
	app.reset_to("main")
	app.profile.set_match("area", "classic")
	app.go("match", true, {})
	await frames()
	await press(31101)
	check(button(34050) != null and button(34053) != null, "the Area section has the layout buttons")
	await press(34050)
	check(app.screen_name == "creator", "Create New from the Simulation")
	await press(88572)
	await press(88578)
	check(app.screen_name == "match" and own_layouts().size() == 3 and app.profile.get_match().area.begins_with("custom-"), "returns to the Area section with the new layout chosen")
	var all: Array = app.profile.layouts()
	var last := all.size() - 1
	await press(34100 + last)
	check(app.profile.get_match().area == all[last].id, "where it can be chosen")
	await press(34051)
	await press(88575)
	await press(88583)
	check(app.screen_name == "match" and own_layouts().size() == 2, "and deleted from the creator")
	app.chosen_file = folder.path_join("exported-layout.json")
	await press(34052)
	check(own_layouts().size() == 3 and app.profile.get_match().area.begins_with("custom-") and app.profile.get_match().area_name != "Classic box", "an import is chosen")
	app.chosen_file = folder.path_join("from-area.json")
	await press(34053)
	check(FileAccess.file_exists(folder.path_join("from-area.json")), "Export from the Area section")
	for l in own_layouts():
		GuyCreator.remove_layout(app.profile, l.id)
	app.reset_to("main")
	await frames()

## Lets the music's clock run.
func play_on(seconds := 1.0) -> void:
	for i in int(ceil(seconds / 0.1)):
		app.tick_music(0.1)
	await frames()

func now() -> Dictionary:
	return app.music.info("")

## GF_MENU_ONLY=music,touch runs only those tests (and skips the sweep), for quicker rounds while working.
## The game as it comes: no Guy pack, so no secret encounter, no egg, no pack theme, and slots 41-43 stay out of sight.
func test_no_pack() -> void:
	var empty := ProjectSettings.globalize_path("user://no-packs")
	DirAccess.make_dir_recursive_absolute(empty)
	var packs := OS.get_environment("GUY_FIGHTS_PACKS")
	OS.set_environment("GUY_FIGHTS_PACKS", empty)
	app.open_profile(folder)
	app.reset_to("main")
	await frames()
	check(app.pack.is_empty() and app.pack_secret().is_empty(), "without a pack there is no pack")
	app.secret_allowed = true
	app.secret_count = 0
	for i in 4:
		app.secret_last -= 1000
		app.maybe_secret()
	await frames()
	check(app.screen_name != "secret", "and no secret encounter")
	check(button(48010) == null, "and no egg")
	for id in [41, 42, 43]:
		check(not GuyData.guy(id).available and not id in GuyExtras.guy_list(app.profile, true), "slot %d stays out of sight" % id)
	app.secret_allowed = false
	OS.set_environment("GUY_FIGHTS_PACKS", packs)
	app.open_profile(folder)
	app.reset_to("main")
	await frames()
	check(not app.pack.is_empty(), "and the pack is back when it is in place again")

func want(name: String) -> bool:
	var only := OS.get_environment("GF_MENU_ONLY")
	return only.is_empty() or name in only.split(",")

## The Music Player and the compact players.
func test_music() -> void:
	app.reset_to("main")
	app.profile.set_pick(0, 0, CHEF)
	app.profile.set_pick(1, 0, KNIGHT)
	await play_on()
	check(button(44005) != null and button(44002) != null, "the main menu has the compact player")
	check(not now().playing and now().label == "No track selected", "no music comes with the game, so the menus are quiet (%s)" % now().label)
	await press(44005)
	await press(44020)
	var fixtures := ProjectSettings.globalize_path("res://sim/Tests/Fixtures/audio")
	var audio: Array = Array(DirAccess.get_files_at(fixtures)).filter(func(f): return f.get_extension() in ["mp3", "ogg", "wav", "flac"])
	check(audio.size() >= 4, "there are test tracks of every kind")
	for f in audio:
		app.chosen_file = fixtures.path_join(f)
		await press(44030)
	check(app.music.tracks("", 0).size() == audio.size(), "every kind imports (%s)" % now().message)
	for t in app.music.tracks("", 0):
		app.music.act("play", t.id)
		await play_on(0.3)
		check(now().duration > 0 and t.ready and not "Could not" in now().message, "and plays: %s (%s)" % [t.label, now().message])
	check(app.screen.listed.size() == audio.size(), "the imported tracks are listed")
	await press(99)
	app.music.act("play", app.music.tracks("", 0)[0].id)
	await play_on()
	check(now().playing, "an imported song plays in the menus")
	await press(44002)
	await play_on()
	check(not now().playing, "and can be paused")
	await press(44002)
	await play_on()
	check(now().playing, "and resumed")
	await press(44005)
	check(app.screen_name == "music" and app.screen.view == 2, "Open Music Player shows the queue")
	app.music.act("seek", 0.5)
	await play_on(0.3)
	check(absf(now().position - now().duration * 0.5) < 5.0, "seeking moves through the track (%.1f of %.1f)" % [now().position, now().duration])
	await press(44020)
	var junk := folder.path_join("not-audio.mp3")
	FileAccess.open(junk, FileAccess.WRITE).store_string("nothing to hear")
	app.chosen_file = junk
	await press(44030)
	check(app.music.tracks("", 0).size() == audio.size() and "not-audio" in now().message, "another file is refused (%s)" % now().message)
	await press(44032)
	app.popup.number = "no such track"
	app.accept()
	await frames()
	check(app.screen.listed.is_empty(), "search filters")
	await press(44033)
	app.music.act("stop")   # a short track ending would take songs from the queue while it is checked
	await press(62006)
	await press(62011)
	await press(44022)
	check(now().queue.size() == 2 and button(44050) != null and button(44050).enabled, "tracks can be queued (%s)" % [now().queue])
	await press(82001)
	await press(82002)
	check(now().queue.size() == 1, "reordered and removed (%s)" % [now().queue])
	await press(44050)
	check(now().queue.is_empty(), "and the queue cleared")
	await press(44021)
	var lists: int = now().playlists.size()
	await press(44042)
	app.popup.number = "Road Songs"
	app.accept()
	await frames()
	check(now().playlists.size() == lists + 1 and app.screen.info.playlists[lists].name == "Road Songs" and app.screen.shown == app.screen.info.playlists[lists].id, "a playlist can be made")
	var mine: String = app.screen.shown
	await press(44020)
	await press(62008)
	await press(44021)
	check(app.music.info(mine).playlists[lists].count == 1, "a track added to it")
	await press(44043)
	app.popup.number = "Night Songs"
	app.accept()
	await frames()
	check(now().playlists[lists].name == "Night Songs", "renamed")
	await press(44044)
	check(now().playlists.size() == lists + 2, "duplicated")
	await press(86100 + (lists + 1) * 4 + 3)
	await press(86990)
	check(now().playlists.size() == lists + 1, "and removed after asking")
	await press(44023)
	await press(44064)
	await press(44064)
	await press(44061)
	app.popup.number = "0"
	app.accept()
	await frames()
	check(now().fade == 0.0 and now().pause_game, "the options change")
	await press(44010)
	await press(44012)
	check(now().shuffle and now().muted, "shuffle and mute")
	await press(44010)
	await press(44012)
	await press(44013)
	app.popup.number = "40"
	app.accept()
	await frames()
	check(is_equal_approx(now().volume, 0.4), "the volume can be typed")
	await click(Vector2(992 + 212 * 0.75, 242))
	check(is_equal_approx(now().volume, 0.75), "or dragged (%f)" % now().volume)
	app.music.save(true)
	var saved := FileAccess.get_file_as_string(folder.path_join("music-library-v1.txt"))
	check(saved.begins_with("GuyFightsMusic") and "Night Songs" in saved and "tone" in saved, "the library is saved")
	await press(44060)
	await play_on()
	check("restored" in now().message and not now().shuffle and not now().playing, "Reset restores the music settings and goes quiet (%s)" % now().message)
	check(app.music.tracks("", 0).size() == audio.size(), "and keeps the imports")
	await press(99)
	# in a match
	for t in app.music.tracks("", 0):
		if not t.built_in:
			app.music.act("view", 1)
			app.music.act("add", t.id, "fight-music")
			app.music.act("view", 0)
			app.music.act("play", t.id)   # menu music chosen by hand, to come back after the match
			break
	app.go("home")
	await play_on()
	check(button(44005) != null, "Match Preparation's home has the compact player")
	await press(22)
	await play_on()
	check(app.screen_name == "battle" and now().playing and now().fight_view, "a match plays the fight context's playlist (%s)" % now().label)
	app.cancel()
	await play_on()
	check(not now().playing and button(44005) != null, "and pauses with the match; the pause card has the player")
	await press(44005)
	check(app.screen_name == "music", "which opens from the pause card")
	await play_on()
	await press(99)
	check(app.screen_name == "battle" and app.screen.paused, "and returns to it")
	await press(204)
	await play_on()
	check(app.screen_name == "home" and now().playing and not now().fight_view, "the menu music returns after the match (%s)" % now().message)
	# Guitar Guy's song takes over
	var guitar := -1
	for id in GuyExtras.guy_list(app.profile, true):
		if GuyData.guy(id).name == "Guitar Guy":
			guitar = id
	app.profile.set_pick(0, 0, guitar)
	await press(22)
	await play_on()
	check(now().theme == 4 and not now().playing, "Guitar Guy's song replaces the player's music")
	app.cancel()
	await play_on(0.2)
	await press(204)
	await play_on()
	check(now().theme == 0 and now().playing, "which returns afterwards")
	app.profile.set_pick(0, 0, CHEF)
	# a Guy pack's theme has music of its own (as in the C++ game, not once the player has picked music by hand)
	app.open_profile(folder)
	var theme := folder.path_join("pack-theme.json")
	FileAccess.open(theme, FileAccess.WRITE).store_string("{\"format\":\"guy-fights.theme\",\"version\":1,\"name\":\"Dark\",\"base\":\"test-theme\"}")
	app.music.act("reset")   # nothing chosen by hand: the theme's music may play
	var loaded := GuyExtras.load_theme(app.profile, theme)
	app.changed()
	await play_on()
	check(loaded.ok and now().theme == 2, "the pack's theme plays its menu music (%s)" % loaded.message)
	GuyExtras.remove_theme(app.profile)
	app.changed()
	await play_on()
	check(now().theme == 0, "until it is removed")
	app.reset_to("main")
	await frames()

## Skins in Customize Guy.
## Rows with a limited number have their slider in the row, and a button for the keypad.
func test_row_sliders() -> void:
	app.reset_to("settings")
	await frames()
	var found := false
	for tab in app.screen.TAB_NAMES.size():
		app.screen._open_tab(app, tab)
		await frames()
		if not app.bars.is_empty():
			found = true
			break
	check(found, "a settings tab has a slider in a row")
	if found:
		var first: Dictionary = app.bars[0]
		var at: Vector2 = first.track.position + Vector2(first.track.size.x * 0.5, 3)
		await mouse(true, at)
		await mouse(false, at)
		await frames()
		var moved := false
		for line in app.screen.lines:
			if line.has("bar") and absf(line.bar.at - 0.5) < 0.08:
				moved = true
		check(moved, "dragging a row's slider sets its value")
	app.reset_to("main")
	await frames()

## A number with a range has a slider, a keypad on the screen and the keyboard.
func test_number_dialog() -> void:
	var got := []
	app.ask_number("Volume (%)", 40, 0, 100, func(v): got.append(v))
	await frames()
	check(app.sliders.has(app.POPUP_SLIDER), "a limited number has a slider")
	var track: Rect2 = app.sliders[app.POPUP_SLIDER]
	await mouse(true, Vector2(track.position.x + track.size.x * 0.25, track.position.y + 4))
	await mouse(false, Vector2(track.position.x + track.size.x * 0.25, track.position.y + 4))
	check(str(app.popup.number) == "25", "dragging sets the value (%s)" % app.popup.number)
	app.press(90102)
	check(str(app.popup.number) == "26", "plus steps it")
	app.press(90103)
	app.press(90110 + 11)
	app.press(90110 + 11)
	app.press(90110 + 7)
	app.press(90110 + 5)
	check(str(app.popup.number) == "75" and app.popup.keypad, "the keypad on the screen types (%s)" % app.popup.number)
	app.press(90110 + 11)
	check(str(app.popup.number) == "7", "and has a back key")
	app.press(90100)
	check(got == [7.0] or got == [7], "Apply gives the value (%s)" % str(got))
	app.ask_number("Starting HP", 100, 1, 1000000, func(v): pass)
	await frames()
	check(not app.sliders.has(app.POPUP_SLIDER) or app.popup.high - app.popup.low > app.SLIDER_RANGE, "a huge range is typed, not dragged")
	app.press(90099)

## Guys shown outside a fight are the ones the fight shows.
func test_same_guys() -> void:
	var kept: int = app.profile.get_pick(0, 0)
	var kept_foe: int = app.profile.get_pick(1, 0)
	for id in [12, 38, 5, 9]:
		var shown: Dictionary = app.kit.guy_data(id)
		app.profile.set_pick(0, 0, id)
		app.profile.set_pick(1, 0, 4)
		var fight := GuyFight.new()
		if not fight.start_simulation(app.profile, 5, false):
			continue
		for f in fight.snapshot().fighters:
			if f.guy == id:
				check(str(f.picture) == str(shown.picture) and str(f.sprites[0].file) == str(shown.picture), "%s's portrait is the picture the fight starts with" % shown.name)
	app.profile.set_pick(0, 0, kept)
	app.profile.set_pick(1, 0, kept_foe)
	app.profile.set_variant(3, 1)
	var variants: Array = app.kit.guy_data(3).variants
	check(variants.is_empty() or app.kit.label(3) == variants[0].name, "a picked variant's name is shown everywhere")
	app.profile.set_variant(3, 0)
	check(app.kit.label(3) == app.kit.guy_data(3).name, "and the usual name comes back")

func test_skins() -> void:
	app.reset_to("main")
	app.profile.set_pick(0, 0, CHEF)
	app.profile.set_pick(1, 0, KNIGHT)
	app.go("guy", true, {"team": 0, "slot": 0})
	await frames()
	var own: String = app.kit.guy_data(CHEF).picture
	check(button(33025) != null and button(33025).enabled and not button(33028).enabled, "a skin can be added; none can be exported yet")
	var picture := folder.path_join("Blue Coat.png")
	var image := Image.create(40, 60, false, Image.FORMAT_RGBA8)
	image.fill(Color(0.1, 0.2, 0.9))
	image.save_png(picture)
	app.chosen_file = picture
	await press(33025)
	var skins: Dictionary = GuySkins.info(app.profile, CHEF)
	check(Array(skins.names) == ["Blue Coat"] and skins.selected == 0 and app.screen.skin_status == "Skin added.", "a PNG becomes a skin (%s)" % app.screen.skin_status)
	var worn: String = app.kit.guy_data(CHEF).picture
	check(worn != own and worn.ends_with("1.png") and worn.begins_with(folder.replace("\\", "/").left(3)), "the Guy wears it: %s" % worn)
	check(app.kit.pictures.texture(worn) != null, "and its picture loads")
	check(FileAccess.file_exists(worn.get_base_dir().path_join("skin.pak")), "packed as a .pak beside it")
	check(GuySkins.info(reread(), CHEF).selected == 0, "the choice is saved")
	var match_fight := GuyFight.new()
	check(match_fight.start_simulation(app.profile, 1, false), "a match can be set up")
	var shown: Array = match_fight.snapshot().fighters.filter(func(f): return f.guy == CHEF)
	check(shown.size() == 1 and shown[0].picture == worn and shown[0].sprites[0].file == worn, "and draws the skin")
	check(worn in Array(match_fight.get_pictures()), "which is loaded ahead")
	var pak := folder.path_join("coat.pak")
	app.chosen_file = pak
	await press(33028)
	check(FileAccess.file_exists(pak) and app.screen.skin_status == "Skin exported.", "Export writes the .pak")
	await press(33021)
	app.press(90000)
	await frames()
	check(app.kit.guy_data(CHEF).picture == own and GuySkins.info(app.profile, CHEF).selected == -1, "Default skin takes it off")
	await press(33021)
	app.press(90001)
	await frames()
	check(app.kit.guy_data(CHEF).picture == worn, "and it can be chosen again")
	await press(33021)
	app.press(90002)
	await frames()
	check(GuySkins.info(app.profile, CHEF).names.is_empty() and not FileAccess.file_exists(worn) and app.kit.guy_data(CHEF).picture == own, "Remove deletes its pictures")
	app.chosen_file = pak
	await press(33025)
	check(app.screen.skin_status.begins_with("Skin added for ") and Array(GuySkins.info(app.profile, CHEF).names) == ["Blue Coat"], "the .pak imports (%s)" % app.screen.skin_status)
	var junk := folder.path_join("junk.pak")
	FileAccess.open(junk, FileAccess.WRITE).store_string("not a skin")
	app.chosen_file = junk
	await press(33025)
	check(app.screen.skin_status.begins_with("Could not import the skin") and GuySkins.info(app.profile, CHEF).names.size() == 1, "a bad .pak is refused")
	# a skin list copied from the C++ game points at the copies, and the originals are never deleted
	var elsewhere := folder.path_join("cpp")
	DirAccess.make_dir_recursive_absolute(elsewhere.path_join("skins/%d/1" % CHEF))
	image.save_png(elsewhere.path_join("skins/%d/1/1.png" % CHEF))
	var list := FileAccess.open(elsewhere.path_join("skins-v1.txt"), FileAccess.WRITE)
	list.store_string("Skins1\nguy\t%d\t0\nskin\tTheirs\t%s\n" % [CHEF, elsewhere.path_join("skins/%d/1/1.png" % CHEF)])
	list.close()
	app.import_saves(elsewhere)
	await frames()
	var copied: String = app.kit.guy_data(CHEF).picture
	check(Array(GuySkins.info(app.profile, CHEF).names) == ["Theirs"] and not "/cpp/" in copied.replace("\\", "/"), "an imported skin uses the copy: %s" % copied)
	GuySkins.choose(app.profile, CHEF, 2)
	check(FileAccess.file_exists(elsewhere.path_join("skins/%d/1/1.png" % CHEF)), "the original stays")
	app.changed()
	app.kit.forget_guys()
	app.reset_to("main")
	await frames()

## The player's own Sudden Death sound.
func test_sudden_sound() -> void:
	app.reset_to("main")
	app.go("settings")
	await frames()
	var found := {}
	for tab in 7:
		app.screen._open_tab(app, tab)
		for round in 3:
			for id in app.screen.items:
				if app.screen.items[id].item.get("kind", "") == "fold":
					app.screen.open[id] = true
			await frames()
		for id in app.screen.items:
			var item: Dictionary = app.screen.items[id].item
			if str(item.get("id", "")).contains("SuddenDeath") or item.get("id", "") == "suddenDeathSoundUpload":
				found[item.id] = [tab, id]
	check(found.size() == 3, "Settings has the three sound buttons (%s)" % ", ".join(found.keys()))
	if found.size() < 3:
		return
	app.screen._open_tab(app, found.suddenDeathSoundUpload[0])
	await frames()
	var tone := ProjectSettings.globalize_path("res://sim/Tests/Fixtures/audio/tone.flac")
	app.chosen_file = tone
	app.press(found.suddenDeathSoundUpload[1])
	await frames()
	check(app.screen.status == "Custom Sudden Death sound saved." and FileAccess.file_exists(folder.path_join("sudden-death-sound.flac")) and app.sound.own_sudden != null, "a sound is copied in (%s)" % app.screen.status)
	var junk := folder.path_join("noise.wav")
	FileAccess.open(junk, FileAccess.WRITE).store_string("not a sound")
	app.chosen_file = junk
	app.press(found.suddenDeathSoundUpload[1])
	await frames()
	check("could not be decoded" in app.screen.status and FileAccess.file_exists(folder.path_join("sudden-death-sound.flac")), "a bad file leaves it alone (%s)" % app.screen.status)
	app.press(found.previewSuddenDeathSound[1])
	await frames()
	app.open_profile(folder)
	check(app.sound.own_sudden != null, "it is there again after the game restarts")
	app.press(found.defaultSuddenDeathSound[1])
	await frames()
	check(not FileAccess.file_exists(folder.path_join("sudden-death-sound.flac")) and app.sound.own_sudden == null, "Default Sound removes it")
	app.sound.stop()
	app.reset_to("main")
	await frames()

func test_languages() -> void:
	app.reset_to("main")
	app.profile.set_setting("gameLanguage", "de")
	app.changed()
	await frames()
	check(app.language == "de" and app.kit.words.size() > 100, "a language loads (%d texts)" % app.kit.words.size())
	check(app.kit.say("Settings") != "Settings" and app.kit.say("no such text") == "no such text", "texts are translated, the rest stay English")
	for screen in ["main", "game", "settings", "home"]:
		app.reset_to(screen)
		await frames(3)
	for code in app.LANGUAGES:
		app.profile.set_setting("gameLanguage", code)
		app.changed()
		await frames()
		check(app.language == code and (code == "en") == app.kit.words.is_empty(), "%s is there" % code)
	app.profile.set_setting("gameLanguage", "en")
	app.changed()
	app.reset_to("main")
	await frames()

func test_theme_pictures() -> void:
	var image := Image.create(32, 24, false, Image.FORMAT_RGBA8)
	image.fill(Color(0.9, 0.2, 0.1))
	var picture := image.save_png_to_buffer()
	var zip := folder.path_join("picture-theme.zip")
	var packer := ZIPPacker.new()
	packer.open(zip)
	packer.start_file("theme.json")
	packer.write_file(JSON.stringify({"format": "guy-fights.theme", "version": 1, "name": "Pictures", "images": {"ui": {"src": "a.png", "fit": "tile"}, "background": {"src": "a.png"}, "inside": {"src": "a.png"}, "outline": {"src": "../a.png"}}}).to_utf8_buffer())
	packer.close_file()
	packer.start_file("a.png")
	packer.write_file(picture)
	packer.close_file()
	packer.close()
	var loaded := GuyExtras.load_theme(app.profile, zip)
	for key in ["themeUiImage", "themeBackgroundImage", "themeInsideImage", "themeOutlineImage"]:
		app.profile.set_setting(key, true)
	app.changed()
	await frames()
	check(loaded.ok and app.kit.theme_images.has("ui") and app.kit.theme_images.has("background") and app.kit.theme_images.has("inside"), "a theme's pictures are used (%s)" % loaded.message)
	check(not app.kit.theme_images.has("outline"), "an unsafe path is left out")
	check(app.kit.theme_images.ui.fit == 3 and app.kit.pictures.texture(app.kit.theme_images.ui.file) != null, "with the theme's own fit")
	check(FileAccess.file_exists(folder.path_join("theme-images/ui.png")), "kept as files")
	for screen in ["main", "home", "settings"]:
		app.reset_to(screen)
		await frames(3)
	app.profile.set_setting("themeUiImage", false)
	app.changed()
	await frames()
	check(not app.kit.theme_images.has("ui"), "each can be switched off")
	GuyExtras.remove_theme(app.profile)
	for key in ["themeUiImage", "themeBackgroundImage", "themeInsideImage", "themeOutlineImage"]:
		app.profile.reset_setting(key)
	app.changed()
	app.reset_to("main")
	await frames()
	check(app.kit.theme_images.is_empty() and not DirAccess.dir_exists_absolute(folder.path_join("theme-images")), "removing the theme removes them")

func test_idle() -> void:
	app.reset_to("main")
	await frames()
	var fight: GuyFight = app.idle.fight
	for i in 4:
		app.idle.state = fight.idle_update(app.profile, 80.0, true, false)
	check(app.idle.state.active, "five quiet minutes start an idle fight")
	for i in 30:
		app.idle.update(app, 0.1)
	await frames(3)
	check(app.idle.state.shows and app.idle.state.left != "" and app.kit.buttons.is_empty(), "it covers the menu: %s vs %s" % [app.idle.state.get("left"), app.idle.state.get("right")])
	var tick := fight.snapshot()
	check(tick.fighters.size() >= 2, "with its two Guys")
	var started: int = app.screen_name.length()
	await tap(KEY_ENTER)
	check(app.screen_name == "main" and started > 0, "a key only wakes it")
	for i in 20:
		app.idle.update(app, 0.1)
	await frames()
	check(not app.idle.state.active, "and the menu returns")
	app.profile.set_setting("idleFightsInput", false)
	for i in 5:
		app.idle.state = fight.idle_update(app.profile, 80.0, true, false)
	check(not app.idle.state.active, "idle fights can be switched off")
	app.profile.reset_setting("idleFightsInput")
	app.profile.set_setting("testGuysEnabled", true)
	app.idle.force = true
	app.idle.update(app, 0.1)
	check(app.idle.state.shows, "Test Mode starts one at once")
	app.idle.grace = 0.0
	await tap(KEY_ENTER)
	for i in 20:
		app.idle.update(app, 0.1)
	app.profile.reset_setting("testGuysEnabled")
	await frames()

func test_battle_buttons() -> void:
	app.reset_to("main")
	app.go("button_positions")
	await frames()
	await press(52001)
	app.press(90004)
	await frames()
	check(app.profile.get_buttons().pause == Vector2(0, 100), "a preset places Pause")
	await press(52012)
	app.popup.number = "30"
	app.accept()
	await frames()
	check(app.profile.get_buttons().reset.x == 30 and reread().get_buttons().reset.x == 30, "a coordinate can be typed and is saved")
	await mouse(true, app.screen.box.position + app.screen.box.size / 2)
	await mouse(false, app.screen.box.position + app.screen.box.size / 2)
	await press(52020)
	await press(52021)
	check(app.profile.get_buttons().pause == Vector2(100, 0) and app.profile.get_buttons().reset == Vector2(100, 100), "Default restores them")
	app.reset_to("main")
	app.profile.set_pick(0, 0, CHEF)
	app.profile.set_pick(1, 0, KNIGHT)
	app.profile.set_setting("battleUiInput", "old")
	app.go("home")
	await frames()
	await press(22)
	await play_to_start()
	check(button(220) != null and button(52100) != null and button(52101) != null and button(52102) != null, "the Old battle UI has Pause, Reset, Speed Up and Hide UI")
	await press(52101)
	check(app.screen.fast, "Speed Up doubles the speed")
	await press(220)
	var at: int = app.screen.fight.get_tick()
	app.screen.process(app, 0.2)
	await frames()
	check(app.screen.paused and app.screen.fight.get_tick() == at and button(207) == null, "Pause holds the match without the card")
	await press(220)
	await press(52102)
	check(app.screen.ui_hidden and button(52100) == null, "Hide UI hides the rest")
	await press(52102)
	await press(52100)
	check(app.screen_name == "home", "Reset returns to Match Prep")
	app.profile.reset_setting("battleUiInput")
	app.reset_to("main")
	await frames()

func touch(down: bool, at: Vector2, finger := 0) -> void:
	var event := InputEventScreenTouch.new()
	event.index = finger
	event.pressed = down
	event.position = app.kit.point(at)
	app._input(event)
	await frames()

func test_touch() -> void:
	app.reset_to("main")
	var setup := GuyFightSetup.new()
	setup.open(app.profile, false)
	for i in 4:
		setup.leave(i)
	setup.join({"device": 5})
	setup.set_guy(0, CHEF)
	setup.set_computer(1, true)
	setup.set_guy(1, KNIGHT)
	setup.set("layout", "classic")
	check(app.start_fight(setup).is_empty(), "a Fight with a touch player starts")
	await frames()
	await play_to_start()
	await touch(true, Vector2(200, 600))
	var drag := InputEventScreenDrag.new()
	drag.index = 0
	drag.position = app.kit.point(Vector2(290, 600))
	app._input(drag)
	await frames()
	await touch(true, Vector2(1150, 650), 1)
	var state: Dictionary = app.screen.touch.state(app)
	check(state.joystick and state.attack and state.move.x > 0.9, "the joystick and Attack are read")
	var read: Dictionary = GuyInput.sample(app.profile, {"device": 5}, PackedInt32Array(), 0, null, [], 5, Vector2.ZERO, state)
	check(read.move_x > 0.9 and read.buttons & 1 == 1, "and move and attack the Guy")
	await touch(false, Vector2(290, 600))
	await touch(false, Vector2(1150, 650), 1)
	state = app.screen.touch.state(app)
	check(not state.joystick and not state.attack, "lifting the fingers releases them")
	app.cancel()
	await frames()
	await press(9)
	app.touch_seen = false
	app.reset_to("main")
	await frames()

func test_secret() -> void:
	app.reset_to("main")
	await frames()
	app.secret_allowed = true
	app.secret_count = 0
	app.profile.set_secret("egg", false)
	app.profile.set_secret("seen", false)
	check(not app.maybe_secret(), "one switch never starts it")
	var tries := 0
	while app.screen_name != "secret" and tries < 2:
		app.secret_last -= 1000
		app.maybe_secret()
		tries += 1
	await frames()
	check(app.screen_name == "secret" and app.profile.get_secret().visited, "quick switches do")
	app.secret_allowed = false
	await press(48001)
	check(app.screen.talking, "the tree speaks")
	await press(48002)
	check(app.screen.typed == app.screen.full.length(), "a press finishes the line")
	await press(48002)
	await press(48002)
	await press(48002)
	check(button(48003) != null and button(48004) != null, "then asks")
	await press(48003)
	check(app.profile.get_secret().egg and reread().get_secret().egg, "Yes gives the egg, which is saved")
	await press(48002)
	await press(48002)
	await press(48005)
	check(app.screen_name == "title", "Back leads to the title")
	app.reset_to("main")
	await frames()
	check(button(48010) != null, "the egg waits on the main menu")
	await press(48010)
	check(app.profile.pack_unlocked() and GuyData.guy(41).available, "and unlocks the pack's Guys")
	var names: Array = GuyStats.info(app.profile).achievements.filter(func(a): return a.done).map(func(a): return a.name)
	check(names.size() > 0, "with their achievement")
	for key in ["egg", "seen", "visited", "guys"]:
		app.profile.set_secret(key, false)
	GuyMods.apply(app.profile)
	app.kit.forget_guys()
	app.changed()
	app.reset_to("main")
	await frames()

func test_video() -> void:
	app.reset_to("main")
	app.go("stats")
	await frames()
	if OS.get_name() == "Windows":   # the game's own decoder is Windows Media Foundation; elsewhere Godot plays the Theora copy
		var video := GuyVideo.new()
		check(video.open(app.easter._file()), "the hidden video opens")
		var shown := video.advance(1.0)
		check(shown.playing and shown.has("frame") and video.audio() != null, "with a picture and sound")
	# the Theora copy, which the other platforms play
	check(load(app.easter.CLIP_THEORA) is VideoStream, "the Theora copy of the video loads")
	app.easter.force_theora = true
	app.easter.start(app)
	check(app.easter.active() and app.easter.theora != null, "the Theora copy is played when the game's decoder is missing")
	for i in 4:
		app.easter.update(app, 0.5)
	await frames(10)
	check(app.easter.active() and app.easter.theora != null and app.easter.theora.is_playing(), "and keeps playing")
	app.easter.stop()
	app.easter.force_theora = false
	await frames()
	check(not app.easter.active(), "and stops")
	for letter in [KEY_G, KEY_R, KEY_O, KEY_O, KEY_V, KEY_Y]:
		await tap(letter)
	check(app.easter.active(), "typing the word starts it")
	for i in 400:
		app.easter.update(app, 0.5)
		if not app.easter.active():
			break
	await frames()
	check(not app.easter.active() and app.screen_name == "stats", "and everything comes back")
	# video import: the game never downloads ffmpeg; it uses a copy in the data folder (or beside the game, or on the PATH)
	var tool := GuyFfmpeg.new()
	check(not tool.status(app.profile).mine, "no ffmpeg in the data folder at first")
	DirAccess.make_dir_recursive_absolute(folder.path_join("ffmpeg"))
	FileAccess.open(folder.path_join("ffmpeg").path_join("ffmpeg.exe" if OS.get_name() == "Windows" else "ffmpeg"), FileAccess.WRITE).store_string("not really ffmpeg")
	check(tool.status(app.profile).mine and tool.status(app.profile).found, "a copy put in the data folder is used")
	tool.remove(app.profile)
	check(not tool.status(app.profile).mine, "and can be removed")
	app.reset_to("main")
	await frames()

## Every enabled button of every screen is pressed once, from a fresh copy of the screen.
func sweep() -> void:
	var setup := GuyFightSetup.new()
	setup.open(app.profile, false)
	setup.join({"device": 1})
	setup.set_computer(1, true)
	var screens := ["title", "main", "game", "credits", "home", "picker", "match", "guy", "battle", "settings", "guypedia", "fight_select", "input_setup", "fight_teams", "layout_select", "challenges", "stats", "changelog", "mods", "maker", "guy_list", "creator", "music", "button_positions", "secret"]
	for name in screens:
		app.reset_to("main")
		app.go(name, name != "main", _data(name, setup))
		await frames(3)
		var ids: Array = app.kit.buttons.filter(func(b): return b.enabled).map(func(b): return b.id)
		for id in ids:
			if id in LEAVE_ALONE:
				continue
			app.reset_to("main")
			app.go(name, name != "main", _data(name, setup))
			app.profile.set_pick(0, 0, CHEF)
			await frames(2)
			if app.kit.find(id) == null:
				continue
			app.press(id)
			await frames(2)
			if app.join.is_open():
				app.join.rules.cancel()
				await frames()
			if not app.popup.is_empty():
				app.cancel()
				await frames()
			checks += 1

func _data(name: String, setup: GuyFightSetup) -> Dictionary:
	if name in ["input_setup", "fight_teams", "layout_select"]:
		return {"setup": setup}
	if name == "creator":
		var creator := GuyCreator.new()
		creator.open(app.profile, "", 0)
		return {"creator": creator, "from": "fight", "setup": setup}
	return {"team": 0, "slot": 0}

## Every setting that is offered does something: no row says it is only saved, no button says it is missing (GD-15).
func test_settings_wired() -> void:
	app.reset_to("main")
	await frames()
	await press(2)
	var bad := []
	for i in 8:
		await press(39900 + i)
		for round in 4:
			for id in app.screen.items:
				if app.screen.items[id].item.get("kind", "") == "fold":
					app.screen.open[id] = true
			app.changed()
			await frames()
		for line in app.screen.lines:
			var text := str(line.get("label", "")) + " " + str(line.get("desc", ""))
			if "does not use it yet" in text or "Not in this version yet" in text:
				bad.append("%s: %s" % [app.screen.TAB_NAMES[i], line.get("label", "")])
	check(bad.is_empty(), "every offered setting is used (not used: %s)" % ", ".join(bad))
	# the filters
	app.profile.set_setting("graphicsBrightness", 120.0)
	app.profile.set_setting("colorblindModeInput", "achromatopsia")
	app.changed()
	await frames()
	check(app.filter_layer != null and app.filter_layer.visible, "Brightness and the colorblind filter cover the screen")
	var gray: Array = app.colorblind_matrix("achromatopsia", 100)
	check(is_equal_approx(gray[0][0], 0.65) and is_equal_approx(gray[1], -0.15), "the colorblind matrix follows the web game")
	app.profile.reset_setting("graphicsBrightness")
	app.profile.reset_setting("colorblindModeInput")
	app.changed()
	await frames()
	check(not app.filter_layer.visible, "and go away at their defaults")
	app.profile.set_setting("areaOutlineThickness", 5.0)
	app.profile.set_setting("debugModeInput", true)
	app.changed()
	await frames()
	check(is_equal_approx(app.kit.get_meta("outline"), 5.0) and app.kit.get_meta("debug"), "the arena border and Debug Mode reach the arena")
	app.profile.reset_setting("areaOutlineThickness")
	app.profile.reset_setting("debugModeInput")
	app.profile.set_setting("confirmQuit", true)
	app.changed()
	app.reset_to("main")
	await frames()

## Keyboard shortcuts: rebinding in Settings (one key, no duplicates but Start and Pause) and what each key does.
func test_shortcuts() -> void:
	app.reset_to("main")
	await frames()
	await press(2)
	await press(39905)
	var row := -1
	for id in app.screen.items:
		if app.screen.items[id].item.get("id", "") == "shortcut-reset":
			row = id
	for round in 4:
		for id in app.screen.items:
			if app.screen.items[id].item.get("kind", "") == "fold":
				app.screen.open[id] = true
		app.changed()
		await frames()
	for id in app.screen.items:
		if app.screen.items[id].item.get("id", "") == "shortcut-reset":
			row = id
	check(row >= 0, "the Reset shortcut has a row")
	app.press(row)
	await frames()
	check(app.screen.shortcut == "reset", "a shortcut row waits for a key")
	await tap(KEY_N)
	check(app.screen.shortcut.is_empty() and str(reread().get_setting("shortcut-reset")).is_empty(), "N is Match Settings' key: not taken")
	app.press(row)
	await frames()
	await tap(KEY_T)
	check(reread().get_setting("shortcut-reset") == "KeyT", "T is saved as the web game's code")
	app.press(row)
	await frames()
	await tap(KEY_R)
	check(str(reread().get_setting("shortcut-reset")).is_empty(), "the default key is stored as the default")
	app.reset_to("main")
	await frames()
	await press(1)
	check(app.screen_name == "home", "Play opens Match Prep")
	app.kit.keyboard_focus = false
	await tap(KEY_N)
	check(app.screen_name == "match", "N opens Match Settings")
	app.reset_to("main")
	await frames()
	await press(1)
	app.kit.keyboard_focus = false
	await tap(KEY_M)
	check(app.screen_name == "settings", "M opens Settings")
	app.profile.set_setting("shortcutsEnabled", false)
	app.reset_to("main")
	await frames()
	await press(1)
	app.kit.keyboard_focus = false
	await tap(KEY_N)
	check(app.screen_name == "home", "shortcuts can be turned off")
	app.profile.reset_setting("shortcutsEnabled")
	app.reset_to("main")
	await frames()

## A finger on a phone: a tap presses when it lifts, a slide scrolls the list and presses nothing.
func finger(down: bool, at: Vector2) -> void:
	var touch := InputEventScreenTouch.new()
	touch.index = 0
	touch.pressed = down
	touch.position = app.kit.point(at)
	app._input(touch)
	var event := InputEventMouseButton.new()
	event.button_index = MOUSE_BUTTON_LEFT
	event.pressed = down
	event.device = InputEvent.DEVICE_ID_EMULATION
	event.position = app.kit.point(at)
	app._input(event)
	await frames()

func slide(from: Vector2, to: Vector2) -> void:
	var drag := InputEventScreenDrag.new()
	drag.index = 0
	drag.position = app.kit.point(to)
	drag.relative = app.kit.point(to) - app.kit.point(from)
	app._input(drag)
	await frames()

func test_touch_scroll() -> void:
	app.reset_to("home")
	await frames()
	await press(20000)
	check(app.screen_name == "picker", "the picker is open")
	var chef = button(1000 + CHEF)
	var at: Vector2 = chef.rect.get_center()
	await finger(true, at)
	check(app.screen_name == "picker", "a finger going down presses nothing yet")
	await slide(at, at + Vector2(0, -150))
	await slide(at + Vector2(0, -150), at + Vector2(0, -300))
	check(app.screen.offset > 0, "sliding the finger up scrolls the list down")
	await finger(false, at + Vector2(0, -300))
	check(app.screen_name == "picker", "lifting after a slide presses nothing")
	app.screen.offset = 0
	app.changed()
	await frames()
	chef = button(1000 + CHEF)
	at = chef.rect.get_center()
	await finger(true, at)
	await slide(at + Vector2(400, 300), at + Vector2(2, 1))
	await finger(false, at)
	check(app.screen_name == "home" and app.profile.get_pick(0, 0) == CHEF, "a tap chooses the Guy when the finger lifts")
	app.reset_to("main")
	await frames()
