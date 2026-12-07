extends Node2D
## The game's menus, ported screen by screen from the C++ game's Assets/UI. This node holds the screens, passes input to
## them, shows pop-ups, applies the theme and saves the player's files.
##   godot --path . [-- --profile=<folder>] [--screen=<name>] [--shot=<png>]
## Player files: by default a folder of this version's own (user://preferences). The C++ game's folder is never written;
## its files can be copied in from Settings.

const Kit := preload("res://menus/kit.gd")
const Backdrop := preload("res://menus/backdrop.gd")
const Sound := preload("res://menus/sound.gd")
const Join := preload("res://menus/join.gd")
const Keys := preload("res://menus/keys.gd")
const Mini := preload("res://menus/mini_player.gd")
const Idle := preload("res://menus/idle.gd")
const Easter := preload("res://menus/easter.gd")
const Shortcuts := preload("res://menus/shortcuts.gd")
const SCREENS := {
	"title": preload("res://menus/screens/title.gd"),
	"main": preload("res://menus/screens/main.gd"),
	"game": preload("res://menus/screens/game_choice.gd"),
	"credits": preload("res://menus/screens/credits.gd"),
	"home": preload("res://menus/screens/home.gd"),
	"picker": preload("res://menus/screens/picker.gd"),
	"match": preload("res://menus/screens/match_settings.gd"),
	"guy": preload("res://menus/screens/guy_edit.gd"),
	"battle": preload("res://menus/screens/battle.gd"),
	"settings": preload("res://menus/screens/settings.gd"),
	"guypedia": preload("res://menus/screens/guypedia.gd"),
	"fight_select": preload("res://menus/screens/fight_select.gd"),
	"input_setup": preload("res://menus/screens/input_setup.gd"),
	"fight_teams": preload("res://menus/screens/fight_teams.gd"),
	"layout_select": preload("res://menus/screens/layout_select.gd"),
	"challenges": preload("res://menus/screens/challenges.gd"),
	"stats": preload("res://menus/screens/stats.gd"),
	"changelog": preload("res://menus/screens/changelog.gd"),
	"mods": preload("res://menus/screens/mods.gd"),
	"maker": preload("res://menus/screens/maker.gd"),
	"guy_list": preload("res://menus/screens/guy_list.gd"),
	"creator": preload("res://menus/screens/creator.gd"),
	"music": preload("res://menus/screens/music.gd"),
	"button_positions": preload("res://menus/screens/button_positions.gd"),
	"secret": preload("res://menus/screens/secret.gd"),
}
const VERSION := "1.0.0"
const SDL_FOLDER := "GuyFights/Recode-Development"

var profile := GuyProfile.new()
var profile_folder := ""
var kit: RefCounted
var backdrop := Backdrop.new()
var sound := Sound.new()
var screen: RefCounted
var screen_name := ""
var stack: Array = []
var popup := {}            # {title, options: [labels], selected, then: Callable} or {title, number, low, high, then}
var scroll := {}           # per screen and list
var notice_text := ""
var shot_path := ""
var shot_at := 90       # the frame --shot= is taken on
var shot_frames := 0
var unsaved := false
var time := 0.0
var themes: Array = []
var language := "en"         # the language in use
var pack := {}               # the installed Guy pack (GuyMods.pack()): {id, name, folder, info}; empty without one
var icon_state := -1         # which window icon is set: -1 none yet, 0 plain, 1 outlined
var theme_stamps := {}       # a theme picture's file -> when it was written
const LANGUAGES := ["en", "es", "fr", "de", "pl", "it", "pt", "nl", "uk", "ru", "tr", "ja", "zh", "ar"]
const FITS := ["cover", "contain", "original", "tile"]
var last_report: Array = []
var pad_axes := Vector2i.ZERO
var repeat_at := 0.0
var mouse_buttons := 0      # held, by the game's numbers: bit 0 left, 1 middle, 2 right
var keys_down := {}         # held, by SDL scancode
var join := Join.new()
var challenge_input := {}    # the input chosen for the Challenges, kept until the game closes
var pads: Array = []         # the connected controllers, in the order the game numbers them
var chosen_file := ""        # set by tests: what the next file dialog answers
var music := GuyMusic.new()
var idle := Idle.new()
var easter := Easter.new()
var opened_link := ""        # the last web address asked for (the tests read it)
var secret_allowed := OS.get_environment("GUY_FIGHTS_NO_SECRET").is_empty()
var secret_count := 0        # quick switches between the title and Match Prep
var secret_last := -100000
var touch_seen := false      # a finger has touched the screen: the matches show their touch controls
var touch_waiting := false   # a finger went down on a button: it is pressed when the finger lifts, unless it slid
var touch_press := Vector2.ZERO  # where (content can start left of 0, so this is no marker by itself)
var touch_slid := 0.0        # how far the first finger has got from where it went down, in content units
var touch_start := Vector2.ZERO  # where the first finger went down, and where it was last
var touch_last := Vector2.ZERO
var touch_rest := 0.0        # the part of a finger's scroll that is not a whole unit yet
var music_host := Node.new()
var sliders := {}            # id -> the track a dragged button runs along, as last drawn
var dragging := 0            # the slider being dragged
var bars := []               # sliders drawn inside rows this frame: {area, track, apply}
var drag_bar := {}
const BAR_DRAG := 90091

func _ready() -> void:
	kit = Kit.new(get_canvas_item())
	themes = GuyData.themes()
	add_child(sound)
	add_child(music_host)
	var start := "title"
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--profile="):
			profile_folder = argument.trim_prefix("--profile=")
		elif argument.begins_with("--screen="):
			start = argument.trim_prefix("--screen=")
		elif argument.begins_with("--shot="):
			shot_path = argument.trim_prefix("--shot=")
		elif argument.begins_with("--shot-frames="):
			shot_at = maxi(1, argument.trim_prefix("--shot-frames=").to_int())
	if profile_folder.is_empty():
		profile_folder = OS.get_environment("GF_PROFILE")
	if profile_folder.is_empty():
		profile_folder = ProjectSettings.globalize_path("user://preferences")
	open_profile(profile_folder)
	get_window().min_size = Vector2i(640, 400)
	get_tree().auto_accept_quit = false
	pads = Array(Input.get_connected_joypads())
	Input.joy_connection_changed.connect(func(device, connected):
		var removed := -1 if connected else pads.find(device)
		pads = Array(Input.get_connected_joypads())
		if removed >= 0 and screen != null and screen.has_method("pad_removed"):
			screen.pad_removed(self, removed))
	go(start, false)

