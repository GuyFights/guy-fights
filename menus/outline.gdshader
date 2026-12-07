shader_type canvas_item;
// The 2 pixel team outline of the C++ game (TeamOutline.cpp): the picture's shape grown by 2, minus the shape itself.
// The picture is drawn on a box 2 units larger on every side; size is the picture's own box in those units.
uniform vec2 size;
uniform vec4 outline : source_color;

void fragment() {
	vec2 uv = (UV * (size + vec2(4.0)) - vec2(2.0)) / size;
	float grown = 0.0;
	float own = 0.0;
	for (int x = -2; x <= 2; x++) {
		for (int y = -2; y <= 2; y++) {
			vec2 at = uv + vec2(float(x), float(y)) / size;
			// outside the picture there is no shape
			vec2 inside = step(vec2(0.0), at) * step(at, vec2(1.0));
			float shape = texture(TEXTURE, at).a * inside.x * inside.y;
			grown = max(grown, shape);
			if (x == 0 && y == 0) {
				own = shape;
			}
		}
	}
	COLOR = vec4(outline.rgb, grown * (1.0 - own) * outline.a);
}
