## Reads a "GFRP" version 2 replay (format: extension/Replay.hpp) and feeds it to a GuyFight.
extends RefCounted

var scenario := ""
var first_hash := 0
var tick_count := 0
var _file: FileAccess

## Returns false if the file cannot be read.
func open(path: String) -> bool:
	_file = FileAccess.open(path, FileAccess.READ)
	if _file == null or _file.get_buffer(4).get_string_from_ascii() != "GFRP" or _file.get_32() != 2:
		return false
	scenario = _file.get_buffer(_file.get_32()).get_string_from_utf8()
	first_hash = _file.get_64()
	tick_count = _file.get_32()
	return true

## Gives the fight this tick's inputs (call once per tick, before step()) and returns the expected hash after that tick.
func feed(fight: Object) -> int:
	if _file.get_8() != 0:
		var players := _file.get_8()
		fight.set_player_count(players)
		for fighter in range(-1, players):
			var move_x := _file.get_double()
			var move_y := _file.get_double()
			var aim_x := _file.get_double()
			var aim_y := _file.get_double()
			fight.set_input(fighter, move_x, move_y, aim_x, aim_y, _file.get_16())
	return _file.get_64()
