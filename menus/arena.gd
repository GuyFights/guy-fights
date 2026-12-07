## The arena and everything in it, from a fight's snapshot: used by the home screen's preview and by the battle.
## What is drawn around the Guys comes as commands from the extension (Displays.hpp).

# terrain types, in the game's order
const RIVER := 0
const LAVA := 1
const ICE := 3
const POISON := 4
const HEALING := 5
const BOOST := 6
const WIND := 7
const SHIELD := 8
const WALL := 9

## frame: the outside of the arena's black border, in content coordinates. The border is 21 of the outer width's units.
static func draw(kit: RefCounted, snapshot: Dictionary, frame: Rect2, displays := {}) -> void:
	if snapshot.is_empty():
		return
	var area: Rect2 = snapshot.area
	var s := frame.size.x / (area.size.x + 42.0)
	var inner := Rect2(frame.position + Vector2(21, 21) * s, area.size * s)
	# the border is 21 units unless Settings say otherwise (Area outline thickness); the inside keeps its place
	var border: Rect2 = inner.grow(float(kit.get_meta("outline", 21.0)) * s)
	kit.rounded(border, 0, kit.theme_colors.get("outline", Color.BLACK), false)
	if kit.theme_images.has("outline"):
		kit.fitted(kit.theme_images.outline.file, border, kit.theme_images.outline.fit)
	kit.rounded(inner, 0, kit.theme_colors.get("inside", kit.BLUE), false)
	if kit.theme_images.has("inside"):
		kit.fitted(kit.theme_images.inside.file, inner, kit.theme_images.inside.fit, s)
	var at := func(p: Vector2) -> Vector2: return inner.position + (p - area.position) * s
	for zone in snapshot.zones:
		_zone(kit, zone, at, s, snapshot.get("terrain_time", 0.0), snapshot.get("labels", false))
	# the arena cuts off whatever leaves it
	kit.clip(inner)
	for command in displays.get("behind", []):
		_display(kit, command, at, s)
	for f in snapshot.fighters:
		for piece in f.get("sprites", []):
			_piece(kit, piece, at, s)
	for p in snapshot.projectiles:
		if p.has("from"):
			kit.line(at.call(p.from), at.call(p.to), Color8(255, 220, 80), s, false)
			continue
		var box: Rect2 = p.box
		var target := Rect2(at.call(box.position), box.size * s)
		if p.has("card"):
			var cards: Texture2D = kit.pictures.texture(p.file)
			if cards != null:
				var half := Vector2(28, 28) * (box.size.x / 40.0)
				var from: Vector2 = box.get_center()
				kit.sprite(cards, Rect2(at.call(from - half), half * 2 * s), half * s, p.angle, false, Color.WHITE, p.region)
			continue
		var texture: Texture2D = kit.pictures.texture(p.file)
		if texture != null:
			kit.sprite(texture, target, target.size / 2, p.angle, false, Color.WHITE, p.get("region", Rect2()))
	for command in displays.get("front", []):
		_display(kit, command, at, s)
	kit.clip(null)
	if kit.get_meta("debug", false):
		_debug(kit, snapshot, at, s)
	# health, in the series' white cross above the Guy (Renderer.cpp); in % Mode a slanted percentage instead
	for f in snapshot.fighters:
		if not f.visible:
			continue
		var meter: float = s * (0.72 if f.get("small", false) else 1.0)
		var head: Vector2 = at.call(f.get("head", f.position - Vector2(0, f.size.y / 2)))
		var cx := head.x
		var top := head.y - 74 * meter
		if f.percent_mode and not f.get("small", false):
			var label: String = f.percent_text
			var available: float = clampf(f.size.x - 20, 40, 240)
			var wide: float = (kit.fonts["black"] as Font).get_string_size(label, HORIZONTAL_ALIGNMENT_LEFT, -1, 60).x
			var size := maxi(1, mini(60, int(floorf(60 * available / maxf(1.0, wide)))))
			kit.logo(label, cx, top + (74 - 60 + (60 - size) / 2.0) * s, maxi(1, int(size * s)), f.percent_color)
			continue
		var cross := func(color: Color, inset: float, cut: Rect2):
			for part in [Rect2(cx - 12 * meter + inset, top + inset, 24 * meter - inset * 2, 74 * meter - inset * 2), Rect2(cx - 37 * meter + inset, top + 25 * meter + inset, 74 * meter - inset * 2, 24 * meter - inset * 2)]:
				var drawn: Rect2 = part.intersection(cut) if cut.size.y > 0 else part
				if drawn.size.x > 0 and drawn.size.y > 0:
					kit.fill(drawn, color)
		cross.call(Color8(102, 102, 102), 0.0, Rect2())
		cross.call(Color8(51, 51, 51), 2 * meter, Rect2())
		var ratio: float = 1.0 if f.get("dummy", false) else clampf(f.hp / maxf(1.0, f.max_hp), 0.0, 1.0)
		if ratio > 0:
			cross.call(Color8(239, 20, 35) if ratio <= 0.5 else Color.WHITE, 2 * meter, Rect2(cx - 37 * meter, top + (1 - ratio) * 74 * meter, 74 * meter, ratio * 74 * meter))
		var value: String = "∞" if f.get("dummy", false) else str(ceili(f.hp))
		kit.text(value, cx, top + 24 * meter, 21, Color8(136, 136, 136), 0.5, "roboto", meter, false)