func open_profile(folder: String) -> void:
	profile = GuyProfile.new()
	kit.profile = profile
	DirAccess.make_dir_recursive_absolute(folder)
	# The mods first: a saved pick may name a mod's Guy.
	# no packs come with the game (a Guy pack sits in Mods beside it; GuyMods finds it)
	GuyMods.open(folder, "", false)
	_open_pack()
	last_report = profile.open(folder)
	GuyMods.apply(profile)
	GuySkins.apply(profile)
	kit.forget_guys()
	sound.load_own(profile)
	apply_preferences()
	music.open(profile, music_host, _bundled_music())

## The tracks tied to a place: Guitar Guy's song, and the room, menu and fight music of an installed Guy pack.
func _bundled_music() -> Dictionary:
	var out := {"guitar": "res://assets/Guys/GuitarGuy/Audio/song.ogg"}
	var music_files = pack_info("music", {})
	if music_files is Dictionary:
		for use in ["room", "menu", "fight"]:
			var file := pack_file(str(music_files.get(use, "")))
			if not file.is_empty():
				out[use] = file
	return out

## Reads the installed Guy pack (Mods/<pack> beside the game): its font and translations come with it.
func _open_pack() -> void:
	pack = GuyMods.pack()
	var font := pack_file(str(pack_info("font", "")))
	if font.is_empty():
		kit.fonts["dialogue"] = kit.fonts["bold"]
	else:
		var file := FontFile.new()
		kit.fonts["dialogue"] = file if file.load_dynamic_font(font) == OK else kit.fonts["bold"]
	kit.set_meta("pack_tp", pack_file(str(pack_info("tpMeter", ""))))
	language = ""   # read the words again, with the pack's own

## A value from the installed pack's "pack" section.
func pack_info(key: String, fallback: Variant = null) -> Variant:
	var info = pack.get("info", {})
	return info.get(key, fallback) if info is Dictionary else fallback

## A file of the installed pack, as an absolute path; "" when there is no pack, or the name leaves its folder or is missing.
func pack_file(relative: String) -> String:
	if pack.is_empty() or relative.is_empty() or relative.is_absolute_path() or ".." in relative.split("/") or "\\" in relative or ":" in relative:
		return ""
	var file: String = str(pack.folder).path_join(relative)
	return file if FileAccess.file_exists(file) or DirAccess.dir_exists_absolute(file) else ""

## The pack's secret encounter, when the pack has one with all its pictures and sounds; {} otherwise.
func pack_secret() -> Dictionary:
	var secret = pack_info("secret", {})
	if not secret is Dictionary or not secret.get("lines") is Dictionary:
		return {}
	var out := {"lines": secret.lines}
	for key in ["tree", "panel", "blip", "eggSound", "eggIcon"]:
		out[key] = pack_file(str(secret.get(key, "")))
		if out[key].is_empty():
			return {}
	return out

## What the music needs to know about this frame.
func tick_music(delta: float) -> void:
	var battle := screen_name == "battle"
	var now := {"secret": screen_name == "secret", "video": easter.active(), "battle": battle, "from_pause": screen_name == "music" and not stack.is_empty() and stack.back()[0] == "battle",
		"pack_theme": kit.theme_colors.get("pack", false)}
	if battle:
		now.merge({"counting": screen.countdown > 0, "paused": screen.paused, "finished": screen.snapshot.get("finished", false)})
		now.merge(screen.fight.get_guitar())
	music.tick(delta, now)

## Title <-> Match Prep switches (maybeStartSecret in the C++ game): an 85% chance on the second quick switch, certain on
## the third. True when the screen went somewhere else.
func maybe_secret() -> bool:
	if not secret_allowed or screen_name == "secret" or pack_secret().is_empty():
		return false
	var test: bool = setting("testGuysEnabled") == true
	if test and setting("deltaSecretDisabledInTest") == true:
		return false
	var record: Dictionary = profile.get_secret()
	if not test and record.egg and record.seen:
		return false
	var now := Time.get_ticks_msec()
	var gap := now - secret_last
	if secret_count > 0 and gap < 200:
		return false
	if gap > 45000:
		secret_count = 0
	secret_last = now
	secret_count += 1
	if secret_count < 2:
		return false
	if secret_count >= 3 or randf() < 0.85:
		secret_count = 0
		enter_secret()
		return true
	return false

func enter_secret() -> void:
	profile.set_secret("visited", true)
	if setting("testGuysEnabled") != true:
		profile.set_secret("seen", true)
	GuyStats.event(profile, "tree")
	changed()
	profile.save()
	stack.clear()
	go("secret", false)

## The egg on the title screen: it plays its sound and unlocks the pack's Guys the first time.
func take_egg() -> void:
	var secret := pack_secret()
	if secret.is_empty():
		return
	sound.asset(self, secret.eggSound, 1.0)
	if profile.pack_unlocked():
		return
	profile.set_secret("guys", true)
	GuyStats.event(profile, "pack")
	GuyMods.apply(profile)
	kit.forget_guys()
	changed()
	profile.save()

func open_link(address: String) -> void:
	opened_link = address
	if DisplayServer.get_name() != "headless":
		OS.shell_open(address)

## A picture file of the player's own that may have been written anew is read again.
func fresh_picture(file: String) -> void:
	if file.is_empty():
		return
	var written := FileAccess.get_modified_time(file) * 1000000 + FileAccess.get_size(file)
	if theme_stamps.get(file, written) != written:
		kit.pictures.forget(file)
	theme_stamps[file] = written

## A slider of the screen being drawn: the button `id` can be dragged along `track`.
func slider(id: int, area: Rect2, track: Rect2) -> void:
	kit.button(id, "", area, true, false, 0)
	sliders[id] = track

const POPUP_SLIDER := 90090   # the slider of a number dialog
const SLIDER_RANGE := 5000.0  # wider ranges are typed, not dragged

## One step of a number dialog: whole numbers on wide ranges, finer ones on narrow ranges.
func _step_of(low: float, high: float) -> float:
	return 1.0 if high - low > 20 else (0.05 if high - low > 3 else 0.01)

func _nudge(direction: int) -> void:
	var step := _step_of(popup.low, popup.high)
	popup.number = _plain(snappedf(clampf(str(popup.number).to_float() + direction * step, popup.low, popup.high), 0.01))
	popup.fresh = false

## A slider drawn inside a row: dragging it calls `apply` with a position from 0 to 1.
func bar(area: Rect2, track: Rect2, apply: Callable) -> void:
	bars.append({"area": area, "track": track, "apply": apply})

