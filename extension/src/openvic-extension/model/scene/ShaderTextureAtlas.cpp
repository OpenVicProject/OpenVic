#include "ShaderTextureAtlas.hpp"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "openvic-extension/singletons/AssetManager.hpp"
#include "openvic-extension/singletons/GameSingleton.hpp"

using namespace godot;
using namespace OpenVic;

static void pushback_shader_array(Ref<ShaderMaterial> shader, StringName property, Variant value) {
	Array arr = shader->get_shader_parameter(property);
	arr.push_back(value);
	shader->set_shader_parameter(property, arr);
}

static Ref<ImageTexture> make_linear_model_texture(String const& name) {
	AssetManager* asset_manager = AssetManager::get_singleton();
	ERR_FAIL_NULL_V(asset_manager, nullptr);

	Ref<Image> image = asset_manager->get_image(vformat("gfx/anims/%s.dds", name));
	ERR_FAIL_COND_V(image.is_null(), nullptr);

	Ref<Image> linear_image = image->duplicate();
	ERR_FAIL_COND_V(linear_image.is_null(), nullptr);
	linear_image->srgb_to_linear();

	return ImageTexture::create_from_image(linear_image);
}

Ref<ImageTexture> ShaderTextureAtlas::get_model_texture(String name) {
	AssetManager* asset_manager = AssetManager::get_singleton();
	static const StringName Textures_path = "gfx/anims/%s.dds";
	return asset_manager->get_texture(vformat(Textures_path, name));
}

Ref<ShaderMaterial> ShaderTextureAtlas::_get_unit_shader_unlocked() {
	if (unit_shader.is_null()) {
		ResourceLoader* loader = ResourceLoader::get_singleton();
		unit_shader = loader->load("res://src/Model/unit_colours_mat.tres");
	}
	return unit_shader;
}

Ref<ShaderMaterial> ShaderTextureAtlas::get_unit_shader() {
	MutexLock lock(mutex);
	return _get_unit_shader_unlocked();
}

Ref<ShaderMaterial> ShaderTextureAtlas::_get_scroll_shader_unlocked() {
	if (scroll_shader.is_null()) {
		ResourceLoader* loader = ResourceLoader::get_singleton();
		scroll_shader = loader->load("res://src/Model/scrolling_mat.tres");
	}
	return scroll_shader;
}

Ref<ShaderMaterial> ShaderTextureAtlas::get_scroll_shader() {
	MutexLock lock(mutex);
	return _get_scroll_shader_unlocked();
}

Ref<ShaderMaterial> ShaderTextureAtlas::get_flag_material(String const& normal_texture_name) {
	MutexLock lock(mutex);
	const flag_material_map_t::ConstIterator it = flag_material_map.find(normal_texture_name);
	if (it != flag_material_map.end()) {
		return it->value;
	}

	ResourceLoader* loader = ResourceLoader::get_singleton();
	Ref<ShaderMaterial> flag_shader = loader->load("res://src/Model/flag_mat.tres");
	if (flag_shader.is_null()) {
		UtilityFunctions::push_error("Failed to load flag shader material: res://src/Model/flag_mat.tres");
		return {};
	}

	Ref<ShaderMaterial> flag_material = flag_shader->duplicate();
	if (!normal_texture_name.is_empty()) {
		Ref<ImageTexture> normal_texture = get_model_texture(normal_texture_name);
		if (normal_texture.is_null()) {
			UtilityFunctions::push_error(vformat("Failed to load flag normal texture: %s", normal_texture_name));
		} else {
			static const StringName Param_texture_normal = "texture_normal";
			flag_material->set_shader_parameter(Param_texture_normal, normal_texture);
		}
	}
	if (GameSingleton const* game_singleton = GameSingleton::get_singleton()) {
		static const StringName Param_flag_dimensions = "flag_dims";
		static const StringName Param_flag_texture_sheet = "texture_flag_sheet_diffuse";
		flag_material->set_shader_parameter(Param_flag_dimensions, game_singleton->get_flag_dims());
		flag_material->set_shader_parameter(Param_flag_texture_sheet, game_singleton->get_flag_sheet_texture());
	}

	flag_material_map[normal_texture_name] = flag_material;
	return flag_material;
}

int32_t ShaderTextureAtlas::set_unit_material_texture(MAP_TYPE type, String texture_name) {
	MutexLock lock(mutex);
	texture_index_map_t& map = type == MAP_TYPE::DIFFUSE ? diffuse_texture_index_map : specular_texture_index_map;
	const texture_index_map_t::ConstIterator it = map.find(texture_name);
	if (it != map.end()) {
		return it->value;
	}

	if (map.size() >= MAX_UNIT_TEXTURES) {
		UtilityFunctions::push_error("Number of textures exceeded max supported by a shader!");
		return -1;
	}

	Ref<ImageTexture> texture =
		type == MAP_TYPE::DIFFUSE ? make_linear_model_texture(texture_name) : get_model_texture(texture_name);
	if (texture.is_null()) {
		UtilityFunctions::push_error(vformat("Failed to load unit texture: %s", texture_name));
		return -1;
	}

	int32_t index = map.size();
	map[texture_name] = index;

	static const StringName Param_texture_diffuse = "texture_diffuse";
	static const StringName Param_texture_nation_colors_mask = "texture_nation_colors_mask";
	StringName shader_param = type == MAP_TYPE::DIFFUSE ? Param_texture_diffuse : Param_texture_nation_colors_mask;

	pushback_shader_array(_get_unit_shader_unlocked(), shader_param, texture);

	return index;
}

int32_t ShaderTextureAtlas::set_scroll_material_texture(String texture_name, String material_name) {
	MutexLock lock(mutex);
	const texture_index_map_t::ConstIterator it = scroll_index_map.find(texture_name);
	if (it != scroll_index_map.end()) {
		return it->value;
	}

	if (scroll_index_map.size() >= MAX_SCROLLING_TEXTURES) {
		UtilityFunctions::push_error("Number of textures exceeded max supported by a shader!");
		return -1;
	}

	Ref<ImageTexture> texture = make_linear_model_texture(texture_name);
	if (texture.is_null()) {
		UtilityFunctions::push_error(vformat("Failed to load scrolling texture: %s", texture_name));
		return -1;
	}

	int32_t index = scroll_index_map.size();
	scroll_index_map[texture_name] = index;

	static const StringName Param_Scroll_texture_diffuse = "scroll_texture_diffuse";
	static const StringName Param_Scroll_factor = "scroll_factor";

	pushback_shader_array(_get_scroll_shader_unlocked(), Param_Scroll_texture_diffuse, texture);

	float scroll_factor = 0.0;
	static const StringName tracks = "TexAnim";
	static const StringName smoke = "Smoke";
	if (material_name == tracks) {
		scroll_factor = 2.5;
	} else if (material_name == smoke) {
		scroll_factor = 0.3;
	}

	pushback_shader_array(_get_scroll_shader_unlocked(), Param_Scroll_factor, scroll_factor);

	return index;
}
