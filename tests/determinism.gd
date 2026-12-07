extends Node
## The cross-platform determinism test, run inside the game on Windows, Android and the web (tools/determinism.ps1).
## Every recorded fight of tests/reference is replayed and the state hash compared after every tick, then the Guy data, the
## smoke run and the player files. The result is printed as lines starting "DETERMINISM", and in a web build also sent to the
## page's own server (POST result).
const Replay := preload("res://tests/replay.gd")
const REFERENCE := "res://tests/reference/"

var lines := PackedStringArray()

func say(text: String) -> void:
	var line := "DETERMINISM " + text
	lines.append(line)
	print(line)

func _ready() -> void:
	await run()

func run() -> void:
	var began := Time.get_ticks_msec()
	say("platform %s %s, %s" % [OS.get_name(), Engine.get_architecture_name(), "debug" if OS.is_debug_build() else "release"])
	if not ClassDB.class_exists("GuyFight"):
		say("RESULT failed: the extension is not loaded")
		return finish(1)
	var problems := 0
	# the tests' Guy pack fills slots 41-43, as in tests/run_tests.gd
	preload("res://tests/test_pack.gd").install()
	var profile_folder := ProjectSettings.globalize_path("user://test-pack-profile")
	DirAccess.make_dir_recursive_absolute(profile_folder)
	GuyMods.open(profile_folder, "", false)
	var data_ok := GuyFight.describe_roster() == FileAccess.get_file_as_string(REFERENCE + "data/roster.txt")
	var smoke := GuyFight.new()
	smoke.start("kind=default")
	for i in 240:
		smoke.step()
	var smoke_hash := String.num_uint64(smoke.state_hash())
	var smoke_ok := smoke_hash == FileAccess.get_file_as_string(REFERENCE + "data/smoke.txt").strip_edges()
	say("guy data %s; smoke run hash %s %s" % ["equal" if data_ok else "DIFFERS", smoke_hash, "equal" if smoke_ok else "DIFFERS"])
	problems += int(not data_ok) + int(not smoke_ok)
	# The sample mods are copied to a real folder: the simulation reads files, not the packed project.
	var mods := ProjectSettings.globalize_path("user://determinism-mods")
	DirAccess.make_dir_recursive_absolute(mods)
	for name in DirAccess.get_files_at(REFERENCE + "mods"):
		var file := FileAccess.open(mods.path_join(name), FileAccess.WRITE)
		file.store_buffer(FileAccess.get_file_as_bytes(REFERENCE + "mods/" + name))
		file.close()
	var scratch := ProjectSettings.globalize_path("user://determinism-scratch")
	var names := FileAccess.get_file_as_string(REFERENCE + "replays/index.txt").split("\n", false)
	var identical := 0
	var total := 0
	var good := 0
	var last_yield := Time.get_ticks_msec()
	for index in names.size():
		var name := names[index]
		var replay := Replay.new()
		var fight := GuyFight.new()
		if not replay.open(REFERENCE + "replays/%s.gfr" % name) or not fight.start(replay.scenario, mods, scratch):
			say("replay %s could not start %s" % [name, fight.get_problem()])
			problems += 1
			continue
		var first := -1 if fight.state_hash() != replay.first_hash else -2
		var tick := 0
		while first == -2 and tick < replay.tick_count:
			var expected: int = replay.feed(fight)
			fight.step()
			if fight.state_hash() == expected:
				identical += 1
			else:
				first = tick
			tick += 1
			if Time.get_ticks_msec() - last_yield > 200:
				await get_tree().process_frame   # keep the page and the app responsive
				last_yield = Time.get_ticks_msec()
		total += replay.tick_count
		if first == -2:
			good += 1
		else:
			problems += 1
			say("replay %s DIFFERS first at tick %d of %d (%s)" % [name, first, replay.tick_count, replay.scenario])
		if index % 50 == 49:
			say("progress %d of %d" % [index + 1, names.size()])
	say("replays %d of %d identical; ticks %d of %d identical" % [good, names.size(), identical, total])
	# Time per tick of the heaviest fight, for the performance table.
	var heavy := GuyFight.new()
	heavy.start("kind=heavy")
	var times := PackedFloat64Array()
	for i in 3000:
		var start := Time.get_ticks_usec()
		heavy.step()
		times.append((Time.get_ticks_usec() - start) / 1000.0)
		if Time.get_ticks_msec() - last_yield > 200:
			await get_tree().process_frame
			last_yield = Time.get_ticks_msec()
	var sum := 0.0
	for value in times:
		sum += value
	times.sort()
	say("heavy fight tick ms: average %.4f, 99th %.3f, worst %.3f; hash %s" % [sum / times.size(), times[int(times.size() * 0.99)], times[-1], String.num_uint64(heavy.state_hash())])
	say("seconds %d" % ((Time.get_ticks_msec() - began) / 1000))
	say("RESULT %s" % ("passed" if problems == 0 and good == names.size() else "failed: %d problems" % problems))
	finish(0 if problems == 0 else 1)

func finish(code: int) -> void:
	if OS.has_feature("web"):
		var request := HTTPRequest.new()
		add_child(request)
		request.request(str(JavaScriptBridge.eval("new URL('result', window.location.href).href")), PackedStringArray(), HTTPClient.METHOD_POST, "\n".join(lines))
		await request.request_completed
		return
	get_tree().quit(code)