func _drag() -> void:
	if dragging == BAR_DRAG:
		var at := clampf((kit.mouse.x - drag_bar.track.position.x) / maxf(1.0, drag_bar.track.size.x), 0.0, 1.0)
		drag_bar.apply.call(at)
		return
	var track: Rect2 = sliders[dragging]
	var at := clampf((kit.mouse.x - track.position.x) / maxf(1.0, track.size.x), 0.0, 1.0)
	if dragging == POPUP_SLIDER:
		var step := _step_of(popup.low, popup.high)
		popup.number = _plain(snappedf(popup.low + at * (popup.high - popup.low), step))
		popup.fresh = false
		return
	if dragging == Mini.SEEK_DRAG:
		music.act("seek", at)
	elif dragging == Mini.VOLUME_DRAG:
		music.act("setting", "volume", roundf(at * 100) / 100.0)

func _music_press(id: int) -> void:
	match id:
		Mini.PREV: music.act("previous")
		Mini.TOGGLE: music.act("toggle")
		Mini.NEXT: music.act("next")
		Mini.STOP: music.act("stop")
		Mini.OPEN:
			if screen_name != "music":
				go("music")
		_:
			dragging = Mini.SEEK_DRAG if id == Mini.SEEK else id
			if sliders.has(dragging):
				_drag()
			dragging = 0

## The packs that come with the game, listed on the Mods screen: their mod.json, put where ordinary files can be read.
## A mod was added, removed, switched or set.
func mods_changed() -> void:
	kit.forget_guys()
	changed()

## Asks for one or more files and calls then(paths).
func pick_files(title: String, filters: PackedStringArray, then: Callable) -> void:
	if not chosen_file.is_empty():
		var file := chosen_file
		chosen_file = ""
		then.call(PackedStringArray([file]))
		return
	if DisplayServer.get_name() == "headless":
		return
	keys_down.clear()
	mouse_buttons = 0
	if DisplayServer.has_feature(DisplayServer.FEATURE_NATIVE_DIALOG_FILE):
		DisplayServer.file_dialog_show(title, "", "", false, DisplayServer.FILE_DIALOG_MODE_OPEN_FILES, filters, func(ok: bool, paths: PackedStringArray, _filter: int):
			if ok and not paths.is_empty():
				then.call_deferred(paths))
		return
	var dialog := FileDialog.new()
	dialog.title = title
	dialog.access = FileDialog.ACCESS_FILESYSTEM
	dialog.file_mode = FileDialog.FILE_MODE_OPEN_FILES
	dialog.filters = filters
	dialog.files_selected.connect(func(paths):
		then.call(paths)
		dialog.queue_free())
	dialog.canceled.connect(dialog.queue_free)
	add_child(dialog)
	dialog.popup_centered(Vector2i(800, 560))

## Asks for a file with the system's own dialog (or Godot's where there is none) and calls then(path).
func pick_file(title: String, filters: PackedStringArray, save: bool, suggested: String, then: Callable) -> void:
	if not chosen_file.is_empty():
		var file := chosen_file
		chosen_file = ""
		then.call(file)
		return
	if DisplayServer.get_name() == "headless":
		return
	keys_down.clear()
	mouse_buttons = 0
	if DisplayServer.has_feature(DisplayServer.FEATURE_NATIVE_DIALOG_FILE):
		var kind := DisplayServer.FILE_DIALOG_MODE_SAVE_FILE if save else DisplayServer.FILE_DIALOG_MODE_OPEN_FILE
		DisplayServer.file_dialog_show(title, "", suggested, false, kind, filters, func(ok: bool, paths: PackedStringArray, _filter: int):
			if ok and not paths.is_empty():
				then.call_deferred(paths[0]))
		return
	var dialog := FileDialog.new()
	dialog.title = title
	dialog.access = FileDialog.ACCESS_FILESYSTEM
	dialog.file_mode = FileDialog.FILE_MODE_SAVE_FILE if save else FileDialog.FILE_MODE_OPEN_FILE
	dialog.filters = filters
	dialog.current_file = suggested
	dialog.file_selected.connect(func(path):
		then.call(path)
		dialog.queue_free())
	dialog.canceled.connect(dialog.queue_free)
	add_child(dialog)
	dialog.popup_centered(Vector2i(800, 560))

func _exit_tree() -> void:
	music.close()
	if kit != null:
		kit.free_layers()

func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_CLOSE_REQUEST:
		save_now()
		get_tree().quit()
	elif what == NOTIFICATION_APPLICATION_FOCUS_OUT:
		keys_down.clear()
		mouse_buttons = 0
		# Keep the game in focus: a match goes on while another window is used
		if screen != null and screen.has_method("focus_lost") and setting("keepFocusInput") != true:
			screen.focus_lost(self)

# ---- Settings and saving ---------------------------------------------------------------------------------------------
func setting(id: String):
	return profile.get_setting(id)

func apply_preferences() -> void:
	var style = setting("themeStyleInput")
	var mode = setting("themeModeInput")
	var dark: bool = mode == "dark" or (mode != "light" and DisplayServer.is_dark_mode_supported() and DisplayServer.is_dark_mode())
	var wanted := "%s-%s" % [style, "dark" if dark else "light"]
	var found: Dictionary = themes[0]
	for t in themes:
		if t.id == wanted:
			found = t
	var custom := GuyExtras.theme(profile)
	kit.theme_colors = (found if custom.is_empty() else custom).duplicate()
	# A color the player picked replaces the theme's; Default follows the theme.
	for pair in [["backgroundColor", "background"], ["insideColor", "inside"], ["outlineColor", "outline"]]:
		if not profile.is_default(pair[0]):
			kit.theme_colors[pair[1]] = Color.hex(int(setting(pair[0])) << 8 | 0xff)
	# the Brightness under each color (Advanced · Color wheel) sets how light it is
	for pair in [["backgroundBrightness", "background"], ["insideBrightness", "inside"], ["outlineBrightness", "outline"]]:
		if not profile.is_default(pair[0]) and kit.theme_colors.has(pair[1]):
			var c: Color = kit.theme_colors[pair[1]]
			c.v = clampf(float(setting(pair[0])) / 100.0, 0.0, 1.0)
			kit.theme_colors[pair[1]] = c
	kit.set_meta("outline", float(setting("areaOutlineThickness")))
	kit.set_meta("debug", setting("debugModeInput") == true)
	_theme_pictures(custom)
	_apply_language()
	_apply_filter()
	var device := str(setting("audioOutputDevice"))
	var wanted_device := device if not device.is_empty() and device in AudioServer.get_output_device_list() else "Default"
	if AudioServer.output_device != wanted_device:
		AudioServer.output_device = wanted_device
	_apply_window_icon(dark)
	if shot_path.is_empty() and DisplayServer.get_name() != "headless":
		var unlimited: bool = setting("graphicsUnlimited") == true
		DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_ENABLED if setting("graphicsVsync") != false and not unlimited else DisplayServer.VSYNC_DISABLED)
		var fps = setting("fpsInput")
		Engine.max_fps = 0 if unlimited else (int(fps) if fps != null and setting("graphicsVsync") == false else 0)
	get_viewport().canvas_item_default_texture_filter = Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_NEAREST if setting("textureFiltering") == "pixel" else Viewport.DEFAULT_CANVAS_ITEM_TEXTURE_FILTER_LINEAR

