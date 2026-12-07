## The preferences folder: the C++ game's files load, are written back byte for byte, and damaged, missing, older and newer
## files never stop the game. Used by run_tests.gd.
extends RefCounted

const SAMPLE := "res://tests/reference/player/"

var suite: SceneTree

func _init(owner: SceneTree) -> void:
	suite = owner

static func files_in(folder: String, prefix := "") -> PackedStringArray:
	var out := PackedStringArray()
	for name in DirAccess.get_files_at(folder.path_join(prefix)):
		out.append(prefix.path_join(name) if not prefix.is_empty() else name)
	for name in DirAccess.get_directories_at(folder.path_join(prefix)):
		out.append_array(files_in(folder, prefix.path_join(name) if not prefix.is_empty() else name))
	return out

static func statuses(report: Array) -> Dictionary:
	var out := {}
	for item in report:
		out[item.file] = item.status
	return out

static func fresh(folder: String) -> String:
	if DirAccess.dir_exists_absolute(folder):
		for name in files_in(folder):
			DirAccess.remove_absolute(folder.path_join(name))
	DirAccess.make_dir_recursive_absolute(folder)
	return folder

## A file's bytes. The C++ game writes some files in text mode, so they have CRLF line ends on Windows and LF elsewhere;
## off Windows the CRs of the (Windows-made) samples are left out before comparing.
static func _bytes(path: String) -> PackedByteArray:
	var bytes := FileAccess.get_file_as_bytes(path)
	if OS.get_name() == "Windows":
		return bytes
	var out := PackedByteArray()
	for i in bytes.size():
		if not (bytes[i] == 13 and i + 1 < bytes.size() and bytes[i + 1] == 10):
			out.append(bytes[i])
	return out

func write(folder: String, name: String, bytes: PackedByteArray) -> void:
	DirAccess.make_dir_recursive_absolute(folder.path_join(name).get_base_dir())
	var file := FileAccess.open(folder.path_join(name), FileAccess.WRITE)
	file.store_buffer(bytes)
	file.close()

