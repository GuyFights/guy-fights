## The Music Player (MusicScreen.cpp). The compact players on the menus are in mini_player.gd.
extends RefCounted

const Mini := preload("res://menus/mini_player.gd")
const REPEATS := ["Off", "Playlist", "One track"]
const SORTS := ["Title", "Artist", "Duration", "Recently added"]
const TABS := ["Imported Music", "Playlists", "Queue", "Options"]
const AREA := Rect2(20, 396, 1240, 384)

var windowed := true
var backdrop := true
var view := 2
var shown := ""          # the playlist whose songs are listed
var sort := 0
var search := ""
var offset := 0.0
var most := 0.0
var removing := ""       # a playlist asked about
var info := {}
var listed: Array = []   # the imported tracks as the buttons number them
var rows := {}           # button index -> the y of its row
var ffmpeg := GuyFfmpeg.new()
var ffmpeg_status := ""

static func clock(seconds: float) -> String:
	if is_nan(seconds) or is_inf(seconds) or seconds < 0:
		return "—"
	return "%d:%02d" % [int(seconds) / 60, int(seconds) % 60]

static func shorten(s: String, limit: int) -> String:
	return s if s.length() <= limit else s.left(limit - 3) + "..."

func _check(kit: RefCounted, id: int, r: Rect2, on: bool) -> void:
	kit.button(id, "", r, true, on, 0)
	kit.rounded(r, 2, kit.ACCENT)
	if not on:
		kit.rounded(r.grow(-1), 1, kit.WHITE)
	else:
		for i in 3:
			kit.line(r.position + Vector2(5, 11 + i), r.position + Vector2(10, 16 + i), Color.WHITE, 1.0, false)
			kit.line(r.position + Vector2(10, 16 + i), r.position + Vector2(19, 5 + i), Color.WHITE, 1.0, false)