## A wall or terrain zone with its pattern (Renderer::terrainDraw).
static func _zone(kit: RefCounted, zone: Dictionary, at: Callable, s: float, time: float, labels: bool) -> void:
	var r: Rect2 = zone.rect
	var type: int = zone.type
	var wall := type == WALL
	var box := Rect2(at.call(r.position), r.size * s)
	kit.fill(box, Color(zone.color, 1.0 if wall else 191 / 255.0))
	var edge := Color(1, 1, 1, 102 / 255.0)
	for side in [Rect2(box.position, Vector2(box.size.x, s)), Rect2(box.position.x, box.end.y - s, box.size.x, s), Rect2(box.position, Vector2(s, box.size.y)), Rect2(box.end.x - s, box.position.y, s, box.size.y)]:
		kit.fill(side, edge)
	# lines are given in arena coordinates and cut to the zone
	var line := func(a: Vector2, b: Vector2, color: Color, width: float):
		var inside := Geometry2D.intersect_polyline_with_polygon(PackedVector2Array([a, b]), PackedVector2Array([r.position, Vector2(r.end.x, r.position.y), r.end, Vector2(r.position.x, r.end.y)]))
		for part in inside:
			kit.line(at.call(part[0]), at.call(part[part.size() - 1]), color, width * s, false)
	if type == RIVER or type == ICE:
		var y := r.position.y + 10
		while y < r.end.y:
			var previous := Vector2(r.position.x, y)
			var x := r.position.x
			while x < r.end.x:
				var next := Vector2(x, y + sin(x * 0.07 + time * 2) * 3)
				line.call(previous, next, Color(1, 1, 1, 136 / 255.0), 1.0 if type == ICE else 2.0)
				previous = next
				x += 8
			y += 18
	if type == LAVA or type == POISON:
		for j in 14:
			var centre := r.position + Vector2(((j * 37 + 11) % 100) / 100.0 * r.size.x, ((j * 53 + 17) % 100) / 100.0 * r.size.y)
			var radius := 2 + sin(time + j) * 1.2
			var points := PackedVector2Array()
			for i in 20:
				points.append(at.call(centre + Vector2(cos(i * TAU / 20), sin(i * TAU / 20)) * radius))
			kit.polygon(points, Color8(255, 229, 104) if type == LAVA else Color8(211, 169, 255))
	if type == SHIELD:
		var x := r.position.x - r.size.y
		while x < r.end.x + r.size.y:
			line.call(Vector2(x, r.position.y), Vector2(x + r.size.y, r.end.y), Color(1, 1, 1, 170 / 255.0), 2.0)
			x += 18
	if wall:
		var y := r.position.y
		while y < r.end.y:
			line.call(Vector2(r.position.x, y), Vector2(r.end.x, y), Color(1, 1, 1, 48 / 255.0), 1.0)
			y += 15
	if type == WIND or type == BOOST:
		var centre := r.get_center()
		var angle: float = deg_to_rad(zone.direction) if type == WIND else 0.0
		var arrows := [[-12, 0, 12, 0], [4, -8, 12, 0], [12, 0, 4, 8]] if type == WIND else [[-11, -9, -2, 0], [-2, 0, -11, 9], [0, -9, 9, 0], [9, 0, 0, 9]]
		for a in arrows:
			line.call(centre + Vector2(a[0], a[1]).rotated(angle), centre + Vector2(a[2], a[3]).rotated(angle), Color.WHITE, 3.0)
	if type == HEALING:
		var centre := r.get_center()
		kit.fill(Rect2(at.call(centre - Vector2(3, 12)), Vector2(6, 24) * s), Color8(242, 255, 242))
		kit.fill(Rect2(at.call(centre - Vector2(12, 3)), Vector2(24, 6) * s), Color8(242, 255, 242))
	if labels:
		var size := maxi(7, int(13 * s))
		kit.outlined(zone.name, box.position.x + 5 * s, box.position.y + 4 * s, size, Color.WHITE, 0.0, "roboto")

