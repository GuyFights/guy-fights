## The drawing and button kit of the menus, a port of the C++ game's Frontend helpers: the same colors, rounded panels,
## buttons, text placement and keyboard / controller focus, so screens keep the C++ coordinates (1280 x 800).
## Screens draw every frame between begin() and end(); button() records what can be pressed.
extends RefCounted

const Pictures := preload("res://viewer/pictures.gd")

# The C++ game's colors; themed() swaps the ones a theme replaces.
const INK := Color8(17, 17, 17)
const WHITE := Color8(255, 255, 255)
const MUTED := Color8(64, 83, 96)
const SURFACE := Color8(245, 251, 255)
const PANEL := Color8(237, 247, 253)
const BORDER := Color8(34, 34, 34)
const DIVIDER := Color8(189, 212, 224)
const ACCENT := Color8(5, 120, 153)
const HOVER := Color8(232, 232, 232)
const FOCUS := Color8(196, 201, 206)
const GOLD := Color8(255, 196, 40)
const BLUE := Color8(21, 155, 208)

var canvas := Vector2(1280, 800)      # the window in canvas units
var scale := Vector2.ONE              # content to canvas
var offset := Vector2.ZERO
var stretched := true                 # menus: text keeps its size
var theme_colors := {}                # GuyData.themes() entry
var buttons: Array = []               # {id, rect (content), enabled, clip (content or null)}
var focus := 0
var keyboard_focus := false
var mouse := Vector2(-1e9, -1e9)      # content coordinates
var pictures := Pictures.new()
var fonts := {}
var words := {}              # English -> the chosen language
var theme_images := {}       # "ui", "background", "inside", "outline" -> {file, fit}
var _raw := false            # the text being drawn is translated already

var _parent: RID
var _layers: Array[RID] = []
var _used := 0
var _item: RID
var _clip = null
var _round_cache := {}
var _whites := {}
var _additive := CanvasItemMaterial.new()
var _outline_shader: Shader = load("res://menus/outline.gdshader")
var _outlines: Array[ShaderMaterial] = []
var _outlines_used := 0

func _init(parent: RID) -> void:
	_parent = parent
	_additive.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
	fonts["fact"] = load("res://assets/Fonts/fact-extra-bold.otf")
	fonts["roboto"] = load("res://assets/Fonts/roboto-condensed.ttf")
	# The logo's font: the same file's Black weight; unhinted comes closest to the C++ game's letter positions.
	var hinted: FontFile = (fonts["roboto"] as FontFile).duplicate()
	hinted.hinting = TextServer.HINTING_NONE
	hinted.subpixel_positioning = TextServer.SUBPIXEL_POSITIONING_ONE_QUARTER
	var black := FontVariation.new()
	black.base_font = hinted
	black.variation_opentype = {TextServerManager.get_primary_interface().name_to_tag("wght"): 900}
	fonts["black"] = black
	var bold := FontVariation.new()
	bold.base_font = hinted
	bold.variation_opentype = {TextServerManager.get_primary_interface().name_to_tag("wght"): 700}
	fonts["bold"] = bold
	fonts["dialogue"] = bold        # an installed Guy pack may bring its own (app.gd, _open_pack)

func free_layers() -> void:
	for layer in _layers:
		RenderingServer.free_rid(layer)
	_layers.clear()

## fill: the screen is stretched over the whole window (the menus); otherwise 1280 x 800 is centred (fights, the home screen).
func begin(window: Vector2, fill: bool) -> void:
	canvas = window
	stretched = fill
	if fill:
		scale = window / Vector2(1280, 800)
		offset = Vector2.ZERO
	else:
		var s := minf(window.x / 1280.0, window.y / 800.0)
		scale = Vector2(s, s)
		offset = (window - Vector2(1280, 800) * s) / 2
	buttons = []
	_used = 0
	_outlines_used = 0
	_clip = null
	_next_layer()

## A window over another screen (Frontend::windowOver): drawn a little smaller, with a shadow.
func window_over() -> void:
	scale = canvas * (1 - 2 * 0.045) / Vector2(1280, 800)
	offset = canvas * 0.045
	buttons = []
	rounded(Rect2(24, 28, 1248, 768), 0, Color(0, 0, 0, 90 / 255.0), false)

