extends SceneTree
## Accepts this build's results as the new reference, for when the rules were changed ON PURPOSE (a fork with other
## numbers, a new Guy behaviour). It rewrites tests/reference so that tests/run_tests.gd and tools/determinism.ps1 pass
## again, and prints what changed:
##   godot --headless --path . --script res://tools/rerecord.gd
## Each recorded fight keeps its scenario and its player inputs; only the hashes are recorded again, so a fight that now
## ends sooner or later is still compared for the same number of ticks. Check the changes with git diff before you commit.
## Run it on Windows; then run tools/determinism.ps1 to see that the other platforms agree with the new reference.
const REFERENCE := "res://tests/reference/"
const SAVE_KINDS := ["progress", "settings", "achievements", "stats"]

var changed := PackedStringArray()

func _init() -> void:
	if not ClassDB.class_exists("GuyFight"):
		print("the extension is not loaded (build it first: tools/build.ps1)")
		quit(1)
		return
	preload("res://tests/test_pack.gd").install()
	var profile_folder := ProjectSettings.globalize_path("user://test-pack-profile")
	DirAccess.make_dir_recursive_absolute(profile_folder)
	GuyMods.open(profile_folder, "", false)
	_write("data/roster.txt", GuyFight.describe_roster())
	for kind in SAVE_KINDS:
		_write("data/%s.expected" % kind, GuyFight.rewrite_save(kind, _read("data/%s.save" % kind)))
	var fight := GuyFight.new()
	fight.start("kind=default")
	for i in 240:
		fight.step()
	_write("data/smoke.txt", String.num_uint64(fight.state_hash()))
	_harness()
	_replays()
	# last: the sample mods add Guys for as long as the program runs
	_write("data/mods.txt", GuyFight.describe_mods(ProjectSettings.globalize_path("res://sim/Tests/Fixtures/pak"), ProjectSettings.globalize_path("user://scratch")))
	print("%d reference files changed" % changed.size())
	for file in changed:
		print("  ", file)
	quit(0)

func _read(file: String) -> String:
	return FileAccess.get_file_as_bytes(REFERENCE + file).get_string_from_utf8()

func _write(file: String, text: String) -> void:
	if _read(file) == text:
		return
	var out := FileAccess.open(REFERENCE + file, FileAccess.WRITE)
	out.store_buffer(text.to_utf8_buffer())
	out.close()
	changed.append(file)

## The balance tools' printouts (tests/reference/harness/list.txt says which tool writes which files).
func _harness() -> void:
	var out := ProjectSettings.globalize_path("res://build/harness")
	DirAccess.make_dir_recursive_absolute(out)
	for line in _read("harness/list.txt").split("\n", false):
		var parts := line.strip_edges().split("|")
		var files := PackedStringArray([parts[0] + ".txt"])
		var arguments := PackedStringArray()
		for argument in parts[2].split(" ", false):
			if argument.begins_with("{out}"):
				files.append(argument.trim_prefix("{out}"))
				arguments.append(out.path_join(argument.trim_prefix("{out}")))
			else:
				arguments.append(argument)
		GuyFight.run_tool(parts[1], arguments, out.path_join(parts[0] + ".txt"))
		for file in files:
			_write("harness/" + file, FileAccess.get_file_as_bytes(out.path_join(file)).get_string_from_utf8())

## Every recorded fight (format: extension/Replay.hpp, "GFRP" version 2), played again with its own inputs.
func _replays() -> void:
	var scratch := ProjectSettings.globalize_path("user://scratch")
	var mods := ProjectSettings.globalize_path("res://sim/Tests/Fixtures/pak")
	for name in _read("replays/index.txt").split("\n", false):
		var path: String = REFERENCE + "replays/%s.gfr" % name
		var src := FileAccess.open(path, FileAccess.READ)
		if src == null or src.get_buffer(4).get_string_from_ascii() != "GFRP" or src.get_32() != 2:
			print("cannot read ", path)
			continue
		var scenario_bytes := src.get_buffer(src.get_32())
		var old_first := src.get_64()
		var ticks := src.get_32()
		var fight := GuyFight.new()
		if not fight.start(scenario_bytes.get_string_from_utf8(), mods, scratch):
			print("%s could not start: %s" % [name, fight.get_problem()])
			continue
		var out := StreamPeerBuffer.new()
		out.big_endian = src.big_endian
		out.put_data("GFRP".to_ascii_buffer())
		out.put_u32(2)
		out.put_u32(scenario_bytes.size())
		out.put_data(scenario_bytes)
		out.put_u64(fight.state_hash())
		out.put_u32(ticks)
		var differs := fight.state_hash() != old_first
		for t in ticks:
			var flag := src.get_8()
			out.put_u8(flag)
			if flag != 0:
				var players := src.get_8()
				out.put_u8(players)
				fight.set_player_count(players)
				for fighter in range(-1, players):
					var v := [src.get_double(), src.get_double(), src.get_double(), src.get_double()]
					var buttons := src.get_16()
					for x in v:
						out.put_double(x)
					out.put_u16(buttons)
					fight.set_input(fighter, v[0], v[1], v[2], v[3], buttons)
			var old_hash := src.get_64()
			fight.step()
			out.put_u64(fight.state_hash())
			differs = differs or fight.state_hash() != old_hash
		src.close()
		# GF_RERECORD_FORCE=1 writes every replay, to check that this writer gives the same bytes (git then shows no change)
		if differs or OS.get_environment("GF_RERECORD_FORCE") == "1":
			var file := FileAccess.open(path, FileAccess.WRITE)
			file.store_buffer(out.data_array)
			file.close()
		if differs:
			changed.append("replays/%s.gfr" % name)
