extends SceneTree
## Loads a copy of a preferences folder, writes it to another folder and compares (tools/check_saves.ps1). Prints names,
## states and sizes only.

func _init() -> void:
	var from := ""
	var to := ""
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--from="):
			from = argument.trim_prefix("--from=")
		elif argument.begins_with("--to="):
			to = argument.trim_prefix("--to=")
	if from.is_empty() or to.is_empty():
		print("use --from=<folder> --to=<folder>")
		quit(2)
		return
	var files := GuyFiles.new()
	var report: Array = files.load_folder(from)
	var written: PackedStringArray = files.save_folder(to)
	var again := {}
	for item in GuyFiles.new().load_folder(to):
		again[item.file] = item.status
	var bad := 0
	for item in report:
		if item.status == "missing":
			continue
		var note := ""
		if item.file in written:
			var a := FileAccess.get_file_as_bytes(from.path_join(item.file))
			var b := FileAccess.get_file_as_bytes(to.path_join(item.file))
			note = "written back identical" if a == b else "written back in the current format (%d -> %d bytes)" % [a.size(), b.size()]
			if again.get(item.file) != "loaded":
				note += ", BUT DOES NOT LOAD AGAIN"
				bad += 1
		else:
			note = "not written"
		print("%-28s %-8s %s %s" % [item.file, item.status, item.detail, note])
	var known := report.map(func(item): return item.file)
	for name in DirAccess.get_files_at(from):
		if not name in known:
			print("%-28s %-8s %s" % [name, "ignored", "not a save file (log or leftover)"])
	# Writing what was just written must give the same bytes: the format is stable.
	var third := to + "-again"
	DirAccess.make_dir_recursive_absolute(third)
	var second := GuyFiles.new()
	second.load_folder(to)
	for name in second.save_folder(third):
		if FileAccess.get_file_as_bytes(to.path_join(name)) != FileAccess.get_file_as_bytes(third.path_join(name)):
			print("%s is not stable when saved twice" % name)
			bad += 1
	for name in DirAccess.get_files_at(third):
		DirAccess.remove_absolute(third.path_join(name))
	DirAccess.remove_absolute(third)
	print("%d problems" % bad)
	quit(0 if bad == 0 else 1)
