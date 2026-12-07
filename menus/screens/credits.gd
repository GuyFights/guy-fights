## Credits and the Changelog: a window with scrolling text (MainMenu.cpp, creditsScreen).
extends RefCounted

## The notice from sim/Shared/Math/musl/COPYRIGHT.
const MUSL := """Copyright © 2005-2020 Rich Felker, et al.

Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE."""

var windowed := true
var backdrop := true
var file := "Credits"      # or the title of the text given
var lines: PackedStringArray
var offset := 0.0
var most := 0.0

func enter(app: Node, data: Dictionary) -> void:
	if data.has("text"):
		file = data.title
		lines = str(data.text).replace("\r", "").split("\n")
		return
	file = data.get("file", "Credits")
	var text := FileAccess.get_file_as_string("res://assets/UI/Information/%s.txt" % file).replace("↗", "").replace("\r", "")
	var own = app.pack_info("credits", [])
	if file == "Credits" and app.profile.pack_unlocked() and own is Array and not own.is_empty():
		# the credits of an installed Guy pack, once its Guys are found
		text += "\n" + "\n".join(PackedStringArray(own.map(func(line): return str(line))))
	if file == "Credits":
		# Godot's licence asks for its notice in every copy; musl is the math library the simulation bundles.
		text += "\n\nThird-party software and licenses\n\nGodot Engine and godot-cpp\n" + Engine.get_license_text().replace("\r", "")
		text += "\n\nmusl (math functions)\n" + MUSL
	lines = text.split("\n")

func draw(app: Node) -> void:
	var kit: RefCounted = app.kit
	kit.dim(115 / 255.0)
	kit.panel(Rect2(16, 16, 1248, 768))
	kit.text(file, 44, 40, 34)
	kit.button(99, "Close", Rect2(1180, 34, 64, 44), true, false, 14)
	kit.line(Vector2(20, 93), Vector2(1260, 93), kit.BORDER)
	var area := Rect2(24, 100, 1232, 670)
	kit.clip(area)
	var y := 118.0 - offset
	if file == "Credits":
		var credit := "Guy Fights is a fan version of spenntf2's TikTok series."
		var size: Vector2 = kit.measure(credit, 26)
		kit.button(9551, "", Rect2(44, y - 6, size.x + 20, size.y + 12), true, false, 0)
		kit.text(credit, 54, y, 26, Color8(196, 142, 0))
		y += size.y + 10
		kit.text("Original series by spenntf2 on TikTok: tiktok.com/@spenntf2 (select this line to open it).", 54, y, 14, kit.MUTED)
		y += 34
	for line in lines:
		# Only the lines in view are laid out; the rest are measured roughly.
		if y > -200 and y < 800:
			y = kit.paragraph(line, 44, y, 1150, 16, kit.INK, 1.45) if not line.is_empty() else y + 16
		else:
			y += 23.2 * maxi(1, ceili(line.length() / 130.0)) if not line.is_empty() else 16.0
	kit.clip(null)
	most = maxf(0.0, y + offset - 740)
	offset = clampf(offset, 0, most)

func press(app: Node, id: int) -> void:
	if id == 99:
		app.back()
	elif id == 9551:
		OS.shell_open("https://www.tiktok.com/@spenntf2")

func wheel(_app: Node, step: int) -> void:
	offset = clampf(offset + step * 2, 0, most)

func input(_app: Node, event: InputEvent) -> bool:
	var move := 0.0
	if event is InputEventKey and event.pressed:
		move = {KEY_UP: -60, KEY_DOWN: 60, KEY_PAGEUP: -600, KEY_PAGEDOWN: 600}.get(event.physical_keycode, 0)
	elif event is InputEventJoypadButton and event.pressed:
		move = {JOY_BUTTON_DPAD_UP: -60, JOY_BUTTON_DPAD_DOWN: 60}.get(event.button_index, 0)
	if move != 0.0:
		offset = clampf(offset + move, 0, most)
		return true
	return false
