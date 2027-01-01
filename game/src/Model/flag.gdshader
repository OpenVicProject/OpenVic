shader_type spatial;

render_mode cull_disabled;

// Both vanilla flags use the same normal texture
uniform uvec2 flag_dims;
uniform sampler2D texture_flag_sheet_diffuse : source_color;
uniform sampler2D texture_normal : hint_normal;

instance uniform int flag_index;

uniform float normal_contrast : hint_range(1.0, 4.0) = 2.0;

const float normal_scroll_speed = 0.3;

// Scroll the Normal map
void fragment() {
	uvec2 flag_sheet_dims = uvec2(textureSize(texture_flag_sheet_diffuse, 0));
	uint scaled_index = uint(flag_index) * flag_dims.x;

	uvec2 flag_pos = uvec2(scaled_index % flag_sheet_dims.x, scaled_index / flag_sheet_dims.x * flag_dims.y);

	vec2 flag_uv = (vec2(flag_pos) + UV * vec2(flag_dims)) / vec2(flag_sheet_dims);

	ALBEDO = texture(texture_flag_sheet_diffuse, flag_uv).rgb;

	vec2 normal_uv = UV;
	normal_uv.x -= TIME * normal_scroll_speed;

	vec3 normal_encoded = texture(texture_normal, normal_uv).rgb;
	normal_encoded.xy = (normal_encoded.xy - 0.5) * normal_contrast + 0.5;
	NORMAL_MAP = normal_encoded;

	float fold_illumination = clamp(normal_encoded.z * 2.0 - 1.0, 0.0, 1.0);
	ALBEDO *= mix(0.7, 1.0, fold_illumination);
}
