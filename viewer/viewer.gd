extends Node2D
## A debug view of a fight: enough to see that it looks right. Not the game's interface.
##   godot --path . -- [--replay=<name in tests/reference/replays>] [--scenario="kind=..."] [--shot=<png> --at=<tick>] [--perf=<json>]
## Pictures are the project's own (assets/), loaded in the background behind a progress bar.
## Space pauses, Right plays faster, Left slower, N and P change the replay.
const Replay := preload("res://tests/replay.gd")
const Pictures := preload("res://viewer/pictures.gd")
const REPLAYS := "res://tests/reference/replays/"
const ZONE_COLORS := [Color(0.1, 0.3, 0.9, 0.5), Color(0.9, 0.2, 0.1, 0.5), Color(0.2, 0.7, 0.2, 0.5), Color(0.5, 0.3, 0.1, 0.5), Color(0.7, 0.9, 1, 0.5), Color(0.9, 0.7, 0.1, 0.5), Color(0.3, 0.3, 0.3, 0.9), Color(0.4, 0.9, 0.9, 0.4), Color(0.7, 0.2, 0.8, 0.4), Color(0.8, 0.8, 0.8, 0.4)]

var fight: Object
var replay: RefCounted
var names := PackedStringArray()
var index := 0
var title := ""
var snapshot := {}
var pictures := Pictures.new()
var loading := false
var load_started := 0
var load_ms := 0.0
var speed := 1.0
var paused := false
var pending := 0.0
var mismatch := -1
var ticks_run := 0
var shot_path := ""
var shot_tick := 600
var perf_path := ""
var frame_times := PackedFloat64Array()
var sim_times := PackedFloat64Array()
var last_frame := 0
var work_times := PackedFloat64Array()
var draw_usec := 0

func _ready() -> void:
	names = FileAccess.get_file_as_string(REPLAYS + "index.txt").split("\n", false)
	var wanted := "duel-9-17"
	var scenario := ""
	for argument in OS.get_cmdline_user_args():
		if argument.begins_with("--replay="):
			wanted = argument.trim_prefix("--replay=")
		elif argument.begins_with("--scenario="):
			scenario = argument.trim_prefix("--scenario=")
		elif argument.begins_with("--shot="):
			shot_path = argument.trim_prefix("--shot=")
		elif argument.begins_with("--at="):
			shot_tick = int(argument.trim_prefix("--at="))
		elif argument.begins_with("--perf="):
			perf_path = argument.trim_prefix("--perf=")
			scenario = "kind=heavy"
			DisplayServer.window_set_vsync_mode(DisplayServer.VSYNC_DISABLED)
		Engine.max_fps = 0
		RenderingServer.viewport_set_measure_render_time(get_viewport().get_viewport_rid(), true)
	index = maxi(0, names.find(wanted))
	if scenario.is_empty():
		open_replay()
	else:
		start(scenario)

func start(scenario: String) -> void:
	fight = ClassDB.instantiate("GuyFight")
	title = scenario
	replay = null
	mismatch = -1
	ticks_run = 0
	if not fight.start(scenario, ProjectSettings.globalize_path("res://sim/Tests/Fixtures/pak"), ProjectSettings.globalize_path("user://scratch")):
		title = "could not start: " + fight.get_problem()
	snapshot = fight.snapshot()
	var files: PackedStringArray = fight.get_pictures()
	files.append_array(Pictures.folders_of(files))
	pictures.begin(files)
	loading = true
	load_started = Time.get_ticks_usec()
	queue_redraw()

func open_replay() -> void:
	if names.is_empty():
		title = "no replays found"
		return
	var next := Replay.new()
	if not next.open(REPLAYS + names[index] + ".gfr"):
		title = "cannot read " + names[index]
		return
	start(next.scenario)
	replay = next
	title = names[index]

func advance_one() -> void:
	if replay != null:
		if ticks_run >= replay.tick_count:
			return
		var expected: int = replay.feed(fight)
		fight.step()
		if mismatch < 0 and fight.state_hash() != expected:
			mismatch = ticks_run
	else:
		fight.step()
	ticks_run += 1

