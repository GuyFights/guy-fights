## Plays the sounds a fight asks for, with the volumes and switches of Settings > Audio (Shared/Audio/Audio.cpp).
extends Node

const Pictures := preload("res://viewer/pictures.gd")
const VOICES := 16
var players: Array[AudioStreamPlayer] = []
var streams := {}
var paths := {}
var next := 0
var own_sudden: AudioStream  # the player's own Sudden Death sound

func _ready() -> void:
	paths = GuyData.sounds()
	for i in VOICES:
		var player := AudioStreamPlayer.new()
		add_child(player)
		players.append(player)

func _stream(file: String) -> AudioStream:
	if not streams.has(file):
		var path := Pictures.resource_path(file)
		if not ResourceLoader.exists(path):
			path = path.get_basename() + ".ogg"
		streams[file] = load(path) if ResourceLoader.exists(path) else null
	return streams[file]

func play(app: Node, key: String) -> void:
	var volume: float = _percent(app, "masterVolumeInput")
	if key in ["countdown", "roundEnd", "suddenDeath"]:
		var switch: String = {"countdown": "countdownSoundEnabled", "roundEnd": "roundEndSoundEnabled", "suddenDeath": "suddenSoundEnabled"}[key]
		if app.setting(switch) == false:
			return
		volume *= _percent(app, "matchVolumeInput")
	else:
		if app.setting("attackSoundEnabled") == false or (key == "hit" and app.setting("hitSoundEnabled") == false):
			return
		volume *= _percent(app, "attackVolumeInput")
	if volume <= 0 or not paths.has(key):
		return
	var stream: AudioStream = own_sudden if key == "suddenDeath" and own_sudden != null else _stream(paths[key])
	if stream == null:
		return
	var player := players[next]
	next = (next + 1) % players.size()
	player.stream = stream
	player.volume_db = linear_to_db(volume)
	player.play()

## One of the game's own sounds that no Guy owns, at the match volume.
func asset(app: Node, file: String, gain: float) -> void:
	var volume: float = _percent(app, "masterVolumeInput") * _percent(app, "matchVolumeInput") * gain
	if volume <= 0:
		return
	if not streams.has(file):
		if file.begins_with("res://"):
			streams[file] = load(file) if ResourceLoader.exists(file) else null
		else:
			# a sound of an installed Guy pack
			streams[file] = AudioStreamOggVorbis.load_from_file(file) if FileAccess.file_exists(file) else null
	if streams[file] == null:
		return
	var player := players[next]
	next = (next + 1) % players.size()
	player.stream = streams[file]
	player.volume_db = linear_to_db(volume)
	player.play()

## After the profile is opened or the custom sound changes.
func load_own(profile: GuyProfile) -> void:
	var file := GuyExtras.sudden_sound(profile)
	own_sudden = null if file.is_empty() else GuyMusic.load_stream(file)

func _percent(app: Node, id: String) -> float:
	var value = app.setting(id)
	return 1.0 if value == null else clampf(float(value) / 100.0, 0.0, 1.0)

func pause(paused: bool) -> void:
	for player in players:
		player.stream_paused = paused

func stop() -> void:
	for player in players:
		player.stop()