## A piece drawn around the Guys (extension/Displays.hpp). Lengths are in arena units, times s on the screen.
static func _display(kit: RefCounted, d: Dictionary, at: Callable, s: float) -> void:
	match d.k:
		"sprite":
			var texture: Texture2D = kit.pictures.texture(d.file)
			if texture == null:
				return
			var size: Vector2 = d.size
			if size.y == 0:
				size.y = size.x * texture.get_height() / texture.get_width()
			var anchor: Vector2 = d.anchor
			var pivot := Vector2(size.x * (1 - anchor.x if d.flip else anchor.x), size.y * (1 - anchor.y if d.flip_y else anchor.y))
			var corner: Vector2 = at.call(d.at - pivot)
			kit.sprite(texture, Rect2(corner, size * s), pivot * s, d.angle, d.flip, Color(1, 1, 1, d.alpha), Rect2(), false, false, d.flip_y)
		"line":
			var width: float = maxf(1.0, d.get("width", 1.0) * s)
			if d.get("add", false):
				kit.glow_line(at.call(d.a), at.call(d.b), d.color, width)
			else:
				kit.line(at.call(d.a), at.call(d.b), d.color, width, false)
		"mesh":
			var points := PackedVector2Array()
			for p in d.points:
				points.append(at.call(p))
			kit.mesh(points, d.colors, d.indices)
		"part":
			var texture: Texture2D = kit.pictures.texture(d.file)
			if texture != null:
				var box: Rect2 = d.box
				kit.sprite(texture, Rect2(at.call(box.position), box.size * s), d.pivot * s, d.angle, d.flip, d.color, d.region)
		"tape":
			var texture: Texture2D = kit.pictures.texture(d.file)
			if texture == null:
				return
			var wide: float = d.width
			var tile: float = wide * texture.get_width() / texture.get_height()
			var delta: Vector2 = d.b - d.a
			var along := delta.normalized()
			var offset := 0.0
			while offset < delta.length() and tile > 0:
				var used := minf(tile, delta.length() - offset)
				var from: Vector2 = d.a + along * offset
				kit.sprite(texture, Rect2(at.call(from - Vector2(0, wide / 2)), Vector2(used, wide) * s), Vector2(0, wide / 2) * s, rad_to_deg(delta.angle()), false, Color.WHITE, Rect2(0, 0, texture.get_width() * used / tile, texture.get_height()))
				offset += tile
		"banner":
			var texture: Texture2D = kit.pictures.texture(d.file)
			if texture != null:
				var size: Vector2 = texture.get_size() * d.factor
				kit.sprite(texture, Rect2(at.call(d.at - size / 2), size * s), size * s / 2, 0, false, Color(1, 1, 1, d.alpha))
		"centred":
			var centre: Vector2 = at.call(d.at)
			var height: float = kit.measure(d.text, 60, "black").y * d.size / 60.0 * s
			kit.text(d.text, centre.x, centre.y - height / 2, 60, d.color, 0.5, "black", d.size / 60.0 * s, false)
		"notice":
			_notice(kit, d, at, s)
		"number":
			var area: Rect2 = d.area
			var measured: Vector2 = kit.measure(d.text, 24, "roboto")
			var font := clampf(24 * maxf(16.0, area.size.x - 16) / maxf(1.0, measured.x), 8.0, 24.0)
			var half := minf(area.size.x / 2, measured.x * font / 24 / 2 + 4)
			var x := clampf(d.x - area.position.x, half, area.size.x - half) + area.position.x
			var factor: float = font / 24 * (1 + 0.12 * maxf(0.0, 1 - d.age / 0.1))
			var y: float = d.y - 34 * minf(1.0, d.age / 0.85) - measured.y * factor / 2
			var color := Color(0, 1, 0) if d.healing else Color(1, 1, 0)
			color.a = clampf((0.85 - d.age) / 0.3, 0.0, 1.0)
			var corner: Vector2 = at.call(Vector2(x, y))
			kit.text(d.text, corner.x, corner.y, 24, color, 0.5, "roboto", factor * s, false)
		"poly":
			var points := PackedVector2Array()
			for p in d.points:
				points.append(at.call(p))
			kit.polygon(points, d.color)
		"circle", "ring":
			var points := PackedVector2Array()
			var count := 20 if d.k == "circle" else 64
			for i in count:
				var angle := i * TAU / count
				points.append(at.call(d.at + Vector2(cos(angle), sin(angle)) * d.radius))
			if d.k == "circle":
				kit.polygon(points, d.color)
			else:
				for i in count:
					kit.line(points[i], points[(i + 1) % count], d.color, maxf(1.0, s), false)
		"text":
			kit.text(d.text, at.call(d.at).x, at.call(d.at).y, maxi(8, int(d.size * s)), d.color, d.anchor, "fact", 1.0, false)
		"key":
			var label: String = d.text
			var w := 44.0 if label.length() > 3 else (34.0 if label.length() > 1 else 24.0)
			var centre: Vector2 = at.call(d.at)
			var cap := Rect2(centre.x - w / 2 * s, centre.y - 12 * s, w * s, 24 * s)
			kit.rounded(cap, 0, Color(0, 0, 0, 215 / 255.0), false)
			kit.rounded(Rect2(cap.position + Vector2(2, 2) * s, cap.size - Vector2(4, 5) * s), 0, Color8(200, 225, 255) if d.mouse else Color8(235, 235, 235), false)
			var size := maxi(7, int((10.0 if label.length() > 3 else (11.0 if label.length() > 1 else 14.0)) * s))
			kit.text(label, centre.x, centre.y - size * 0.6, size, Color8(20, 20, 30), 0.5, "fact", 1.0, false)