func _process(delta: float) -> void:
	if fight == null:
		return
	if loading:
		queue_redraw()
		if pictures.poll() > 0:
			return
		loading = false
		load_ms = (Time.get_ticks_usec() - load_started) / 1000.0
		pending = 0.0
		last_frame = 0
		return
	pictures.poll()
	if not perf_path.is_empty():
		measure()
		return
	if not shot_path.is_empty():
		while ticks_run < shot_tick and (replay == null or ticks_run < replay.tick_count):
			advance_one()
		snapshot = fight.snapshot()
		queue_redraw()
		set_process(false)
		await RenderingServer.frame_post_draw
		await get_tree().process_frame
		await RenderingServer.frame_post_draw
		get_viewport().get_texture().get_image().save_png(shot_path)
		get_tree().quit(0 if mismatch < 0 else 1)
		return
	if not paused:
		pending = minf(pending + delta * 120.0 * speed, 240.0)
		while pending >= 1.0:
			pending -= 1.0
			advance_one()
		snapshot = fight.snapshot()
		queue_redraw()

## The heaviest fight, two ticks per drawn frame, as the C++ game's benchmark does.
func measure() -> void:
	var now := Time.get_ticks_usec()
	if last_frame != 0:
		frame_times.append((now - last_frame) / 1000.0)
	last_frame = now
	# What the previous frame cost, without any waiting for the screen: script drawing, then the renderer on the processor and card.
	if draw_usec > 0:
		var viewport := get_viewport().get_viewport_rid()
		var spent := draw_usec / 1000.0 + RenderingServer.viewport_get_measured_render_time_cpu(viewport) + RenderingServer.get_frame_setup_time_cpu()
		work_times.append(spent + (sim_times[-1] + sim_times[-2] if sim_times.size() >= 2 else 0.0))
	for i in 2:
		var begin := Time.get_ticks_usec()
		fight.step()
		sim_times.append((Time.get_ticks_usec() - begin) / 1000.0)
		ticks_run += 1
	snapshot = fight.snapshot()
	queue_redraw()
	if ticks_run >= 3000:
		var frames := sim_times.size() / 2
		var per_frame := PackedFloat64Array()
		for i in frames:
			per_frame.append(sim_times[i * 2] + sim_times[i * 2 + 1])
		var report := {"frame_ms": stats(frame_times), "processor_work_ms_per_frame": stats(work_times), "simulation_ms_per_frame": stats(per_frame), "state_hash": String.num_uint64(fight.state_hash()),
			"godot_static_memory_mb": Performance.get_monitor(Performance.MEMORY_STATIC) / 1048576.0, "video_memory_mb": Performance.get_monitor(Performance.RENDER_VIDEO_MEM_USED) / 1048576.0,
			"renderer": RenderingServer.get_video_adapter_name(), "pictures_loaded": pictures.loaded_count(), "loading_ms": load_ms, "first_frames_ms": Array(frame_times.slice(0, 5))}
		FileAccess.open(perf_path, FileAccess.WRITE).store_string(JSON.stringify(report, "  "))
		perf_path = ""
		fight = null
		get_tree().quit()

func stats(values: PackedFloat64Array) -> Dictionary:
	var sorted := values.duplicate()
	sorted.sort()
	var total := 0.0
	for v in sorted:
		total += v
	var worst := maxi(1, sorted.size() / 100)
	var tail := 0.0
	for i in worst:
		tail += sorted[sorted.size() - 1 - i]
	return {"average": total / sorted.size(), "p99": sorted[int(sorted.size() * 0.99)], "worst_1_percent_average": tail / worst, "worst": sorted[-1]}

func _draw() -> void:
	var begin := Time.get_ticks_usec()
	paint()
	draw_usec = Time.get_ticks_usec() - begin

