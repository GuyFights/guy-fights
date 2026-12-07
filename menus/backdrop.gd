## The Guys drifting behind the title screen and the main menu (Assets/UI/MenuBackdrop.cpp): drifters and now and then a
## fast launch. It has its own random generator, so fights are unaffected. WIP and secret Guys are left out.
extends RefCounted

var guys: Array = []        # {guy, position, velocity, size, age, flash, launched, bob}
var random := RandomNumberGenerator.new()
var spawn_clock := 0.0
var launch_clock := 0.0
var primed := false
var pool: Array = []
var area := Vector2(1280, 800)

func _init() -> void:
	# a different set of Guys every time the game opens (the fights have a generator of their own)
	random.randomize()

func _make_pool(cactus: bool) -> void:
	pool = []
	for id in range(5, 51):
		var d: Dictionary = GuyData.guy(id)
		if d.is_empty() or not d.available or d.dummy or d.summon or d.secret or d.wip:
			continue
		if d.name == "Suspicious Cactus" and not cactus:
			continue
		pool.append(id)

func _spawn(launch: bool, inside: bool) -> void:
	if pool.is_empty():
		return
	var g := {"guy": pool[random.randi_range(0, pool.size() - 1)], "launched": launch, "bob": random.randf_range(0, TAU), "age": 0.0, "flash": 0.0}
	var base := minf(area.x, area.y)
	g.size = random.randf_range(0.14, 0.22) * base if launch else random.randf_range(0.09, 0.30) * base
	if inside:
		g.position = Vector2(random.randf_range(0, area.x), random.randf_range(0, area.y))
		var angle := random.randf_range(0, TAU)
		var speed: float = random.randf_range(18, 70) * (g.size / (base * 0.2))
		g.velocity = Vector2(cos(angle), sin(angle)) * speed
		g.age = random.randf_range(0, 20)
	else:
		var edge := random.randi_range(0, 3)
		var margin: float = g.size
		var speed: float = random.randf_range(1000, 1500) if launch else random.randf_range(18, 70) * (0.6 + g.size / (base * 0.2) * 0.4)
		var from := Vector2.ZERO
		var to := Vector2.ZERO
		match edge:
			0:
				from = Vector2(-margin, random.randf_range(0, area.y))
				to = Vector2(area.x + margin, random.randf_range(0, area.y))
			1:
				from = Vector2(area.x + margin, random.randf_range(0, area.y))
				to = Vector2(-margin, random.randf_range(0, area.y))
			2:
				from = Vector2(random.randf_range(0, area.x), -margin)
				to = Vector2(random.randf_range(0, area.x), area.y + margin)
			_:
				from = Vector2(random.randf_range(0, area.x), area.y + margin)
				to = Vector2(random.randf_range(0, area.x), -margin)
		if not launch:
			to = from + (to - from) * 0.5 + Vector2(random.randf_range(-200, 200), random.randf_range(-200, 200))
		g.position = from
		g.velocity = (to - from).normalized() * speed
	if launch:
		g.flash = 0.2
	guys.append(g)

func update(delta: float, window: Vector2, app: Node, moving: bool) -> void:
	area = Vector2(maxf(320, window.x), maxf(200, window.y))
	if not moving:
		return
	var level = app.setting("backgroundGuysInput")
	var want: int = {"off": 0, "few": 4, "many": 16}.get(level, 9)
	if pool.is_empty():
		_make_pool(app.profile.cactus_unlocked())
	if want == 0:
		guys.clear()
		primed = false
		return
	if not primed:
		primed = true
		for i in want:
			_spawn(false, true)
		launch_clock = random.randf_range(2, 5)
	for g in guys:
		g.position += g.velocity * delta
		g.age += delta
		g.flash = maxf(0.0, g.flash - delta)
	guys = guys.filter(func(g):
		var m: float = g.size * 1.6 * 2
		return g.position.x >= -m and g.position.x <= area.x + m and g.position.y >= -m and g.position.y <= area.y + m)
	var drifting := guys.filter(func(g): return not g.launched).size()
	spawn_clock -= delta
	if drifting < want and spawn_clock <= 0:
		_spawn(false, false)
		spawn_clock = random.randf_range(0.4, 1.6)
	var rate: float = {"few": 2.0, "many": 0.6}.get(level, 1.0)
	launch_clock -= delta
	if launch_clock <= 0 and guys.filter(func(g): return g.launched).size() < 2:
		_spawn(true, false)
		launch_clock = random.randf_range(6, 12) * rate

## Drawn in window coordinates behind everything, then dimmed with the background color so text stays readable.
func draw(kit: RefCounted) -> void:
	for g in guys:
		var bob: float = 0.0 if g.launched else sin(g.age * 0.9 + g.bob) * 4
		var box := Rect2((g.position - Vector2(g.size, g.size) / 2 + Vector2(0, bob) - kit.offset) / kit.scale, Vector2(g.size, g.size) / kit.scale)
		if g.launched:
			var back: Vector2 = -g.velocity.normalized()
			for i in 6:
				var along: float = g.size * (0.45 + i * 0.28)
				var spread: float = (1 if i % 2 else -1) * g.size * 0.12 * (1 + i * 0.1)
				var p: Vector2 = g.position + back * along + Vector2(-back.y, back.x) * spread
				var streak := Rect2((Vector2(p.x - g.size * (0.5 - i * 0.04), p.y - 3) - kit.offset) / kit.scale, Vector2(g.size * (1 - i * 0.08), 4 + i) / kit.scale)
				kit.fill(streak, Color(1, 1, 1, (95 - i * 13) / 255.0))
		kit.portrait(g.guy, box, Color.WHITE, false)
		if g.flash > 0:
			kit.portrait(g.guy, box, Color(3, 3, 3, clampf(g.flash / 0.2, 0, 1)), false)
	var background: Color = kit.theme_colors.get("background", kit.BLUE)
	kit.fill(kit.window_rect(), Color(background, 150 / 255.0))