func _small(app: Node, id: int, label: String, x: float, y: float, w: float, on := true, picked := false) -> void:
	rows[app.kit.buttons.size()] = y + offset
	app.kit.button(id, label, Rect2(x, y, w, 34), on, picked, 12)

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	info = app.music.info(shown)
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text("Music Player", 44, 40, 24)
	kit.button(99, "Close", Rect2(1172, 32, 64, 44), true, false, 14)
	if info.is_empty():
		kit.text("The Music Player is unavailable because no sound device was found.", 44, 110, 16, kit.MUTED)
		return
	# now playing
	kit.rounded(Rect2(44, 92, 1192, 176), 6, kit.PANEL)
	kit.text("Now playing", 64, 102, 12, kit.MUTED)
	kit.text(shorten(info.label, 70), 64, 120, 24)
	kit.text(shorten(info.artist, 80), 64, 154, 14, kit.MUTED)
	var length: float = info.duration
	var bar := Rect2(64, 184, 860, 12)
	kit.rounded(bar, 5, Color8(176, 196, 208))
	if length > 0:
		var at := bar.size.x * clampf(info.position / length, 0.0, 1.0)
		kit.rounded(Rect2(bar.position, Vector2(at, bar.size.y)), 5, kit.ACCENT)
		kit.rounded(Rect2(bar.position.x + at - 6, bar.position.y - 4, 12, 20), 4, kit.BORDER)
	kit.button(Mini.SEEK, "", Rect2(bar.position.x, bar.position.y - 8, bar.size.x, bar.size.y + 16), length > 0, false, 0)
	app.slider(Mini.SEEK_DRAG, Rect2(bar.position.x - 6, bar.position.y - 8, bar.size.x + 12, bar.size.y + 16), bar)
	kit.text("%s / %s" % [clock(info.position), clock(length) if length > 0 else "—"], 940, 180, 14)
	kit.button(Mini.PREV, "", Rect2(64, 210, 70, 40), true, false, 12)
	kit.button(Mini.TOGGLE, "", Rect2(142, 210, 90, 40), true, false, 12)
	kit.button(Mini.NEXT, "", Rect2(240, 210, 70, 40), true, false, 12)
	kit.button(Mini.STOP, "", Rect2(318, 210, 70, 40), true, false, 12)
	Mini.icon(kit, Rect2(64, 210, 70, 40), 0)
	Mini.icon(kit, Rect2(142, 210, 90, 40), 3 if info.playing else 2)
	Mini.icon(kit, Rect2(240, 210, 70, 40), 1)
	Mini.icon(kit, Rect2(318, 210, 70, 40), 4)
	_check(kit, 44010, Rect2(410, 218, 24, 24), info.shuffle)
	kit.text("Shuffle", 442, 221, 14)
	kit.text("Repeat", 556, 221, 14)
	kit.button(44011, REPEATS[info.repeat], Rect2(620, 210, 150, 40), true, false, 13)
	_check(kit, 44012, Rect2(800, 218, 24, 24), info.muted)
	kit.text("Mute music", 832, 221, 14)
	kit.button(44013, "Player music volume: %d%%" % roundi(info.volume * 100), Rect2(980, 202, 236, 26), true, false, 12)
	var track := Rect2(992, 238, 212, 8)
	kit.rounded(track, 4, Color8(176, 196, 208))
	var at: float = track.size.x * clampf(info.volume, 0.0, 1.0)
	kit.rounded(Rect2(track.position, Vector2(at, 8)), 4, kit.ACCENT)
	kit.rounded(Rect2(track.position.x + at - 6, track.position.y - 5, 12, 18), 4, kit.BORDER)
	app.slider(Mini.VOLUME_DRAG, Rect2(track.position.x - 8, track.position.y - 9, track.size.x + 16, 26), track)
	kit.text(info.message, 44, 276, 12, kit.MUTED)
	kit.text("Playlists and queue for", 44, 306, 14)
	kit.button(44014, "Fights" if info.fight_view else "Menus", Rect2(238, 296, 150, 36), true, false, 13)
	var order := [2, 1, 0, 3]
	for slot in 4:
		kit.button(44020 + order[slot], TABS[order[slot]], Rect2(44 + slot * 150, 344, 142, 38), true, order[slot] == view, 13)
	kit.line(Vector2(44, 392), Vector2(1236, 392), kit.DIVIDER)
	kit.clip(AREA)
	rows = {}
	var y := 408.0 - offset
	match view:
		0: y = _imported(app, y)
		1: y = _playlists(app, y)
		2: y = _queue(app, y)
		_: y = _options(app, y)
	kit.clip(null)
	most = maxf(0.0, ceilf(y + offset - 770))
	offset = clampf(offset, 0, most)
	if not removing.is_empty():
		var name := "this playlist"
		for list in info.playlists:
			if list.id == removing:
				name = "\"%s\"" % list.name
		app.modal("Remove Playlist?")
		kit.paragraph("Remove %s? The songs stay in Imported Music." % name, 434, 284, 412, 16, kit.INK, 1.4)
		kit.button(86990, "Remove", Rect2(434, 516, 200, 48), true, false, 15)
		kit.button(86991, "Cancel", Rect2(646, 516, 200, 48), true, false, 15)

func _imported(app: Node, y: float) -> float:
	var kit: RefCounted = app.kit
	kit.button(44030, "Import tracks", Rect2(44, y, 180, 38), true, false, 13)
	kit.text("Sort", 244, y + 10, 13)
	kit.button(44031, SORTS[sort], Rect2(286, y, 190, 38), true, false, 13)
	kit.button(44032, "Search tracks" if search.is_empty() else "Search: " + shorten(search, 24), Rect2(496, y, 280, 38), true, false, 13)
	if not search.is_empty():
		kit.button(44033, "Clear", Rect2(784, y, 80, 38), true, false, 12)
	y += 50
	var tool := ffmpeg.status(app.profile)
	y = kit.paragraph("Local files are played from where they are on this computer and are never copied or uploaded. MP3, WAV, OGG and FLAC are supported. MP4 and WebM videos are turned into audio on this computer" + (" with ffmpeg." if tool.found else " once ffmpeg is there: see Options > Video import."), 44, y, 1150, 12, kit.MUTED) + 10
	listed = app.music.tracks(search, sort)
	if listed.is_empty():
		kit.text("No tracks yet. Import some music." if info.library == 0 else "No tracks match your search.", 44, y + 6, 14, kit.MUTED)
	for i in listed.size():
		var t: Dictionary = listed[i]
		var line: String = t.label + ("" if t.artist.is_empty() else " — " + t.artist) + " · " + clock(t.duration) + " · " + ("ready" if t.ready else "reselect file")
		kit.text(shorten(line, 92), 44, y + 11, 13)
		var base := 62000 + i * 5
		_small(app, base, "Play", 760, y, 70)
		_small(app, base + 1, "Queue", 838, y, 70)
		_small(app, base + 2, "Play next", 916, y, 100)
		_small(app, base + 3, "Add to playlist", 1024, y, 150)
		if not t.built_in:
			_small(app, base + 4, "Remove", 1180, y, 56)
		y += 42
	return y