func paint() -> void:
	var window := get_viewport_rect().size
	draw_rect(Rect2(Vector2.ZERO, window), Color8(21, 155, 208))
	var font := ThemeDB.fallback_font
	if loading:
		var total := maxi(1, pictures.total)
		var done := clampf(float(pictures.loaded_count()) / total, 0.0, 1.0)
		var bar := Rect2(window.x * 0.25, window.y * 0.5, window.x * 0.5, 24)
		draw_string(font, bar.position + Vector2(0, -14), "Loading  %d of %d pictures" % [mini(pictures.loaded_count(), total), total], HORIZONTAL_ALIGNMENT_CENTER, bar.size.x, 22)
		draw_rect(Rect2(bar.position, Vector2(bar.size.x * done, bar.size.y)), Color.WHITE)
		draw_rect(bar, Color.BLACK, false, 3.0)
		return
	if snapshot.is_empty():
		draw_string(font, Vector2(20, 30), title)
		return
	var area: Rect2 = snapshot.area
	var scale_factor := minf((window.x - 80) / area.size.x, (window.y - 110) / area.size.y)
	var origin := Vector2((window.x - area.size.x * scale_factor) / 2, 80) - area.position * scale_factor
	draw_set_transform(origin, 0.0, Vector2(scale_factor, scale_factor))
	for zone in snapshot.zones:
		draw_rect(zone.rect, ZONE_COLORS[zone.type % ZONE_COLORS.size()])
	draw_rect(area, Color.BLACK, false, 6.0)
	for f in snapshot.fighters:
		if not f.visible:
			continue
		var size: Vector2 = f.size
		var corner: Vector2 = f.position - size / 2
		var texture := pictures.texture(f.get("picture", ""))
		if texture != null:
			var frame: Rect2 = f.frame
			var box := Rect2(corner + frame.position * size, frame.size * size)
			if f.flipped:
				box = Rect2(Vector2(2 * f.position.x - box.end.x, box.position.y), box.size)
				draw_texture_rect(texture, Rect2(box.position, Vector2(-box.size.x, box.size.y)), false)
			else:
				draw_texture_rect(texture, box, false)
		else:
			draw_rect(Rect2(corner, size), Color.WHITE, false, 2.0)
			draw_string(font, corner + Vector2(0, size.y / 2), f.name, HORIZONTAL_ALIGNMENT_CENTER, size.x, 14)
		var health: String = "%d%%" % roundi(f.percent) if f.percent_mode else str(ceili(f.hp))
		draw_string(font, corner + Vector2(0, -6), health, HORIZONTAL_ALIGNMENT_CENTER, size.x, 20, Color.WHITE)
	for p in snapshot.projectiles:
		var radius: float = p.radius
		var texture := pictures.texture(p.get("picture", ""))
		draw_set_transform(origin + p.position * scale_factor, deg_to_rad(p.angle), Vector2(scale_factor, scale_factor))
		if texture != null:
			var fit := radius * 2.0 / maxf(texture.get_width(), texture.get_height())
			var extent := Vector2(texture.get_width(), texture.get_height()) * fit
			draw_texture_rect(texture, Rect2(-extent / 2, extent), false)
		else:
			draw_circle(Vector2.ZERO, radius, Color.YELLOW)
	draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	var state := "tick %d" % ticks_run
	if replay != null:
		state += " of %d, %s" % [replay.tick_count, "hash matches" if mismatch < 0 else "HASH DIFFERS since tick %d" % mismatch]
	if snapshot.finished:
		state += ", finished (winning team %d)" % snapshot.winner
	draw_string(font, Vector2(20, 28), title, HORIZONTAL_ALIGNMENT_LEFT, window.x - 40, 18)
	draw_string(font, Vector2(20, 52), state + ("  x%s" % speed) + (", paused" if paused else ""), HORIZONTAL_ALIGNMENT_LEFT, window.x - 40, 16)

func _unhandled_key_input(event: InputEvent) -> void:
	if not event.is_pressed() or event.is_echo():
		return
	match event.keycode:
		KEY_SPACE:
			paused = not paused
		KEY_RIGHT:
			speed = minf(speed * 2, 16)
		KEY_LEFT:
			speed = maxf(speed / 2, 0.25)
		KEY_N, KEY_P:
			if not names.is_empty():
				index = posmod(index + (1 if event.keycode == KEY_N else -1), names.size())
				open_replay()
	queue_redraw()