func end() -> void:
	for i in range(_used, _layers.size()):
		RenderingServer.canvas_item_clear(_layers[i])
	focus = clampi(focus, 0, maxi(0, buttons.size() - 1))

func _next_layer() -> void:
	if _used >= _layers.size():
		var item := RenderingServer.canvas_item_create()
		RenderingServer.canvas_item_set_parent(item, _parent)
		RenderingServer.canvas_item_set_draw_index(item, _layers.size())
		_layers.append(item)
	_item = _layers[_used]
	_used += 1
	RenderingServer.canvas_item_clear(_item)
	RenderingServer.canvas_item_set_clip(_item, _clip != null)
	RenderingServer.canvas_item_set_custom_rect(_item, _clip != null, to_canvas(_clip) if _clip != null else Rect2())
	RenderingServer.canvas_item_set_default_texture_filter(_item, RenderingServer.CANVAS_ITEM_TEXTURE_FILTER_LINEAR_WITH_MIPMAPS)
	RenderingServer.canvas_item_set_material(_item, RID())

func clip(rect) -> void:
	_clip = rect
	_next_layer()

# ---- Coordinates -----------------------------------------------------------------------------------------------------
func to_canvas(r: Rect2) -> Rect2:
	return Rect2(offset + r.position * scale, r.size * scale)

func point(p: Vector2) -> Vector2:
	return offset + p * scale

func to_content(p: Vector2) -> Vector2:
	return (p - offset) / scale

## The whole window as a content rectangle (for panels that follow the window's edges).
func window_rect() -> Rect2:
	return Rect2(-offset / scale, canvas / scale)

func themed(c: Color) -> Color:
	if theme_colors.is_empty():
		return c
	var map := {SURFACE: "surface", PANEL: "panel", WHITE: "button", HOVER: "hover", BORDER: "border", DIVIDER: "divider", ACCENT: "selected", INK: "text", MUTED: "muted"}
	for key in map:
		if c.r8 == key.r8 and c.g8 == key.g8 and c.b8 == key.b8:
			var out: Color = theme_colors[map[key]]
			return Color(out, c.a)
	if c.r8 == FOCUS.r8 and c.g8 == FOCUS.g8 and theme_colors.id != "classic-light":
		return (theme_colors.button as Color).lerp(theme_colors.text, 0.25)
	return c

# ---- Shapes ----------------------------------------------------------------------------------------------------------
func fill(r: Rect2, color: Color) -> void:
	RenderingServer.canvas_item_add_rect(_item, to_canvas(r), color)

func rounded(r: Rect2, radius: float, color: Color, themed_color := true) -> void:
	_rounded(r, radius, color, themed_color)
	# a custom theme's picture on the larger panels
	if theme_images.has("ui") and color.a == 1.0 and r.size.x >= 300 and r.size.y >= 150 and (color == SURFACE or color == PANEL):
		fitted(theme_images.ui.file, r, theme_images.ui.fit)

## A theme's picture in an area: fit 0 cover, 1 contain, 2 original size (times unit), 3 tiled. Nothing leaves the area.
func fitted(file: String, area: Rect2, fit: int, unit := 1.0) -> void:
	var texture := pictures.texture(file)
	if texture == null or area.size.x <= 0 or area.size.y <= 0:
		return
	var natural := texture.get_size()
	if natural.x <= 0 or natural.y <= 0:
		return
	var boxes: Array = []
	if fit == 3:
		var tile := natural * unit
		var y := area.position.y
		while y < area.end.y and boxes.size() < 4096:
			var x := area.position.x
			while x < area.end.x and boxes.size() < 4096:
				boxes.append(Rect2(Vector2(x, y), tile))
				x += maxf(1.0, tile.x)
			y += maxf(1.0, tile.y)
	else:
		var factor := maxf(area.size.x / natural.x, area.size.y / natural.y) if fit == 0 else (minf(area.size.x / natural.x, area.size.y / natural.y) if fit == 1 else unit)
		boxes.append(Rect2(area.get_center() - natural * factor / 2, natural * factor))
	for box in boxes:
		var seen: Rect2 = box.intersection(area)
		if seen.size.x <= 0 or seen.size.y <= 0:
			continue
		var ratio: Vector2 = natural / box.size
		RenderingServer.canvas_item_add_texture_rect_region(_item, to_canvas(seen), texture.get_rid(), Rect2((seen.position - box.position) * ratio, seen.size * ratio))