func _shown_list() -> Dictionary:
	for list in info.playlists:
		if list.id == info.shown:
			return list
	return {}

func _playlists(app: Node, y: float) -> float:
	var kit: RefCounted = app.kit
	kit.button(44042, "Create playlist", Rect2(44, y, 170, 38), true, false, 12)
	y += 52
	for i in mini(info.playlists.size(), 200):
		var list: Dictionary = info.playlists[i]
		kit.text(shorten(list.name, 34), 44, y + 9, 15)
		kit.text("%d %s" % [list.count, "song" if list.count == 1 else "songs"], 420, y + 11, 13, kit.MUTED)
		var base := 86100 + i * 4
		_small(app, base, "Show", 640, y, 80, true, list.id == info.shown)
		_small(app, base + 1, "Play", 728, y, 80, list.count > 0)
		_small(app, base + 2, "Add to Queue", 816, y, 140, list.count > 0)
		_small(app, base + 3, "Remove", 964, y, 100, not list.built_in)
		y += 44
	y += 14
	var chosen := _shown_list()
	if chosen.is_empty():
		return y
	kit.line(Vector2(44, y - 6), Vector2(1236, y - 6), kit.DIVIDER)
	kit.text("Songs in " + shorten(chosen.name, 50), 44, y + 2, 18)
	kit.button(44043, "Rename playlist", Rect2(860, y - 6, 180, 36), not chosen.built_in, false, 12)
	kit.button(44044, "Duplicate playlist", Rect2(1048, y - 6, 188, 36), true, false, 12)
	y += 44
	var songs: PackedStringArray = chosen.songs
	if songs.is_empty():
		kit.text("This playlist is empty. Add songs from Imported Music.", 44, y + 6, 14, kit.MUTED)
	for i in songs.size():
		kit.text(shorten("%d. %s" % [i + 1, songs[i]], 92), 44, y + 11, 13)
		var base := 78000 + i * 4
		_small(app, base, "Up", 980, y, 60)
		_small(app, base + 1, "Down", 1048, y, 70)
		_small(app, base + 2, "Remove", 1126, y, 90)
		y += 42
	return y

func _queue(app: Node, y: float) -> float:
	var kit: RefCounted = app.kit
	kit.text("Now playing", 44, y + 2, 18)
	y += 32
	kit.text(shorten(info.label, 80) if info.label != "No track selected" else "Nothing is playing", 44, y, 15)
	y += 24
	kit.text("Playlist: none" if info.playing_playlist.is_empty() else "Playlist: " + shorten(info.playing_playlist, 60), 44, y, 13, kit.MUTED)
	y += 34
	kit.text("Up next", 44, y + 2, 18)
	var queue: PackedStringArray = info.queue
	kit.button(44050, "Clear queue", Rect2(1076, y - 6, 160, 36), not queue.is_empty(), false, 12)
	y += 44
	if queue.is_empty():
		kit.text("The queue is empty. Use Queue on a track in Imported Music.", 44, y + 6, 14, kit.MUTED)
	for i in queue.size():
		kit.text(shorten("%d. %s" % [i + 1, queue[i]], 92), 44, y + 11, 13)
		var base := 82000 + i * 4
		_small(app, base, "Up", 980, y, 60)
		_small(app, base + 1, "Down", 1048, y, 70)
		_small(app, base + 2, "Remove", 1126, y, 90)
		y += 42
	return y