## Dealer Guy's announcement under his cards, wrapped to the arena, with a soft shadow.
static func _notice(kit: RefCounted, d: Dictionary, at: Callable, s: float) -> void:
	var area: Rect2 = d.area
	var font: float = d.size
	var size := maxi(1, int(ceil(font)))
	var shrink := font / size
	var widest := maxf(1.0, area.size.x - 4)
	var lines := []
	var line := ""
	for word in str(d.text).split(" ", false):
		var longer: String = word if line.is_empty() else line + " " + word
		if not line.is_empty() and kit.measure(longer, size, "roboto").x * shrink > widest:
			lines.append(line)
			line = word
		else:
			line = longer
	if not line.is_empty():
		lines.append(line)
	var width := 0.0
	for l in lines:
		width = maxf(width, kit.measure(l, size, "roboto").x * shrink)
	width = minf(width, widest)
	var height := maxf(1.0, lines.size() * font * 1.2)
	var x := maxf(area.position.x + width / 2 + 2, minf(area.end.x - width / 2 - 2, d.x))
	var y := maxf(area.position.y + 1, minf(area.end.y - height - 2, d.y))
	for i in lines.size():
		var middle := y + font * 1.2 * (i + 0.5)
		var tall: float = kit.measure(lines[i], size, "roboto").y * shrink
		for layer in [[1.0, Color(0, 0, 0, d.alpha * 0.46)], [0.0, Color(1, 1, 1, d.alpha)]]:
			var corner: Vector2 = at.call(Vector2(x, middle + layer[0] - tall / 2))
			kit.text(lines[i], corner.x, corner.y, size, layer[1], 0.5, "roboto", shrink * s, false)