func _rounded(r: Rect2, radius: float, color: Color, themed_color := true) -> void:
	if r.size.x <= 0 or r.size.y <= 0 or color.a == 0:
		return
	if themed_color:
		color = themed(color)
	radius = clampf(radius, 0.0, minf(r.size.x, r.size.y) / 2)
	if radius <= 0:
		fill(r, color)
		return
	var points := PackedVector2Array()
	for corner in 4:
		var cx := r.position.x + (r.size.x - radius if corner < 2 else radius)
		var cy := r.position.y + (radius if corner == 0 or corner == 3 else r.size.y - radius)
		for step in 9:
			var angle := (-0.5 + corner * 0.5 + step / 16.0) * PI
			points.append(point(Vector2(cx + cos(angle) * radius, cy + sin(angle) * radius)))
	# A sliver (a progress bar that has just started) cannot be rounded.
	if Geometry2D.triangulate_polygon(points).is_empty() or r.size.x < 1.0 or r.size.y < 1.0:
		fill(r, color)
		return
	RenderingServer.canvas_item_add_polygon(_item, points, PackedColorArray([color]))

func line(a: Vector2, b: Vector2, color: Color, width := 1.0, themed_color := true) -> void:
	RenderingServer.canvas_item_add_line(_item, point(a), point(b), themed(color) if themed_color else color, maxf(1.0, width * scale.y))

## A panel of the menus: a dark border with a light inside.
func panel(r: Rect2, radius := 7.0) -> void:
	rounded(r, radius, BORDER)
	rounded(r.grow(-4), maxf(1.0, radius - 4), SURFACE)

func dim(alpha := 0.45) -> void:
	RenderingServer.canvas_item_add_rect(_item, Rect2(Vector2.ZERO, canvas), Color(0, 0, 0, alpha))

# ---- Text ------------------------------------------------------------------------------------------------------------
## The string in the chosen language; what has no translation stays in English, as in the C++ game.
func say(s: String) -> String:
	return s if _raw or words.is_empty() else words.get(s, s)

func measure(s: String, size: int, family := "fact") -> Vector2:
	return (fonts[family] as Font).get_string_size(say(s), HORIZONTAL_ALIGNMENT_LEFT, -1, size)

## y is the top of the line, as in the C++ game. anchor: 0 left, 0.5 centred, 1 right. Text keeps its own size on stretched menus.
func text(s: String, x: float, y: float, size: int, color := INK, anchor := 0.0, family := "fact", shrink := 1.0, themed_color := true) -> void:
	if s.is_empty():
		return
	var font: Font = fonts[family]
	var fit := 1.0 if stretched else maxf(0.1, minf(scale.x, scale.y))
	var s_size := fit * shrink
	var extent := measure(s, size, family) * s_size
	s = say(s)
	var at := point(Vector2(x, y)) - Vector2(extent.x * anchor, 0)
	var painted := themed(color) if themed_color and color != WHITE else color
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D(0, Vector2(s_size, s_size), 0, at))
	font.draw_string(_item, Vector2(0, font.get_ascent(size)), s, HORIZONTAL_ALIGNMENT_LEFT, -1, size, painted)
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D.IDENTITY)

func outlined(s: String, x: float, y: float, size: int, color := WHITE, anchor := 0.5, family := "fact") -> void:
	var r := 4 if size >= 40 else 2
	var font: Font = fonts[family]
	var at := point(Vector2(x, y)) - Vector2(measure(s, size, family).x * anchor, 0) + Vector2(0, font.get_ascent(size))
	s = say(s)
	font.draw_string_outline(_item, at, s, HORIZONTAL_ALIGNMENT_LEFT, -1, size, r * 2, Color.BLACK)
	font.draw_string(_item, at, s, HORIZONTAL_ALIGNMENT_LEFT, -1, size, color)