## The color filters of the web game: the colorblind matrices, then Brightness and Contrast, over the whole picture.
const COLORBLIND := {
	"protanopia": {"rgb": [.65, .35, 0, .45, .55, 0, .8, -.8, 1], "amount": 1.0},
	"protanomaly": {"rgb": [.65, .35, 0, .45, .55, 0, .8, -.8, 1], "amount": .6},
	"deuteranopia": {"rgb": [.5, .5, 0, .4, .6, 0, .9, -.9, 1], "amount": 1.0},
	"deuteranomaly": {"rgb": [.5, .5, 0, .4, .6, 0, .9, -.9, 1], "amount": .6},
	"tritanopia": {"rgb": [1, .65, -.65, 0, .8, .2, 0, .25, .75], "amount": 1.0},
	"tritanomaly": {"rgb": [1, .65, -.65, 0, .8, .2, 0, .25, .75], "amount": .6},
	"achromatopsia": {"gray": [.5, .35, .15], "contrast": 1.3, "amount": 1.0},
	"achromatomaly": {"gray": [.5, .35, .15], "contrast": 1.2, "amount": .7},
	"blue-cone-monochromacy": {"gray": [.25, .4, .35], "contrast": 1.3, "amount": 1.0},
	"other-monochromacy": {"gray": [.5, .35, .15], "contrast": 1.2, "amount": 1.0},
}
const FILTER_SHADER := """shader_type canvas_item;
uniform sampler2D screen: hint_screen_texture, filter_nearest;
uniform mat3 colors;
uniform vec3 bias;
uniform float brightness = 1.0;
uniform float contrast = 1.0;
void fragment() {
	vec3 c = texture(screen, SCREEN_UV).rgb * brightness;
	c = (c - 0.5) * contrast + 0.5;
	COLOR = vec4(clamp(colors * clamp(c, 0.0, 1.0) + bias, 0.0, 1.0), 1.0);
}
"""
var filter_layer: CanvasLayer

## The 3x3 color matrix (rows) and bias of a colorblind filter at a strength from 0 to 100 (colorblindMatrix in game.js).
static func colorblind_matrix(kind: String, strength: float) -> Array:
	var preset: Dictionary = COLORBLIND.get(kind, {})
	var amount := clampf(strength, 0.0, 100.0) / 100.0 * float(preset.get("amount", 0.0))
	var identity := [1, 0, 0, 0, 1, 0, 0, 0, 1]
	var rgb: Array = identity
	if preset.has("rgb"):
		rgb = preset.rgb
	elif preset.has("gray"):
		rgb = []
		for i in 9:
			rgb.append(preset.gray[i % 3] * float(preset.get("contrast", 1.0)))
	var bias := (1.0 - float(preset.get("contrast", 1.0))) / 2.0 if preset.has("gray") else 0.0
	var m := []
	for i in 9:
		m.append(identity[i] * (1.0 - amount) + rgb[i] * amount)
	return [m, bias * amount]

func _apply_filter() -> void:
	var cb := colorblind_matrix(str(setting("colorblindModeInput")), float(setting("colorblindStrengthInput")))
	var m: Array = cb[0]
	var brightness := float(setting("graphicsBrightness")) / 100.0
	var contrast := float(setting("graphicsContrast")) / 100.0
	var plain: bool = m == [1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0] and is_equal_approx(brightness, 1.0) and is_equal_approx(contrast, 1.0)
	if plain:
		if filter_layer != null:
			filter_layer.visible = false
		return
	if filter_layer == null:
		filter_layer = CanvasLayer.new()
		filter_layer.layer = 127
		var rect := ColorRect.new()
		rect.set_anchors_preset(Control.PRESET_FULL_RECT)
		rect.mouse_filter = Control.MOUSE_FILTER_IGNORE
		var material := ShaderMaterial.new()
		material.shader = Shader.new()
		material.shader.code = FILTER_SHADER
		rect.material = material
		filter_layer.add_child(rect)
		add_child(filter_layer)
	filter_layer.visible = true
	var material: ShaderMaterial = filter_layer.get_child(0).material
	# mat3 takes columns: column j holds row 0, 1 and 2 of that column
	material.set_shader_parameter("colors", Basis(Vector3(m[0], m[3], m[6]), Vector3(m[1], m[4], m[7]), Vector3(m[2], m[5], m[8])))
	material.set_shader_parameter("bias", Vector3.ONE * float(cb[1]))
	material.set_shader_parameter("brightness", brightness)
	material.set_shader_parameter("contrast", contrast)

## The pictures of a custom theme that are switched on (Frontend::applyPreferences).
func _theme_pictures(custom: Dictionary) -> void:
	var use := {}
	var images: Dictionary = custom.get("images", {})
	for entry in [["ui", "themeUiImage", "backgroundImageFit"], ["background", "themeBackgroundImage", "backgroundImageFit"], ["inside", "themeInsideImage", "insideImageFit"], ["outline", "themeOutlineImage", "outlineImageFit"]]:
		if not images.has(entry[0]) or setting(entry[1]) != true:
			continue
		var file: String = images[entry[0]]
		var written := FileAccess.get_modified_time(file) * 1000000 + FileAccess.get_size(file)
		if theme_stamps.get(file, written) != written:
			kit.pictures.forget(file)
		theme_stamps[file] = written
		var chosen := maxi(0, FITS.find(str(setting(entry[2]))))
		# the theme may say how its own picture fits; outside the arena the setting decides
		if entry[0] != "background":
			chosen = custom.get("fits", {}).get(entry[0], chosen)
		use[entry[0]] = {"file": file, "fit": chosen}
	kit.theme_images = use

## The window's icon: the outlined one on a dark theme or when asked, the plain one otherwise (WindowIcon.hpp).
## Where the system keeps the icon of the program (macOS, phones, a web page) the setting is not shown and nothing is set.
func _apply_window_icon(dark: bool) -> void:
	if DisplayServer.get_name() == "headless" or OS.get_name() not in ["Windows", "Linux"]:
		return
	var option := str(setting("windowIconOutline"))
	var outline: bool = option == "on" or (option != "off" and dark)
	if int(outline) == icon_state:
		return
	icon_state = int(outline)
	var file := "res://assets/UI/Icons/window-icon-256-%s.png" % ("outline" if outline else "plain")
	var texture = load(file)
	if texture is Texture2D:
		DisplayServer.set_icon(texture.get_image())

