extends SceneTree
## The Godot-side tests, headless:
##   godot --headless --path . --script res://tests/run_tests.gd [-- --only=data,player,harness,replays,mods]
## Everything is compared with what the C++/SDL3 game produced (tests/reference, recorded before that game was retired).
const Replay := preload("res://tests/replay.gd")
const REFERENCE := "res://tests/reference/"
const SAVE_KINDS := ["progress", "settings", "achievements", "stats"]

var failures := PackedStringArray()
var checks := 0

func _init() -> void:
	var only := ["data", "player", "harness", "replays", "mods"]
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--only="):
			only = argument.trim_prefix("--only=").split(",")
	if not ClassDB.class_exists("GuyFight"):
		print("FAIL the extension is not loaded (build it first: tools/build.ps1)")
		quit(1)
		return
	# The tests' Guy pack fills slots 41-43 (tests/test_pack.gd), as a pack in Mods beside the game would.
	preload("res://tests/test_pack.gd").install()
	var profile_folder := ProjectSettings.globalize_path("user://test-pack-profile")
	DirAccess.make_dir_recursive_absolute(profile_folder)
	GuyMods.open(profile_folder, "", false)
	# The order matters: sample mods add Guys for as long as the program runs, so they come last.
	if "data" in only:
		test_data()
	if "player" in only:
		preload("res://tests/player_files.gd").new(self).run()
	if "harness" in only:
		test_harness()
	if "replays" in only:
		test_replays()
	if "mods" in only:
		test_mods()
	for failure in failures:
		print("FAIL ", failure)
	print("%d checks, %d failed" % [checks, failures.size()])
	quit(0 if failures.is_empty() and checks > 0 else 1)

func check(ok: bool, message: String) -> void:
	checks += 1
	if not ok:
		failures.append(message)

func read(path: String) -> String:
	return FileAccess.get_file_as_bytes(path).get_string_from_utf8()

func same_text(mine: String, path: String, what: String) -> void:
	var expected := read(path)
	if mine == expected:
		check(true, "")
		return
	var a := mine.split("\n")
	var b := expected.split("\n")
	for i in maxi(a.size(), b.size()):
		if i >= a.size() or i >= b.size() or a[i] != b[i]:
			check(false, "%s differs at line %d: got '%s', expected '%s'" % [what, i + 1, a[i] if i < a.size() else "(end)", b[i] if i < b.size() else "(end)"])
			return
	check(false, what + " differs")

## Guy data and player files load unchanged, and the starting fight of the C++ game gives its hash.
func test_data() -> void:
	same_text(GuyFight.describe_roster(), REFERENCE + "data/roster.txt", "Guy data")
	for kind in SAVE_KINDS:
		same_text(GuyFight.rewrite_save(kind, read(REFERENCE + "data/%s.save" % kind)), REFERENCE + "data/%s.expected" % kind, kind + " file read and written again")
		check(GuyFight.rewrite_save(kind, "damaged \u0001 file") != read(REFERENCE + "data/%s.expected" % kind), "a damaged %s file is not accepted as the sample" % kind)
	var fight := GuyFight.new()
	check(fight.start("kind=default"), "the starting world")
	for i in 240:
		fight.step()
	var expected := read(REFERENCE + "data/smoke.txt").strip_edges()
	var mine := String.num_uint64(fight.state_hash())
	check(mine == expected, "smoke run state hash %s, expected %s" % [mine, expected])
	print("data: Guy data, %d player files, smoke run hash %s" % [SAVE_KINDS.size(), mine])

## The balance tools, run inside Godot, print what the C++ game's own tools print.
func test_harness() -> void:
	var out := ProjectSettings.globalize_path("res://build/harness")
	DirAccess.make_dir_recursive_absolute(out)
	for line in read(REFERENCE + "harness/list.txt").split("\n", false):
		var parts := line.strip_edges().split("|")
		var name := parts[0]
		var files := PackedStringArray([name + ".txt"])
		var arguments := PackedStringArray()
		for argument in parts[2].split(" ", false):
			if argument.begins_with("{out}"):
				var file := argument.trim_prefix("{out}")
				files.append(file)
				arguments.append(out.path_join(file))
			else:
				arguments.append(argument)
		var begin := Time.get_ticks_msec()
		var code: int = GuyFight.run_tool(parts[1], arguments, out.path_join(name + ".txt"))
		check(code == 0, "%s returned %d" % [name, code])
		for file in files:
			same_text(read(out.path_join(file)), REFERENCE + "harness/" + file, file)
		print("harness %s: %.1f s" % [name, (Time.get_ticks_msec() - begin) / 1000.0])

## Every recorded fight, hash compared after every tick.
func test_replays() -> void:
	var names := read(REFERENCE + "replays/index.txt").split("\n", false)
	var scratch := ProjectSettings.globalize_path("user://scratch")
	var mods := ProjectSettings.globalize_path("res://sim/Tests/Fixtures/pak")
	var identical := 0
	var total := 0
	var good := 0
	for name in names:
		var replay := Replay.new()
		if not replay.open(REFERENCE + "replays/%s.gfr" % name):
			check(false, "cannot read replay " + name)
			continue
		var fight := GuyFight.new()
		if not fight.start(replay.scenario, mods, scratch):
			check(false, "replay %s could not start: %s" % [name, fight.get_problem()])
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
		total += replay.tick_count
		if first == -2:
			good += 1
		check(first == -2, "replay %s differs first at tick %d of %d (%s)" % [name, first, replay.tick_count, replay.scenario])
	print("replays: %d of %d identical on every tick; %d of %d ticks identical" % [good, names.size(), identical, total])

## The C++ game's sample mods register the same Guys.
func test_mods() -> void:
	var mine: String = GuyFight.describe_mods(ProjectSettings.globalize_path("res://sim/Tests/Fixtures/pak"), ProjectSettings.globalize_path("user://scratch"))
	same_text(mine, REFERENCE + "data/mods.txt", "mod Guys")
	print("mods: %d Guys registered" % mine.split("\n", false).size())