## The logo lettering, step for step as the C++ game draws it (Fonts::outlinedSkewed): Roboto Condensed Black, a black
## copy at every whole-pixel offset within 3 pixels and one 2 pixels below, the white word on top, all slanted 10 degrees.
## The word keeps its shape when the menu is stretched.
func logo(s: String, x: float, y: float, size: int, color := WHITE) -> void:
	s = say(s)
	var font: Font = fonts["black"]
	var extent := Vector2(font.get_string_size(s, HORIZONTAL_ALIGNMENT_LEFT, -1, size).x, font.get_height(size))
	var fit := Vector2.ONE if stretched else scale
	var centre := point(Vector2(x, y)) + Vector2(0, extent.y * (scale.y - 1) / 2 + size / 2.0) if stretched else point(Vector2(x, y + size / 2.0))
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D(Vector2(fit.x, 0), Vector2(-tan(deg_to_rad(10)) * fit.y, fit.y), centre))
	var at := Vector2(-extent.x / 2, -extent.y / 2 + font.get_ascent(size))
	var offsets := [Vector2(0, 2)]
	for dx in range(-3, 4):
		for dy in range(-3, 4):
			if dx * dx + dy * dy <= 9:
				offsets.append(Vector2(dx, dy))
	# The transform slants whatever it draws, so the offsets are given in its terms to stay straight on screen.
	var undo := Transform2D(Vector2(1, 0), Vector2(-tan(deg_to_rad(10)), 1), Vector2.ZERO).affine_inverse()
	for offset_px in offsets:
		font.draw_string(_item, at + undo * offset_px, s, HORIZONTAL_ALIGNMENT_LEFT, -1, size, Color.BLACK)
	font.draw_string(_item, at, s, HORIZONTAL_ALIGNMENT_LEFT, -1, size, color)
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D.IDENTITY)

## Wrapped text; returns the y below it.
func paragraph(s: String, x: float, y: float, width: float, size: int, color := INK, spacing := 1.5, draw := true) -> float:
	var room := width * minf(1.0, scale.x)
	# a paragraph is translated as a whole, not line by line
	s = say(s)
	_raw = true
	for part in s.split("\n"):
		var line_text := ""
		for word in part.split(" ", false):
			var longer: String = word if line_text.is_empty() else line_text + " " + word
			if not line_text.is_empty() and measure(longer, size).x > room:
				if draw:
					text(line_text, x, y, size, color)
				y += size * spacing
				line_text = word
			else:
				line_text = longer
		if not line_text.is_empty():
			if draw:
				text(line_text, x, y, size, color)
			y += size * spacing
		if part.is_empty():
			y += size * spacing
	_raw = false
	return y

# ---- Pictures --------------------------------------------------------------------------------------------------------
## A texture already in memory, filling the box.
func image(texture: Texture2D, r: Rect2) -> void:
	RenderingServer.canvas_item_add_texture_rect(_item, to_canvas(r), texture.get_rid())

func picture(file: String, r: Rect2, modulate := Color.WHITE, flipped := false) -> void:
	var texture := pictures.texture(file)
	if texture == null:
		return
	var target := to_canvas(r)
	if flipped:
		# a negative width mirrors the picture in place
		target.size.x = -target.size.x
	RenderingServer.canvas_item_add_texture_rect(_item, target, texture.get_rid(), false, modulate)

## A picture as a fight draws it: box (content coordinates) turned by angle degrees about pivot (from the box's corner),
## mirrored in place when flipped. region: the part of the picture to draw. additive: added to what is below.
func sprite(texture: Texture2D, box: Rect2, pivot: Vector2, angle: float, flipped: bool, modulate := Color.WHITE, region := Rect2(), additive := false, nearest := false, flipped_y := false) -> void:
	if additive or nearest:
		_next_layer()
		if additive:
			RenderingServer.canvas_item_set_material(_item, _additive.get_rid())
		if nearest:
			RenderingServer.canvas_item_set_default_texture_filter(_item, RenderingServer.CANVAS_ITEM_TEXTURE_FILTER_NEAREST)
	var size := box.size * scale
	var turn := point(box.position + pivot)
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D(deg_to_rad(angle), turn))
	var local := Rect2(-pivot * scale, Vector2(-size.x if flipped else size.x, -size.y if flipped_y else size.y))
	if region.size == Vector2.ZERO:
		RenderingServer.canvas_item_add_texture_rect(_item, local, texture.get_rid(), false, modulate)
	else:
		RenderingServer.canvas_item_add_texture_rect_region(_item, local, texture.get_rid(), region, modulate)
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D.IDENTITY)
	if additive or nearest:
		_next_layer()