## Settings, Game, Language. "auto" follows the computer's language when the game has it.
func _apply_language() -> void:
	var code := str(setting("gameLanguage"))
	if code == "auto" or code.is_empty():
		var system := OS.get_locale_language()
		code = system if system in LANGUAGES else "en"
	if code == language:
		return
	language = code
	kit.words = {}
	if code != "en" and code in LANGUAGES:
		var table = JSON.parse_string(FileAccess.get_file_as_string("res://assets/Localization/%s.json" % code))
		if table is Dictionary and table.get("strings") is Dictionary:
			kit.words = table.strings
		var own = pack_info("translations", {})
		if own is Dictionary and own.get(code) is Dictionary:
			kit.words = kit.words.duplicate()
			kit.words.merge(own[code], true)

## Something the player changed: applied now, saved at the end of the frame (unless Autosave is off).
func changed() -> void:
	unsaved = true
	apply_preferences()

func save_now() -> void:
	if setting("autosaveEnabledInput") != false:
		profile.save()
	unsaved = false

## The C++ game's preferences folder on this computer, if it has one.
func sdl_folder() -> String:
	var base := OS.get_environment("APPDATA") if OS.get_name() == "Windows" else OS.get_data_dir()
	var folder := base.path_join(SDL_FOLDER)
	return folder if DirAccess.dir_exists_absolute(folder) else ""

## Copies the C++ game's own files into this version's folder (the originals are only read).
func import_saves(from: String) -> int:
	var count := 0
	var names := Array(DirAccess.get_files_at(from)).map(func(n): return n)
	if DirAccess.dir_exists_absolute(from.path_join("layouts")):
		for name in DirAccess.get_files_at(from.path_join("layouts")):
			names.append("layouts/" + name)
	DirAccess.make_dir_recursive_absolute(profile_folder.path_join("layouts"))
	count += _copy_folder(from.path_join("Mods"), profile_folder.path_join("Mods"))
	count += _copy_folder(from.path_join("skins"), profile_folder.path_join("skins"))
	count += _copy_folder(from.path_join("theme-images"), profile_folder.path_join("theme-images"))
	for ending in ["mp3", "ogg", "wav", "flac"]:
		var own: String = "sudden-death-sound." + ending
		if FileAccess.file_exists(from.path_join(own)) and DirAccess.copy_absolute(from.path_join(own), profile_folder.path_join(own)) == OK:
			count += 1
	for name in names:
		if name.ends_with(".txt") and name in ["account-log.txt", "account-v1.txt", "account-list-v1.txt", "last-error.txt"]:
			continue
		if not (name.ends_with(".txt") or name.ends_with(".json")):
			continue
		if DirAccess.copy_absolute(from.path_join(name), profile_folder.path_join(name)) == OK:
			count += 1
	open_profile(profile_folder)
	# The skin list names files by their full path: point it at the copies.
	GuySkins.localize(profile, from)
	profile.save()
	return count

func _copy_folder(from: String, to: String) -> int:
	var count := 0
	if not DirAccess.dir_exists_absolute(from):
		return 0
	DirAccess.make_dir_recursive_absolute(to)
	for name in DirAccess.get_files_at(from):
		if DirAccess.copy_absolute(from.path_join(name), to.path_join(name)) == OK:
			count += 1
	for name in DirAccess.get_directories_at(from):
		count += _copy_folder(from.path_join(name), to.path_join(name))
	return count

# ---- Screens ---------------------------------------------------------------------------------------------------------
func go(name: String, remember := true, data := {}) -> void:
	if remember and screen != null:
		stack.append([screen_name, screen, kit.focus])
	screen_name = name
	screen = SCREENS[name].new()
	if screen.has_method("enter"):
		screen.enter(self, data)
	kit.focus = 0
	kit.buttons = []
	popup = {}

func back() -> void:
	if stack.is_empty():
		go("main", false)
		return
	var last: Array = stack.pop_back()
	screen_name = last[0]
	screen = last[1]
	kit.focus = last[2]
	kit.buttons = []
	popup = {}
	if screen.has_method("resume"):
		screen.resume(self)

## Replaces everything with one screen (the main menu after leaving a match).
func reset_to(name: String) -> void:
	stack.clear()
	go(name, false)

func choose(title: String, options: Array, selected: int, then: Callable) -> void:
	popup = {"title": title, "options": options, "selected": selected, "then": then}
	kit.focus = clampi(selected, 0, maxi(0, options.size() - 1))
	kit.buttons = []
	scroll["popup"] = 0

func ask_number(title: String, value: float, low: float, high: float, then: Callable, keypad := false) -> void:
	var shown := str(int(value)) if value == floorf(value) else str(value)
	popup = {"title": title, "number": shown, "low": low, "high": high, "then": then, "fresh": true, "keypad": keypad}
	kit.focus = 0
	kit.buttons = []

func ask_text(title: String, value: String, hint: String, then: Callable, most := 40, secret := false) -> void:
	popup = {"title": title, "number": value, "hint": hint, "words": true, "then": then, "fresh": true, "most": most, "secret": secret}
	kit.focus = 0
	kit.buttons = []

## The "press anything on your input device" overlay for a Fight slot.
func open_join(slot: int, setup: GuyFightSetup, then: Callable) -> void:
	popup = {}
	join.open(slot, setup, then)
	kit.buttons = []

## Starts the Fight or Henchmen run a setup describes. Returns why it cannot, or "" when the match is on.
func start_fight(setup: GuyFightSetup) -> String:
	var fight := GuyFight.new()
	if not fight.start_fight(setup, Time.get_ticks_usec()):
		return fight.get_problem()
	changed()
	go("battle", screen_name != "battle", {"setup": setup, "fight": fight})
	return ""

## Opens the layout creator on a new layout (how 0), the player's own (1) or a copy (2). from: "fight" or "simulation".
func open_creator(id: String, how: int, from: String, setup: GuyFightSetup = null) -> void:
	var creator := GuyCreator.new()
	if creator.open(profile, id, how):
		go("creator", true, {"creator": creator, "from": from, "setup": setup})

## A quick match on the creator's layout. Returns why it cannot, or "" when it is on. restart: from inside such a match.
func start_test(creator: GuyCreator, restart := false) -> String:
	var fight := GuyFight.new()
	var made: Dictionary = fight.start_test(creator, Time.get_ticks_usec())
	if not made.ok:
		return made.message
	go("battle", not restart, {"creator": creator, "test": made, "fight": fight})
	return ""

## Asks which input the Challenges are played with.
func choose_challenge_input(then: Callable) -> void:
	popup = {}
	join.open_alone(profile, func(device):
		challenge_input = device
		then.call())
	kit.buttons = []