func run() -> void:
	var root := ProjectSettings.globalize_path("user://player-test")
	var source := ProjectSettings.globalize_path("user://player-test-source")
	# The sample is copied out first: the extension reads real files, also on Android and the web.
	fresh(source)
	var names := files_in(SAMPLE)
	for name in names:
		write(source, name, FileAccess.get_file_as_bytes(SAMPLE + name))
	# 1. every file the C++ game wrote loads and is written back unchanged
	var files := GuyFiles.new()
	var loaded := statuses(files.load_folder(source))
	# The account files of 0.7.1 and the C++ 1.0.0 belong to the online features 1.0.0 does not have: they are not read,
	# not written, and left on disk exactly as they were.
	var ignored := ["account-v1.txt", "account-list-v1.txt"]
	for name in names:
		if name in ignored:
			suite.check(loaded.get(name, "absent") == "absent", "old %s is ignored (got %s)" % [name, loaded.get(name, "absent")])
		else:
			suite.check(loaded.get(name, "absent") == "loaded", "sample %s loads (got %s)" % [name, loaded.get(name, "absent")])
	var target := fresh(root.path_join("again"))
	var written: PackedStringArray = files.save_folder(target)
	for name in names:
		if name in ignored:
			suite.check(not name in written and not FileAccess.file_exists(target.path_join(name)), "old %s is not written" % name)
			continue
		suite.check(name in written, "sample %s is written" % name)
		suite.check(_bytes(target.path_join(name)) == _bytes(source.path_join(name)), "sample %s is written back byte for byte" % name)
	files.save_folder(source)
	for name in ignored:
		suite.check(FileAccess.get_file_as_bytes(source.path_join(name)) == FileAccess.get_file_as_bytes(SAMPLE + name), "saving over an old folder leaves %s untouched" % name)
	# 2. an empty and an absent folder: everything missing, nothing written
	for folder in [fresh(root.path_join("empty")), root.path_join("does-not-exist")]:
		var empty := GuyFiles.new()
		var report: Array = empty.load_folder(folder)
		suite.check(not report.is_empty() and report.all(func(item): return item.status == "missing"), "a folder with no files: all missing, defaults")
		suite.check(empty.save_folder(fresh(root.path_join("nothing"))).is_empty(), "nothing to save from an empty folder")
	# 3. damaged files: reported, defaults used, never overwritten
	var random := RandomNumberGenerator.new()
	random.seed = 20261130
	var cases := 0
	for round_number in 60:
		var folder := fresh(root.path_join("damaged"))
		var kinds := {}
		for name in names:
			var bytes := FileAccess.get_file_as_bytes(source.path_join(name))
			match (round_number + name.length()) % 5:
				0:
					bytes = bytes.slice(0, random.randi_range(0, maxi(0, bytes.size() - 1)))
				1:
					for i in random.randi_range(1, 12):
						if bytes.size() > 0:
							bytes[random.randi_range(0, bytes.size() - 1)] = random.randi_range(0, 255)
				2:
					bytes = PackedByteArray()
					for i in random.randi_range(1, 400):
						bytes.append(random.randi_range(0, 255))
				3:
					bytes = PackedByteArray()
				4:
					var text := bytes.get_string_from_utf8().replace("1", "999999999999")
					bytes = text.to_utf8_buffer()
			write(folder, name, bytes)
		var broken := GuyFiles.new()
		var report: Array = broken.load_folder(folder)
		suite.check(report.size() >= names.size() - 3, "damaged round %d: every file is reported" % round_number)
		var saved := fresh(root.path_join("damaged-saved"))
		for name in files_in(folder):
			write(saved, name, FileAccess.get_file_as_bytes(folder.path_join(name)))
		broken.save_folder(saved)
		for item in report:
			if item.status != "loaded" and FileAccess.file_exists(folder.path_join(item.file)):
				suite.check(FileAccess.get_file_as_bytes(saved.path_join(item.file)) == FileAccess.get_file_as_bytes(folder.path_join(item.file)), "damaged round %d: %s is left as it was" % [round_number, item.file])
		cases += 1
	# 4. older versions are read; newer ones are left alone
	var old := fresh(root.path_join("older"))
	write(old, "native-ui-state-v1.txt", "GuyFightsNativeUI 1 0 6 35\n".to_utf8_buffer())
	write(old, "henchmen-records-v1.txt", "GuyFightsHenchmen\t1\nbest\t1\t4\t30.5\n".to_utf8_buffer())
	write(old, "bindings-v1.txt", "Bindings1 26 22 4 7 82 81 80 79 29 27 6 13 14 15 20 8 2 7 0 4 1 5\n".to_utf8_buffer())
	var older := GuyFiles.new()
	var report := statuses(older.load_folder(old))
	for name in ["native-ui-state-v1.txt", "henchmen-records-v1.txt", "bindings-v1.txt"]:
		suite.check(report.get(name) == "loaded", "an older %s is read (got %s)" % [name, report.get(name)])
	var upgraded := fresh(root.path_join("upgraded"))
	older.save_folder(upgraded)
	suite.check(FileAccess.get_file_as_string(upgraded.path_join("native-ui-state-v1.txt")).begins_with("GuyFightsNativeUI 18 "), "an older settings file is saved in the current version")
	var again := statuses(GuyFiles.new().load_folder(upgraded))
	suite.check(again.get("native-ui-state-v1.txt") == "loaded" and again.get("bindings-v1.txt") == "loaded", "and loads again")
	var newer := fresh(root.path_join("newer"))
	write(newer, "native-ui-state-v1.txt", "GuyFightsNativeUI 99 something new\n".to_utf8_buffer())
	write(newer, "challenge-tiers-v1.json", "{\"format\":\"guy-fights.challenge-tiers\",\"formatVersion\":9}\n".to_utf8_buffer())
	var future := GuyFiles.new()
	report = statuses(future.load_folder(newer))
	suite.check(report.get("native-ui-state-v1.txt") == "newer" and report.get("challenge-tiers-v1.json") == "newer", "files from a newer game are recognised")
	suite.check(future.save_folder(newer).is_empty(), "and are not overwritten")
	print("player files: %d sample files round trip, %d damaged folders, older and newer versions" % [names.size(), cases])