## One picture of a Guy. It keeps its own shape inside its box (only held items fill theirs), as in the C++ game.
static func _piece(kit: RefCounted, piece: Dictionary, at: Callable, s: float) -> void:
	var texture: Texture2D = kit.pictures.texture(piece.file)
	if texture == null:
		return
	var box: Rect2 = piece.box
	var pivot: Vector2 = piece.pivot
	var own := texture.get_size()
	var delta: bool = piece.has("pack_factor")
	if delta:
		# Pack Guys are drawn at a fixed size per pixel, standing on the bottom of the body.
		var size: Vector2 = own * float(piece.pack_factor)
		box = Rect2(piece.foot.x - size.x / 2, piece.foot.y - size.y, size.x, size.y)
		pivot = size / 2
	elif not piece.get("stretch", false) and own.x > 0 and own.y > 0:
		var size := own * minf(box.size.x / own.x, box.size.y / own.y)
		var inside := Rect2(box.position + (box.size - size) / 2, size)
		pivot = size / 2 if piece.get("centred_pivot", false) else pivot - (inside.position - box.position)
		box = inside
	var target := Rect2(at.call(box.position), box.size * s)
	if piece.has("outline"):
		kit.sprite_outline(texture, target, pivot * s, piece.angle, piece.flip, piece.outline, 2 * s)
	kit.sprite(texture, target, pivot * s, piece.angle, piece.flip, piece.color, Rect2(), false, delta)
	for extra in [["glow", true], ["white", false]]:
		var wanted = piece.get(extra[0])
		if wanted:
			var white: Texture2D = kit.white_of(piece.file)
			if white != null:
				kit.sprite(white, target, pivot * s, piece.angle, piece.flip, wanted if extra[1] else Color.WHITE, Rect2(), extra[1])

## The largest frame with the arena's shape that fits the room.
static func fit(snapshot: Dictionary, room: Rect2) -> Rect2:
	var outer: Vector2 = snapshot.area.size + Vector2(42, 42) if not snapshot.is_empty() else Vector2(600, 600)
	var s := minf(room.size.x / outer.x, room.size.y / outer.y)
	return Rect2(room.position + (room.size - outer * s) / 2, outer * s)

const DEBUG_COLORS := [Color8(36, 89, 166), Color8(166, 49, 49), Color8(39, 131, 72), Color8(139, 65, 173)]

## Debug Mode (Settings, Advanced): each Guy's body box in its team's color, with its number and live health.
static func _debug(kit: RefCounted, snapshot: Dictionary, at: Callable, s: float) -> void:
	for f in snapshot.fighters:
		if not f.visible:
			continue
		var size: Vector2 = f.size
		var corner: Vector2 = at.call(f.position - size / 2)
		var box := Rect2(corner, size * s)
		var color: Color = DEBUG_COLORS[int(f.team) % DEBUG_COLORS.size()]
		for edge in [Rect2(box.position, Vector2(box.size.x, 2)), Rect2(box.position + Vector2(0, box.size.y - 2), Vector2(box.size.x, 2)),
				Rect2(box.position, Vector2(2, box.size.y)), Rect2(box.position + Vector2(box.size.x - 2, 0), Vector2(2, box.size.y))]:
			kit.fill(edge, color)
		var label := "#%d  %d / %d HP" % [int(f.id) + 1, roundi(float(f.hp)), roundi(float(f.max_hp))]
		kit.text(label, box.position.x + 4, box.position.y + 3, 13, Color.BLACK, 0.0, "roboto", 1.0, false)
		kit.text(label, box.position.x + 3, box.position.y + 2, 13, Color.WHITE, 0.0, "roboto", 1.0, false)