## The Challenges, asking for the input first if none is chosen yet or its controller is gone.
func open_challenges() -> void:
	if not challenge_input.is_empty() and (challenge_input.device != 4 or challenge_input.controller < Input.get_connected_joypads().size()):
		go("challenges")
	else:
		choose_challenge_input(func(): go("challenges"))

## Starts a Challenge. Returns why it cannot, or "" when it is on.
func start_challenge(id: String, tier: int, assist: bool) -> String:
	var fight := GuyFight.new()
	if not fight.start_challenge(profile, id, tier, assist, challenge_input, Time.get_ticks_usec()):
		return fight.get_problem()
	GuyChallenges.set_tier(profile, tier)
	changed()
	go("battle", screen_name != "battle", {"challenge": {"id": id, "tier": tier, "assist": assist}, "fight": fight})
	return ""

## Rebuilds the way back: the screens a player would have passed through, ending on the last one.
func open_chain(chain: Array) -> void:
	reset_to(chain[0][0])
	for entry in chain.slice(1):
		go(entry[0], true, entry[1] if entry.size() > 1 else {})

func quit_game() -> void:
	# Settings > Advanced > Ask before quitting off: Quit closes at once
	if setting("confirmQuit") == false:
		save_now()
		get_tree().quit()
		return
	choose("Quit Guy Fights?", ["Quit Game", "Cancel"], 1, func(i):
		if i == 0:
			save_now()
			get_tree().quit())

# ---- Frame -----------------------------------------------------------------------------------------------------------
func _process(delta: float) -> void:
	time += delta
	if screen == null:
		return
	kit.pictures.poll()
	tick_music(delta)
	if popup.is_empty() and not join.is_open() and screen.has_method("process"):
		screen.process(self, delta)
	if pad_axes != Vector2i.ZERO and time >= repeat_at:
		kit.move_focus(pad_axes.x, pad_axes.y if pad_axes.x == 0 else 0)
		repeat_at = time + 0.18
	var window := get_viewport_rect().size
	var shows_backdrop: bool = screen.get("backdrop") == true
	backdrop.update(minf(delta, 0.25), window, self, shows_backdrop and popup.is_empty())
	var fill: bool = screen.get("fill") != false
	kit.begin(window, fill)
	var inside: Color = kit.theme_colors.get("background", Kit.BLUE)
	RenderingServer.set_default_clear_color(inside)
	if kit.theme_images.has("background"):
		kit.fitted(kit.theme_images.background.file, kit.window_rect(), kit.theme_images.background.fit)
	if screen.get("windowed") == true:
		_draw_below(window)
	elif shows_backdrop:
		backdrop.draw(kit)
	bars = []
	idle.update(self, delta)
	if not idle.covers(self):
		screen.draw(self)
	idle.draw(self)
	easter.update(self, delta)
	if not popup.is_empty():
		_draw_popup()
	if join.is_open():
		join.draw(self)
	_draw_version()
	easter.draw(self)
	kit.end()
	if unsaved:
		save_now()
	if not shot_path.is_empty():
		shot_frames += 1
		if shot_frames == shot_at:
			await RenderingServer.frame_post_draw
			get_viewport().get_texture().get_image().save_png(shot_path)
			get_tree().quit()

## What a window lies over: the screen it was opened from, shown but not usable.
func _draw_below(window: Vector2) -> void:
	var below: RefCounted = stack.back()[1] if not stack.is_empty() else null
	var from_main: bool = below == null or stack.back()[0] == "main"
	var keyboard: bool = kit.keyboard_focus
	var mouse: Vector2 = kit.mouse
	kit.keyboard_focus = false
	kit.mouse = Vector2(-1e9, -1e9)
	if below != null and below.get("fill") == false:
		kit.begin(window, false)
	if from_main or below.get("backdrop") == true:
		backdrop.draw(kit)
	if below == null:
		SCREENS["main"].new().draw(self)
	else:
		below.draw(self)
	if below != null and below.get("fill") == false:
		# The window itself is a menu: back to the stretched coordinates, in a new layer above.
		kit.scale = window / Vector2(1280, 800)
		kit.offset = Vector2.ZERO
		kit.stretched = true
	kit.keyboard_focus = keyboard
	kit.mouse = mouse
	kit.clip(null)
	if from_main:
		kit.window_over()
	kit.buttons = []

func _draw_version() -> void:
	if setting("showVersionLabel") != false:
		var corner = setting("versionCorner")
		var right: bool = corner == "bottom-right" or corner == "top-right"
		var top: bool = corner == "top-left" or corner == "top-right"
		var w: Rect2 = kit.window_rect()
		kit.text(VERSION, w.end.x - 12 if right else w.position.x + 12, w.position.y + 8 if top else w.end.y - 24, 13, Kit.WHITE, 1.0 if right else 0.0)
	if setting("graphicsShowFps") == true:
		kit.text("FPS: %d" % Engine.get_frames_per_second(), kit.window_rect().position.x + 12, kit.window_rect().position.y + 8, 13, Kit.WHITE)

## The C++ game's box for a question of its own (Frontend::modal); its buttons are added by the screen.
func modal(heading: String) -> void:
	kit.buttons = []
	kit.clip(null)
	kit.dim(115 / 255.0)
	kit.rounded(Rect2(410, 210, 460, 380), 10, Color8(34, 34, 34))
	kit.rounded(Rect2(413, 213, 454, 374), 7, Kit.WHITE)
	kit.text(heading, 434, 237, 24)