## The outline round a picture drawn with sprite(): box and pivot are the picture's own, grow how far 2 outline units
## reach in content coordinates.
func sprite_outline(texture: Texture2D, box: Rect2, pivot: Vector2, angle: float, flipped: bool, color: Color, grow: float) -> void:
	if _outlines_used >= _outlines.size():
		var made := ShaderMaterial.new()
		made.shader = _outline_shader
		_outlines.append(made)
	var material := _outlines[_outlines_used]
	_outlines_used += 1
	material.set_shader_parameter("size", box.size / (grow / 2.0))
	material.set_shader_parameter("outline", color)
	_next_layer()
	RenderingServer.canvas_item_set_material(_item, material.get_rid())
	var around := box.grow(grow)
	var size := around.size * scale
	var turn := point(box.position + pivot)
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D(deg_to_rad(angle), turn))
	var local := Rect2((-pivot - Vector2(grow, grow)) * scale, Vector2(-size.x if flipped else size.x, size.y))
	RenderingServer.canvas_item_add_texture_rect(_item, local, texture.get_rid())
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D.IDENTITY)
	_next_layer()

## Triangles with a color at every corner.
func mesh(corners: PackedVector2Array, colors: PackedColorArray, indices: PackedInt32Array) -> void:
	if indices.is_empty():
		return
	var points := PackedVector2Array()
	points.resize(corners.size())
	for i in corners.size():
		points[i] = point(corners[i])
	RenderingServer.canvas_item_add_triangle_array(_item, indices, points, colors)

## A line whose light is added to what is below (sparks).
func glow_line(a: Vector2, b: Vector2, color: Color, width: float) -> void:
	_next_layer()
	RenderingServer.canvas_item_set_material(_item, _additive.get_rid())
	RenderingServer.canvas_item_add_line(_item, point(a), point(b), color, maxf(1.0, width * scale.y))
	_next_layer()

## The picture's shape in plain white, for hit flashes and Angry Guy's glow.
func white_of(file: String) -> Texture2D:
	if not _whites.has(file):
		var texture := pictures.texture(file)
		if texture == null:
			return null
		var image := texture.get_image()
		if image.is_compressed():
			image.decompress()
		image.convert(Image.FORMAT_RGBA8)
		var bytes := image.get_data()
		for i in range(0, bytes.size(), 4):
			bytes[i] = 255
			bytes[i + 1] = 255
			bytes[i + 2] = 255
		var white := Image.create_from_data(image.get_width(), image.get_height(), image.has_mipmaps(), Image.FORMAT_RGBA8, bytes)
		_whites[file] = ImageTexture.create_from_image(white)
	return _whites[file]

## A filled shape, its corners in content coordinates.
func polygon(corners: PackedVector2Array, color: Color) -> void:
	if color.a <= 0 or corners.size() < 3:
		return
	var points := PackedVector2Array()
	for p in corners:
		points.append(point(p))
	# A shape squeezed flat cannot be filled.
	if Geometry2D.triangulate_polygon(points).is_empty():
		return
	RenderingServer.canvas_item_add_polygon(_item, points, PackedColorArray([color]))

## A picture turned around its middle (projectiles).
func spun(texture: Texture2D, centre: Vector2, size: Vector2, angle: float) -> void:
	var at := point(centre)
	var half := size * scale / 2
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D(angle, at))
	RenderingServer.canvas_item_add_texture_rect(_item, Rect2(-half, half * 2), texture.get_rid())
	RenderingServer.canvas_item_add_set_transform(_item, Transform2D.IDENTITY)

## A Guy's first pose, fitted into the box with its shape kept (the menu portraits).
func portrait(guy: int, r: Rect2, modulate := Color.WHITE, unstretched := true) -> void:
	var d: Dictionary = guy_data(guy)
	if not d.has("picture"):
		return
	var texture := pictures.texture(d.picture)
	if texture == null:
		return
	var source := texture.get_size()
	var box := to_canvas(r)
	var fit := minf(box.size.x / source.x, box.size.y / source.y)
	if unstretched and stretched and (scale.x > 1.001 or scale.y > 1.001):
		fit = minf(r.size.x / source.x, r.size.y / source.y)
	var size := source * fit
	RenderingServer.canvas_item_add_texture_rect(_item, Rect2(box.position + (box.size - size) / 2, size), texture.get_rid(), false, modulate)

