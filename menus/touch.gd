## The on-screen controls of a match on a touch screen (TouchControls.cpp): a floating joystick on the left half, Attack
## and two Specials on the right, and Guitar Guy's five lanes along the bottom.
extends RefCounted

const BUTTONS := [[Vector2(1150, 650), 64.0, "Attack"], [Vector2(1030, 712), 46.0, "Special 1"], [Vector2(1190, 520), 46.0, "Special 2"]]
const LANES := [[Color(0.16, 0.86, 0.24), "Green"], [Color(0.92, 0.16, 0.16), "Red"], [Color(0.98, 0.86, 0.16), "Yellow"], [Color(0.2, 0.43, 1.0), "Blue"], [Color(1.0, 0.55, 0.12), "Orange"]]
const LANE_RADIUS := 50.0
const STICK := 90.0

var fingers := {}         # finger -> 0..2 a button, 3 the joystick, 4..8 a lane
var origin := Vector2.ZERO
var move := Vector2.ZERO
var guitar := false       # a Guitar Guy is played with these controls

static func lane_at(i: int) -> Vector2:
	return Vector2(330 + i * 140, 716)

func release() -> void:
	fingers.clear()
	move = Vector2.ZERO

## The controls as the game reads them; {} while no finger has touched the screen.
func state(app: Node) -> Dictionary:
	if not app.touch_seen:
		return {}
	var roles: Array = fingers.values()
	var lanes := 0
	for i in 5:
		if 4 + i in roles:
			lanes |= 1 << i
	return {"joystick": 3 in roles, "move": move, "attack": 0 in roles, "special1": 1 in roles, "special2": 2 in roles, "lanes": lanes}

func input(app: Node, battle: RefCounted, event: InputEvent) -> bool:
	if not (event is InputEventScreenTouch or event is InputEventScreenDrag) or battle.paused or battle.result_shown or not battle._played():
		return false
	var at: Vector2 = app.kit.to_content(event.position)
	if event is InputEventScreenTouch and event.pressed:
		app.touch_seen = true
		if guitar:
			for i in 5:
				if at.distance_to(lane_at(i)) <= LANE_RADIUS * 1.2:
					fingers[event.index] = 4 + i
					return true
		for i in 3:
			if at.distance_to(BUTTONS[i][0]) <= BUTTONS[i][1] * 1.2:
				fingers[event.index] = i
				return true
		if at.x < 640 and not 3 in fingers.values():
			fingers[event.index] = 3
			origin = at
			move = Vector2.ZERO
			return true
		# the Pause button and the like still answer a tap
		return app.kit.button_at(at) == null
	if not fingers.has(event.index):
		return false
	if event is InputEventScreenDrag:
		if fingers[event.index] == 3:
			move = (at - origin).limit_length(STICK) / STICK
	else:
		if fingers[event.index] == 3:
			move = Vector2.ZERO
		fingers.erase(event.index)
	return true

func _disc(kit: RefCounted, centre: Vector2, radius: float, color: Color) -> void:
	kit.rounded(Rect2(centre - Vector2(radius, radius), Vector2(radius, radius) * 2), radius, color, false)

func draw(app: Node, battle: RefCounted) -> void:
	guitar = false
	for f in battle.snapshot.get("fighters", []):
		if f.get("controlled", false) and app.kit.guy_data(f.guy).name == "Guitar Guy":
			guitar = true
	if not app.touch_seen or battle.paused or battle.result_shown or not battle._played():
		return
	var kit: RefCounted = app.kit
	var roles: Array = fingers.values()
	for i in 3:
		_disc(kit, BUTTONS[i][0], BUTTONS[i][1], Color(0.02, 0.47, 0.6, 0.7) if i in roles else Color(0, 0, 0, 0.35))
		kit.text(BUTTONS[i][2], BUTTONS[i][0].x, BUTTONS[i][0].y - 8, 13, Color.WHITE, 0.5)
	if guitar:
		for i in 5:
			var held: bool = 4 + i in roles
			_disc(kit, lane_at(i), LANE_RADIUS, Color(0, 0, 0, 0.55 if held else 0.35))
			var color: Color = LANES[i][0]
			color.a = 0.95 if held else 0.6
			_disc(kit, lane_at(i), LANE_RADIUS * (0.86 if held else 0.72), color)
			kit.text(LANES[i][1], lane_at(i).x, lane_at(i).y - 8, 12, Color.WHITE, 0.5)
	if 3 in roles:
		_disc(kit, origin, STICK, Color(0, 0, 0, 0.25))
		_disc(kit, origin + move * STICK, 34, Color(1, 1, 1, 0.6))
	else:
		_disc(kit, Vector2(180, 650), STICK, Color(0, 0, 0, 0.18))