func _draw_popup() -> void:
	kit.buttons = []
	kit.clip(null)
	kit.dim(0.5)
	if popup.has("number"):
		var words: bool = popup.has("words")
		var keypad: bool = popup.get("keypad", false)
		var top := 100 if keypad else (190 if not words else 240)
		var applied := top + (518 if keypad else (290 if not words else 252))
		kit.panel(Rect2(410, top, 460, applied - top + 70), 10)
		kit.text(popup.title, 640, top + 22, 22, Kit.INK, 0.5)
		kit.rounded(Rect2(434, top + 70, 412, 54), 3, Kit.BORDER)
		kit.rounded(Rect2(437, top + 73, 406, 48), 1, Kit.WHITE)
		# A long text shows its end, where the typing is.
		var shown: String = "*".repeat(popup.number.length()) if popup.get("secret", false) else popup.number
		kit.text(shown.right(30) + "_", 640, top + 82, 24, Kit.INK, 0.5)
		if words:
			kit.text(popup.hint, 640, top + 138, 14, Kit.MUTED, 0.5)
		else:
			kit.text("Type a number from %s to %s, or drag the slider." % [_plain(popup.low), _plain(popup.high)], 640, top + 138, 12, Kit.MUTED, 0.5)
			var track := Rect2(454, top + 190, 372, 8)
			if popup.high - popup.low <= SLIDER_RANGE:
				kit.rounded(track, 3, Kit.DIVIDER)
				var at := clampf((str(popup.number).to_float() - popup.low) / (popup.high - popup.low), 0.0, 1.0)
				kit.rounded(Rect2(track.position, Vector2(track.size.x * at, track.size.y)), 3, Kit.INK)
				kit.rounded(Rect2(track.position.x + track.size.x * at - 9, track.position.y - 8, 18, 24), 4, Kit.INK)
				kit.text(_plain(popup.low), track.position.x, top + 204, 11, Kit.MUTED)
				kit.text(_plain(popup.high), track.end.x, top + 204, 11, Kit.MUTED, 1.0)
				slider(POPUP_SLIDER, Rect2(track.position.x - 10, track.position.y - 14, track.size.x + 20, 36), track)
			kit.button(90101, "-", Rect2(434, top + 230, 100, 44))
			kit.button(90102, "+", Rect2(546, top + 230, 100, 44))
			kit.button(90103, "Hide Keypad" if keypad else "Keypad", Rect2(658, top + 230, 188, 44))
			if keypad:
				for i in 12:
					var key := "123456789.0<"[i]
					var cell := Rect2(434 + (i % 3) * 141, top + 290 + (i / 3) * 55, 130, 44)
					kit.button(90110 + "0123456789.<".find(key), "Back" if key == "<" else key, cell)
		kit.button(90100, "Apply", Rect2(434, applied, 200, 44))
		kit.button(90099, "Cancel", Rect2(646, applied, 200, 44))
		return
	var options: Array = popup.options
	var rows := mini(options.size(), 11)
	var height := 90.0 + rows * 50 + 64
	var top := (800 - height) / 2
	kit.panel(Rect2(390, top, 500, height), 10)
	kit.text(popup.title, 640, top + 22, 22, Kit.INK, 0.5)
	var area := Rect2(414, top + 66, 452, rows * 50)
	var most := maxi(0, options.size() * 50 - int(area.size.y))
	if kit.keyboard_focus and kit.focus < options.size():
		scroll["popup"] = clampi(scroll.get("popup", 0), kit.focus * 50 + 50 - int(area.size.y), kit.focus * 50)
	scroll["popup"] = clampi(scroll.get("popup", 0), 0, most)
	kit.clip(area)
	for i in options.size():
		kit.button(90000 + i, str(options[i]), Rect2(area.position.x, area.position.y + i * 50 - scroll["popup"], area.size.x, 44), true, i == popup.selected, 17)
	kit.clip(null)
	kit.button(90099, "Cancel", Rect2(554, top + height - 56, 172, 40), true, false, 15)

static func _plain(v: float) -> String:
	return str(int(v)) if v == floorf(v) else str(v)

# ---- Input -----------------------------------------------------------------------------------------------------------
func press(id: int) -> void:
	if not popup.is_empty():
		var p := popup
		if id == 90099:
			popup = {}
		elif p.has("number"):
			if id == 90100 and p.has("words"):
				popup = {}
				p.then.call(p.number)
			elif id == 90100:
				var v: float = clampf(str(p.number).to_float(), p.low, p.high)
				popup = {}
				p.then.call(v)
			elif id == 90101 or id == 90102:
				_nudge(1 if id == 90102 else -1)
			elif id == 90103:
				p.keypad = not p.get("keypad", false)
			elif id >= 90110 and id <= 90121:
				var c := "0123456789.<"[id - 90110]
				if c == "<":
					p.number = "" if p.fresh else str(p.number).left(-1)
				elif c != "." or not "." in str(p.number) or p.fresh:
					p.number = c if p.fresh else str(p.number) + c
				p.fresh = false
		elif id >= 90000 and id < 90000 + p.options.size():
			popup = {}
			p.then.call(id - 90000)
		kit.buttons = []
		return
	if id in Mini.IDS:
		_music_press(id)
	elif screen.has_method("press"):
		screen.press(self, id)

func cancel() -> void:
	if not popup.is_empty():
		press(90099)
	elif screen.has_method("cancel"):
		screen.cancel(self)
	else:
		back()

func accept() -> void:
	if popup.has("number"):
		press(90100)
	elif kit.focus < kit.buttons.size() and kit.buttons[kit.focus].enabled:
		press(kit.buttons[kit.focus].id)

## Scrolls the open pop-up or the screen's list (by the mouse wheel, or a finger sliding).
func _wheel(step: int) -> void:
	if not popup.is_empty():
		scroll["popup"] = scroll.get("popup", 0) + step
	elif screen.has_method("wheel"):
		screen.wheel(self, step)

func _touch_scroll(event: InputEventScreenDrag) -> void:
	if dragging != 0:
		return
	# measured from the finger's own positions: a phone's first slide can be measured from an older touch
	var at: Vector2 = kit.to_content(event.position)
	var moved: Vector2 = at - touch_last
	touch_last = at
	touch_slid = maxf(touch_slid, at.distance_to(touch_start))
	if touch_slid < 16:  # a small wobble of a tapping finger is not a scroll
		return
	touch_rest -= moved.y
	var step := int(touch_rest)
	touch_rest -= step
	if step != 0:
		_wheel(step)