var _guys := {}
var profile: GuyProfile   # set by the app; names follow the variant the player picked
## After mods change, what is known about the Guys is asked for again.
func forget_guys() -> void:
	_guys = {}
## A Guy's name as the fights show it: the picked variant's name when there is one.
func label(id: int) -> String:
	var data := guy_data(id)
	var variant: int = profile.get_variant(id) if profile != null and not data.is_empty() else 0
	if variant > 0 and variant <= data.variants.size():
		return data.variants[variant - 1].name
	return data.get("name", "")

func guy_data(id: int) -> Dictionary:
	if not _guys.has(id):
		_guys[id] = GuyData.guy(id)
	return _guys[id]

# ---- Buttons and focus -----------------------------------------------------------------------------------------------
func hovered(r: Rect2) -> bool:
	return not keyboard_focus and r.has_point(mouse) and (_clip == null or (_clip as Rect2).has_point(mouse))

## size 0 records the button without drawing it.
func button(id: int, label: String, r: Rect2, enabled := true, selected := false, size := 18) -> void:
	var index := buttons.size()
	buttons.append({"id": id, "rect": r, "enabled": enabled, "clip": _clip, "label": label})
	if size == 0:
		return
	var hover := enabled and hovered(r)
	var focused := enabled and keyboard_focus and index == focus
	rounded(r, 3, BORDER)
	rounded(r.grow(-3), 1, ACCENT if selected else (FOCUS if focused else (HOVER if hover else WHITE)))
	if label.is_empty():
		return
	var extent := measure(label, size)
	var fit := minf(1.0, (r.size.x - 12) * scale.x / maxf(1.0, extent.x))
	var color := Color8(136, 136, 136) if not enabled else INK
	if enabled and selected:
		color = theme_colors.get("selectedText", WHITE)
	var drawn := fit * (1.0 if stretched else minf(scale.x, scale.y))
	text(label, r.position.x + r.size.x / 2, r.position.y + (r.size.y - extent.y * drawn / scale.y) / 2, size, color, 0.5, "fact", fit, not (enabled and selected))

func button_at(p: Vector2):
	for i in range(buttons.size() - 1, -1, -1):
		var b: Dictionary = buttons[i]
		if b.enabled and b.rect.has_point(p) and (b.clip == null or b.clip.has_point(p)):
			return b
	return null

func find(id: int):
	for b in buttons:
		if b.id == id:
			return b
	return null

func _visible_button(b: Dictionary) -> bool:
	return b.enabled and (b.clip == null or b.clip.intersects(b.rect))

## Moves the focus to the nearest button in that direction, wrapping around when there is none.
func move_focus(dx: int, dy: int) -> void:
	if buttons.is_empty():
		return
	focus = clampi(focus, 0, buttons.size() - 1)
	var from: Rect2 = buttons[focus].rect
	var best := INF
	var choice := -1
	for i in buttons.size():
		if i == focus or not buttons[i].enabled:
			continue
		var to: Rect2 = buttons[i].rect
		var d := to.get_center() - from.get_center()
		var forward := d.x * dx if dx != 0 else d.y * dy
		if forward <= 1:
			continue
		var cross := maxf(0.0, absf(d.y) - (from.size.y + to.size.y) / 2) if dx != 0 else maxf(0.0, absf(d.x) - (from.size.x + to.size.x) / 2)
		var score := forward + absf(d.y if dx != 0 else d.x) * 0.01 + (100000 + cross * 4 if cross > 0 else 0.0)
		if score < best:
			best = score
			choice = i
	if choice < 0:
		var far := INF
		for i in buttons.size():
			if i == focus or not buttons[i].enabled:
				continue
			var c: Vector2 = buttons[i].rect.get_center()
			var along := c.x * dx + c.y * dy
			var across := absf(c.y - from.get_center().y) if dx != 0 else absf(c.x - from.get_center().x)
			if along + across * 4 < far:
				far = along + across * 4
				choice = i
	if choice >= 0:
		focus = choice