func _options(app: Node, y: float) -> float:
	var kit: RefCounted = app.kit
	kit.button(44060, "Reset music settings", Rect2(44, y, 380, 40), true, false, 13)
	y += 50
	y = kit.paragraph("Restore the music settings for menus and fights. Imported songs and personal playlists are kept.", 44, y, 1150, 12, kit.MUTED) + 10
	kit.button(44061, "Fade (seconds): %.1f" % info.fade, Rect2(44, y, 300, 40), true, false, 13)
	kit.button(44062, "Crossfade (seconds): %.1f" % info.crossfade, Rect2(360, y, 320, 40), true, false, 13)
	y += 58
	kit.text("Battle playback", 44, y, 18)
	y += 34
	kit.text("During a fight", 44, y + 11, 14)
	kit.button(44063, "Stop the music" if info.fight_mode == 0 else "Play the fight playlist", Rect2(200, y, 320, 40), true, false, 13)
	y += 52
	for entry in [[44064, info.pause_game, "Pause music with the game", 36], [44065, info.stop_match, "Stop after a match", 36], [44066, info["continue"], "Continue the fight playlist between matches", 44]]:
		_check(kit, entry[0], Rect2(44, y, 24, 24), entry[1])
		kit.text(entry[2], 78, y + 3, 14)
		y += entry[3]
	y = kit.paragraph("Master Volume and Music volume also apply. Attack and match sounds keep their independent game settings.", 44, y, 1150, 12, kit.MUTED) + 16
	kit.text("Local storage", 44, y, 18)
	y += 30
	y = kit.paragraph("Audio files are never uploaded with saves. Playlist metadata is kept on this computer; choose the local files again if you move or delete them.", 44, y, 1150, 12, kit.MUTED) + 16
	return _video_import(app, y)

## The Video import block at the end of the Options tab (FfmpegSetup.cpp).
func _video_import(app: Node, y: float) -> float:
	var kit: RefCounted = app.kit
	kit.text("Video import (ffmpeg)", 44, y, 18)
	y += 30
	var tool := ffmpeg.status(app.profile)
	var body := "ffmpeg turns MP4 and WebM videos into audio on this computer. The game does not come with it: put ffmpeg.exe in a folder named ffmpeg beside GuyFights.exe, or install ffmpeg so it is on your PATH, then import the videos."
	if tool.found:
		body = "ffmpeg is in the game's data folder, so MP4 and WebM videos can be imported into the Music Player." if tool.mine else "ffmpeg was found, so MP4 and WebM videos can be imported into the Music Player."
	y = kit.paragraph(body, 44, y, 1150, 12, kit.MUTED) + 8
	if tool.mine:
		kit.button(44072, "Remove ffmpeg", Rect2(44, y, 220, 40), true, false, 13)
		y += 52
	if not ffmpeg_status.is_empty():
		y = kit.paragraph(ffmpeg_status, 44, y, 1150, 12, kit.MUTED) + 8
	return y

func _setting(app: Node, key: String, value: float) -> void:
	app.music.act("setting", key, value)