func _input(event: InputEvent) -> void:
	if screen == null:
		return
	# Settings > Controls > Enable controller input off: controllers do nothing in the menus either
	if (event is InputEventJoypadButton or event is InputEventJoypadMotion) and setting("controllerEnabled") == false:
		return
	if event is InputEventMouse:
		kit.mouse = kit.to_content(event.position)
	_track(event)
	if event is InputEventScreenTouch:
		touch_seen = true
		if event.index == 0 and event.pressed:
			touch_start = kit.to_content(event.position)
			touch_last = touch_start
			touch_slid = 0.0
			touch_rest = 0.0
	if easter.input(self, event):
		return
	# a sleeping or dimming idle fight: the input only wakes the menu, it never reaches a button underneath
	if idle.input(self, event):
		return
	if dragging != 0:
		if event is InputEventMouseMotion:
			_drag()
			return
		if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT and not event.pressed:
			dragging = 0
			return
	if join.is_open():
		join.input(self, event)
		return
	if popup.is_empty() and screen.has_method("input") and screen.input(self, event):
		return
	if Shortcuts.handle(self, event):
		return
	# A finger sliding over a list scrolls it, like the mouse wheel.
	if event is InputEventScreenDrag and event.index == 0:
		_touch_scroll(event)
		return
	if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT and not event.pressed and touch_waiting:
		var at := touch_press
		touch_waiting = false
		var lifted = kit.button_at(at)
		if touch_slid < 16 and lifted != null:
			press(lifted.id)
		return
	if event is InputEventMouseMotion:
		if event.relative.length() > 1:
			kit.keyboard_focus = false
	elif event is InputEventMouseButton and event.pressed:
		if event.button_index == MOUSE_BUTTON_LEFT:
			kit.keyboard_focus = false
			if popup.is_empty() and not join.is_open():
				for each in bars:
					if each.area.has_point(kit.mouse) and (kit.button_at(kit.mouse) == null or each.area.has_point(kit.mouse)):
						drag_bar = each
						dragging = BAR_DRAG
						_drag()
						return
			var b = kit.button_at(kit.mouse)
			if b != null:
				kit.focus = kit.buttons.find(b)
				if (popup.is_empty() and b.id in [Mini.SEEK_DRAG, Mini.VOLUME_DRAG]) or (b.id == POPUP_SLIDER and popup.has("number")):
					dragging = b.id
					_drag()
				elif event.device == InputEvent.DEVICE_ID_EMULATION:
					# a finger: wait until it lifts, so that sliding to scroll does not press what it started on
					touch_press = kit.mouse
					touch_waiting = true
				else:
					press(b.id)
		elif event.button_index == MOUSE_BUTTON_RIGHT:
			cancel()
		elif event.button_index == MOUSE_BUTTON_WHEEL_UP or event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
			_wheel(-60 if event.button_index == MOUSE_BUTTON_WHEEL_UP else 60)
	elif event is InputEventKey and event.pressed:
		if popup.has("number"):
			# Typing goes into the box: only Enter and Escape act on the dialog.
			if event.physical_keycode in [KEY_ENTER, KEY_KP_ENTER]:
				accept()
			elif event.physical_keycode == KEY_ESCAPE:
				cancel()
			else:
				_type_number(event)
			return
		var direction := Vector2i.ZERO
		match event.physical_keycode:
			KEY_LEFT, KEY_A: direction = Vector2i(-1, 0)
			KEY_RIGHT, KEY_D: direction = Vector2i(1, 0)
			KEY_UP, KEY_W: direction = Vector2i(0, -1)
			KEY_DOWN, KEY_S: direction = Vector2i(0, 1)
			KEY_ENTER, KEY_KP_ENTER, KEY_SPACE:
				if not event.echo:
					kit.keyboard_focus = true
					accept()
			KEY_ESCAPE:
				if not event.echo:
					cancel()
			KEY_Q, KEY_PAGEUP:
				if popup.is_empty() and screen.has_method("change_section"):
					screen.change_section(self, -1)
			KEY_E, KEY_PAGEDOWN:
				if popup.is_empty() and screen.has_method("change_section"):
					screen.change_section(self, 1)
		if direction != Vector2i.ZERO:
			if kit.keyboard_focus and _adjust(direction.x):
				return
			if kit.keyboard_focus:
				kit.move_focus(direction.x, direction.y)
			kit.keyboard_focus = true
			_show_focus()
	elif event is InputEventJoypadButton and event.pressed:
		kit.keyboard_focus = true
		match event.button_index:
			JOY_BUTTON_A: accept()
			JOY_BUTTON_B: cancel()
			JOY_BUTTON_DPAD_LEFT:
				if not _adjust(-1):
					kit.move_focus(-1, 0)
			JOY_BUTTON_DPAD_RIGHT:
				if not _adjust(1):
					kit.move_focus(1, 0)
			JOY_BUTTON_DPAD_UP: kit.move_focus(0, -1)
			JOY_BUTTON_DPAD_DOWN: kit.move_focus(0, 1)
			JOY_BUTTON_LEFT_SHOULDER:
				if popup.is_empty() and screen.has_method("change_section"):
					screen.change_section(self, -1)
			JOY_BUTTON_RIGHT_SHOULDER:
				if popup.is_empty() and screen.has_method("change_section"):
					screen.change_section(self, 1)
		_show_focus()
	elif event is InputEventJoypadMotion and (event.axis == JOY_AXIS_LEFT_X or event.axis == JOY_AXIS_LEFT_Y):
		var value := 1 if event.axis_value > 0.5 else (-1 if event.axis_value < -0.5 else 0)
		var axes := pad_axes
		if event.axis == JOY_AXIS_LEFT_X:
			axes.x = value
		else:
			axes.y = value
		if axes != pad_axes:
			pad_axes = axes
			if value != 0:
				kit.keyboard_focus = true
				kit.move_focus(value if event.axis == JOY_AXIS_LEFT_X else 0, value if event.axis == JOY_AXIS_LEFT_Y else 0)
				repeat_at = time + 0.3
				_show_focus()

## Which keys and mouse buttons are held, for the players in a match.
func _track(event: InputEvent) -> void:
	if event is InputEventKey:
		var code := Keys.scancode(event)
		if code >= 0:
			if event.pressed:
				keys_down[code] = true
			else:
				keys_down.erase(code)
	elif event is InputEventMouseButton and event.button_index <= MOUSE_BUTTON_MIDDLE:
		var bit: int = {MOUSE_BUTTON_LEFT: 1, MOUSE_BUTTON_MIDDLE: 2, MOUSE_BUTTON_RIGHT: 4}.get(event.button_index, 0)
		mouse_buttons = mouse_buttons | bit if event.pressed else mouse_buttons & ~bit

## Left and Right change the focused option on screens that have options.
func _adjust(direction: int) -> bool:
	return direction != 0 and popup.is_empty() and screen.has_method("adjust") and screen.adjust(self, direction)

func _show_focus() -> void:
	if popup.is_empty() and screen.has_method("show_focus"):
		screen.show_focus(self)

func _type_number(event: InputEventKey) -> void:
	if not popup.has("words") and event.physical_keycode in [KEY_LEFT, KEY_RIGHT, KEY_UP, KEY_DOWN]:
		_nudge(1 if event.physical_keycode in [KEY_RIGHT, KEY_UP] else -1)
		return
	if popup.has("words") and event.physical_keycode == KEY_V and (event.ctrl_pressed or event.meta_pressed):
		var pasted := DisplayServer.clipboard_get().replace("\r", "").replace("\n", " ")
		popup.number = ((pasted if popup.fresh else popup.number + pasted)).left(popup.most)
		popup.fresh = false
		return
	var c := char(event.unicode) if event.unicode > 0 else ""
	if (popup.has("words") and event.unicode >= 32 and popup.number.length() < popup.most) or c in ["0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "."]:
		popup.number = c if popup.fresh else popup.number + c
		popup.fresh = false
	elif event.physical_keycode == KEY_BACKSPACE:
		popup.number = "" if popup.fresh else popup.number.left(-1)
		popup.fresh = false
