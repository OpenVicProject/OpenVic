#pragma once

#include <cstdint>

#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/mutex.hpp>
#include <godot_cpp/variant/string_name.hpp>

#include "../format/XACUtilities.hpp"

namespace OpenVic {
	class ShaderTextureAtlas {
		static constexpr uint32_t MAX_UNIT_TEXTURES = 32;
		static constexpr uint32_t MAX_SCROLLING_TEXTURES = 32;

		using texture_index_map_t = godot::HashMap<godot::StringName, int32_t>;
		using flag_material_map_t = godot::HashMap<godot::String, godot::Ref<godot::ShaderMaterial>>;

		godot::Ref<godot::ShaderMaterial> unit_shader;
		godot::Ref<godot::ShaderMaterial> scroll_shader;
		texture_index_map_t diffuse_texture_index_map;
		texture_index_map_t specular_texture_index_map;
		texture_index_map_t scroll_index_map;
		flag_material_map_t flag_material_map;
		godot::Mutex mutex;

		godot::Ref<godot::ShaderMaterial> _get_unit_shader_unlocked();
		godot::Ref<godot::ShaderMaterial> _get_scroll_shader_unlocked();

	public:
		static godot::Ref<godot::ImageTexture> get_model_texture(godot::String name);
		godot::Ref<godot::ShaderMaterial> get_unit_shader();
		godot::Ref<godot::ShaderMaterial> get_scroll_shader();
		godot::Ref<godot::ShaderMaterial> get_flag_material(godot::String const& normal_texture_name);
		int32_t set_unit_material_texture(MAP_TYPE type, godot::String texture_name);
		int32_t set_scroll_material_texture(godot::String texture_name, godot::String material_name);
	};
}