func press(app: Node, id: int) -> void:
	if not removing.is_empty():
		if id == 86990:
			app.music.act("delete", removing)
			if shown == removing:
				shown = ""
		if id == 86990 or id == 86991 or id == 99:
			removing = ""
			app.kit.buttons = []
			app.kit.focus = 0
		return
	info = app.music.info(shown)
	if id == 99:
		app.back()
	elif id == 44010:
		_setting(app, "shuffle", 0.0 if info.shuffle else 1.0)
	elif id == 44012:
		_setting(app, "muted", 0.0 if info.muted else 1.0)
	elif id == 44011:
		app.choose("Repeat", REPEATS, info.repeat, func(i): _setting(app, "repeat", i))
	elif id == 44013:
		app.ask_number("Player music volume (%)", roundi(info.volume * 100), 0, 100, func(v): _setting(app, "volume", v / 100.0))
	elif id == 44014:
		app.choose("Playlists and queue for", ["Menus", "Fights"], int(info.fight_view), func(i): app.music.act("view", i))
	elif id >= 44020 and id < 44024:
		view = id - 44020
		offset = 0
	elif id == 44030:
		app.pick_files("Import tracks", PackedStringArray(["*.mp3, *.ogg, *.wav, *.flac, *.mp4, *.m4v, *.webm ; Audio and video files", "* ; All files"]), func(files): app.music.import_files(files))
	elif id == 44072:
		ffmpeg_status = ffmpeg.remove(app.profile)
	elif id == 44031:
		app.choose("Sort", SORTS, sort, func(i): sort = i)
	elif id == 44032:
		app.ask_text("Search tracks", search, "Type part of a title, artist or album.", func(v): search = v)
	elif id == 44033:
		search = ""
	elif id >= 86100 and id < 86900:
		var index := (id - 86100) / 4
		if index >= info.playlists.size():
			return
		var list: Dictionary = info.playlists[index]
		match (id - 86100) % 4:
			0: shown = list.id
			1: app.music.act("play_playlist", list.id)
			2: app.music.act("queue_playlist", list.id)
			3:
				if not list.built_in:
					removing = list.id
					app.kit.buttons = []
					app.kit.focus = 1
	elif id == 44042:
		app.ask_text("Create playlist", "", "Type a name for the playlist.", func(v): shown = app.music.act("create", v))
	elif id == 44043:
		var chosen := _shown_list()
		app.ask_text("Rename playlist", chosen.name, "Type a name for the playlist.", func(v): app.music.act("rename", chosen.id, v))
	elif id == 44044:
		var copy: String = app.music.act("duplicate", info.shown)
		if not copy.is_empty():
			shown = copy
	elif id == 44050:
		app.music.act("clear_queue")
	elif id == 44060:
		app.music.act("reset")
	elif id == 44061:
		app.ask_number("Fade (seconds)", info.fade, 0, 3, func(v): _setting(app, "fade", v))
	elif id == 44062:
		app.ask_number("Crossfade (seconds)", info.crossfade, 0, 8, func(v): _setting(app, "crossfade", v))
	elif id == 44063:
		app.choose("During a fight", ["Stop the music", "Play the fight playlist"], info.fight_mode, func(i): _setting(app, "fightMode", i))
	elif id == 44064:
		_setting(app, "pauseWithGame", 0.0 if info.pause_game else 1.0)
	elif id == 44065:
		_setting(app, "stopAfterMatch", 0.0 if info.stop_match else 1.0)
	elif id == 44066:
		_setting(app, "continueBetweenMatches", 0.0 if info["continue"] else 1.0)
	elif id >= 62000 and id < 78000:
		var index := (id - 62000) / 5
		if index >= listed.size():
			return
		var track: String = listed[index].id
		match (id - 62000) % 5:
			0: app.music.act("play", track)
			1: app.music.act("queue", track, 0)
			2: app.music.act("queue", track, 1)
			3: app.music.act("add", track, info.shown)
			4: app.music.act("remove", track)
	elif id >= 78000 and id < 82000:
		var index := (id - 78000) / 4
		match (id - 78000) % 4:
			0: app.music.act("reorder", info.shown, index * 2)
			1: app.music.act("reorder", info.shown, index * 2 + 1)
			2: app.music.act("remove_from", info.shown, index)
	elif id >= 82000 and id < 86000:
		var index := (id - 82000) / 4
		match (id - 82000) % 4:
			0: app.music.act("reorder", "queue", index * 2)
			1: app.music.act("reorder", "queue", index * 2 + 1)
			2: app.music.act("remove_queued", index)

func cancel(app: Node) -> void:
	press(app, 86991 if not removing.is_empty() else 99)

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step, 0, most)

func show_focus(app: Node) -> void:
	if rows.has(app.kit.focus):
		offset = clampf(offset, rows[app.kit.focus] + 42 - 770, rows[app.kit.focus] - 408)
		offset = clampf(offset, 0, most)
