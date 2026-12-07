## The tests' Guy pack: tests/reference/pack/mod.json (the numbers of the optional pack's three Guys, no names or art of its
## own) written to a folder with plain pictures, and named in GUY_FIGHTS_PACKS, as a pack in Mods beside the game would be.
## Works in exported builds too (the web and Android determinism runs).
extends RefCounted

static func install() -> String:
	# GF_TEST_WITH_PACKS: run the tests with a real pack folder instead (its names and pictures then differ from the references)
	var real := OS.get_environment("GF_TEST_WITH_PACKS")
	if not real.is_empty():
		OS.set_environment("GUY_FIGHTS_PACKS", real)
		return real
	var root := ProjectSettings.globalize_path("user://test-packs")
	var folder := root.path_join("TestPack")
	DirAccess.make_dir_recursive_absolute(folder.path_join("Sprites"))
	var manifest := FileAccess.open(folder.path_join("mod.json"), FileAccess.WRITE)
	manifest.store_buffer(FileAccess.get_file_as_bytes("res://tests/reference/pack/mod.json"))
	manifest.close()
	for pose in [["idle", Color8(90, 90, 200)], ["attack", Color8(200, 90, 90)], ["guard", Color8(90, 200, 90)]]:
		var image := Image.create_empty(32, 40, false, Image.FORMAT_RGB8)
		image.fill(pose[1])
		image.save_png(folder.path_join("Sprites/%s.png" % pose[0]))
	# its secret encounter, theme and music (pictures made here; the sound is the tests' tone, there when run from the project)
	for dir in ["Secret", "Meter", "Audio"]:
		DirAccess.make_dir_recursive_absolute(folder.path_join(dir))
	for picture in ["Secret/tree.png", "Secret/panel.png", "Secret/egg.png", "Meter/tp-meter.png", "Meter/tp-t.png", "Meter/tp-p.png", "Meter/tp-percent.png"]:
		var image := Image.create_empty(16, 16, false, Image.FORMAT_RGB8)
		image.fill(Color8(120, 160, 120))
		image.save_png(folder.path_join(picture))
	var tone := FileAccess.get_file_as_bytes("res://sim/Tests/Fixtures/audio/tone.ogg")
	if not tone.is_empty():
		var file := FileAccess.open(folder.path_join("Audio/tone.ogg"), FileAccess.WRITE)
		file.store_buffer(tone)
		file.close()
	OS.set_environment("GUY_FIGHTS_PACKS", root)
	return root
