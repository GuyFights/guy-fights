## The achievements easter egg (from the C++ game): on the Stats screen, type G R O O V Y, or hold LB and RB and press Y,
## or hold a finger on the screen for ten seconds. The game goes dark, a short video plays, and everything comes back.
extends RefCounted

const CLIP := "res://assets/UI/Secret/clip.mp4"
## The same clip as Theora, played by Godot itself where the game's own decoder (Windows Media Foundation) is not there:
## the web, Android, Linux, macOS and iOS.
const CLIP_THEORA := "res://assets/UI/Secret/clip.ogv"
const CODE := [KEY_G, KEY_R, KEY_O, KEY_O, KEY_V, KEY_Y]
const FADE := 0.8

var video: GuyVideo
var phase := 0            # 0 off, 1 going dark, 2 playing
var elapsed := 0.0
var typed := 0
var held := -1.0          # seconds a finger has been down, -1 none
var hold_needed := 10.0
var texture: ImageTexture
var player: AudioStreamPlayer
var theora: VideoStreamPlayer   # the Theora fallback; it plays its own sound
var force_theora := false        # tests: use the fallback on Windows too

func active() -> bool:
	return phase != 0

## The decoder reads a file of its own: the one inside the game is copied out once.
func _file() -> String:
	if OS.has_feature("editor"):
		return ProjectSettings.globalize_path(CLIP)
	var to := ProjectSettings.globalize_path("user://easter-clip.mp4")
	var bytes := FileAccess.get_file_as_bytes(CLIP)
	if bytes.is_empty():
		return ""
	if not FileAccess.file_exists(to) or FileAccess.get_file_as_bytes(to).size() != bytes.size():
		var out := FileAccess.open(to, FileAccess.WRITE)
		if out == null:
			return ""
		out.store_buffer(bytes)
	return to

func start(app: Node) -> void:
	if phase != 0:
		return
	var opened := GuyVideo.new()
	if not force_theora and opened.open(_file()):
		video = opened
	else:
		var stream = load(CLIP_THEORA) if ResourceLoader.exists(CLIP_THEORA) else null
		if not stream is VideoStream:
			return
		theora = VideoStreamPlayer.new()
		theora.stream = stream
		theora.modulate.a = 0.0     # drawn by draw() below, like the other decoder's frames
		app.add_child(theora)
	GuyStats.event(app.profile, "groovy")
	app.changed()
	phase = 1
	elapsed = 0.0
	held = -1.0
	typed = 0
	texture = null
	app.kit.buttons = []

func stop() -> void:
	if player != null:
		player.queue_free()
		player = null
	if theora != null:
		theora.queue_free()
		theora = null
	video = null
	texture = null
	phase = 0

func update(app: Node, delta: float) -> void:
	if phase == 0:
		if held >= 0 and app.screen_name == "stats":
			held += delta
			if held >= hold_needed:
				held = -1.0
				start(app)
		return
	elapsed += delta
	if phase == 1:
		if elapsed >= FADE:
			phase = 2
			elapsed = 0.0
			if theora != null:
				theora.play()
				return
			var sound := video.audio()
			if sound != null:
				player = AudioStreamPlayer.new()
				player.stream = sound
				app.add_child(player)
				player.play()
		return
	if theora != null:
		texture = null
		# a time limit as well, in case this platform cannot decode it after all
		if elapsed > 1.0 and not theora.is_playing() or elapsed > 60.0:
			stop()
		return
	var now := video.advance(elapsed)
	if now.has("frame"):
		var picture: Image = now.frame
		if texture == null:
			texture = ImageTexture.create_from_image(picture)
		else:
			texture.update(picture)
	if not now.playing:
		stop()

func draw(app: Node) -> void:
	if phase == 0:
		return
	var kit: RefCounted = app.kit
	kit.buttons = []
	kit.clip(null)
	kit.dim(clampf(elapsed / FADE, 0.0, 1.0) if phase == 1 else 1.0)
	var picture: Texture2D = texture
	if theora != null:
		picture = theora.get_video_texture()
	if phase == 2 and picture != null and picture.get_width() > 0:
		# centred in the real window, as large as fits
		var window: Rect2 = kit.window_rect()
		var natural := Vector2(picture.get_size())
		var factor := minf(window.size.x * kit.scale.x / natural.x, window.size.y * kit.scale.y / natural.y)
		var size: Vector2 = natural * factor / kit.scale
		kit.image(picture, Rect2(window.get_center() - size / 2, size))

## True when the event is used up here.
func input(app: Node, event: InputEvent) -> bool:
	if phase != 0:
		return true
	if app.screen_name != "stats" or not app.popup.is_empty():
		typed = 0
		held = -1.0
		return false
	if event is InputEventKey and event.pressed and not event.echo:
		if event.physical_keycode == CODE[typed]:
			typed += 1
		else:
			typed = 1 if event.physical_keycode == CODE[0] else 0
		if typed == CODE.size():
			typed = 0
			start(app)
		return false
	if event is InputEventJoypadButton and event.pressed and event.button_index == JOY_BUTTON_Y:
		if Input.is_joy_button_pressed(event.device, JOY_BUTTON_LEFT_SHOULDER) and Input.is_joy_button_pressed(event.device, JOY_BUTTON_RIGHT_SHOULDER):
			start(app)
	if event is InputEventScreenTouch:
		held = 0.0 if event.pressed else -1.0
	return false
