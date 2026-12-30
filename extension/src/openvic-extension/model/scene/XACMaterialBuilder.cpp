#include "XACMaterialBuilder.hpp"

#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace ::OpenVic;
using namespace ::godot;

namespace {
	struct model_texture_set {
		String diffuse_name;
		String specular_name;
		String normal_name;
	};

	model_texture_set get_model_textures(material_definition_t const& material) {
		static const StringName texture_skip_nospec = "nospec";
		static const StringName texture_skip_flag = "unionjacksquare";
		static const StringName texture_skip_diff = "test256texture";
		model_texture_set texture_set;
		for (material_layer_t const& layer : material.layers) {
			if (layer.texture == texture_skip_nospec || layer.texture == texture_skip_flag ||
			    layer.texture == texture_skip_diff) {
				continue;
			}
			switch (static_cast<MAP_TYPE>(layer.packed.map_type)) {
			case MAP_TYPE::DIFFUSE:
				if (texture_set.diffuse_name.is_empty()) {
					texture_set.diffuse_name = layer.texture;
				} else {
					UtilityFunctions::push_error(
						"Multiple diffuse layers in material: ", texture_set.diffuse_name, " and ", layer.texture
					);
				}
				break;
			case MAP_TYPE::SPECULAR:
				if (texture_set.specular_name.is_empty()) {
					texture_set.specular_name = layer.texture;
				} else {
					UtilityFunctions::push_error(
						"Multiple specular layers in material: ", texture_set.specular_name, " and ", layer.texture
					);
				}
				break;
			case MAP_TYPE::NORMAL:
				if (texture_set.normal_name.is_empty()) {
					texture_set.normal_name = layer.texture;
				} else {
					UtilityFunctions::push_error(
						"Multiple normal layers in material: ", texture_set.normal_name, " and ", layer.texture
					);
				}
				break;
			case MAP_TYPE::SHADOW: break;
			default:
				UtilityFunctions::print(vformat("Unknown layer type: %x, texture: %s", layer.packed.map_type, layer.texture));
				break;
			}
		}
		return texture_set;
	}

	Ref<StandardMaterial3D> make_fallback_material(String const& diffuse_name, String const& normal_name) {
		Ref<StandardMaterial3D> material;
		material.instantiate();
		material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA_DEPTH_PRE_PASS);
		material->set_cull_mode(BaseMaterial3D::CULL_DISABLED);
		if (!diffuse_name.is_empty()) {
			Ref<ImageTexture> diffuse_texture = ShaderTextureAtlas::get_model_texture(diffuse_name);
			if (!diffuse_texture.is_null()) {
				material->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, diffuse_texture);
			}
		}
		if (!normal_name.is_empty()) {
			Ref<ImageTexture> normal_texture = ShaderTextureAtlas::get_model_texture(normal_name);
			if (!normal_texture.is_null()) {
				material->set_feature(BaseMaterial3D::FEATURE_NORMAL_MAPPING, true);
				material->set_texture(BaseMaterial3D::TEXTURE_NORMAL, normal_texture);
			}
		}
		return material;
	}
}

std::vector<material_mapping> XACMaterialBuilder::build_materials(
	std::vector<material_definition_t> const& materials, ShaderTextureAtlas& atlas
) {
	static const StringName tracks = "TexAnim";
	static const StringName smoke = "Smoke";
	// Model geometry draws after map billboards (render priority 0, see BillboardManager) so that units
	// and buildings are never covered by capital/province billboard sprites
	static const int32_t model_render_priority = 1;
	std::vector<material_mapping> mappings;
	for (material_definition_t const& mat : materials) {
		model_texture_set texture_names = get_model_textures(mat);
		material_mapping mapping = {};
		if (!texture_names.diffuse_name.is_empty() && !texture_names.specular_name.is_empty()) {
			mapping.diffuse_texture_index = atlas.set_unit_material_texture(MAP_TYPE::DIFFUSE, texture_names.diffuse_name);
			mapping.specular_texture_index = atlas.set_unit_material_texture(MAP_TYPE::SPECULAR, texture_names.specular_name);
			if (mapping.diffuse_texture_index != -1 && mapping.specular_texture_index != -1) {
				mapping.godot_material = atlas.get_unit_shader();
			} else {
				UtilityFunctions::push_warning(vformat(
					"Failed to register unit textures \"%s\"/\"%s\" in the shader texture atlas, using fallback material",
					texture_names.diffuse_name,
					texture_names.specular_name
				));
				mapping.diffuse_texture_index = -1;
				mapping.specular_texture_index = -1;
				mapping.godot_material = make_fallback_material(texture_names.diffuse_name, texture_names.normal_name);
			}
		} else if (!texture_names.normal_name.is_empty() && texture_names.diffuse_name.is_empty()) {
			Ref<ShaderMaterial> flag_material = atlas.get_flag_material(texture_names.normal_name);
			if (flag_material.is_null()) {
				UtilityFunctions::push_warning(vformat(
					"Failed to build flag material for normal texture \"%s\", using fallback material",
					texture_names.normal_name
				));
				mapping.godot_material = make_fallback_material("", texture_names.normal_name);
			} else {
				mapping.godot_material = flag_material;
			}
		} else if (!texture_names.diffuse_name.is_empty() && (mat.name == tracks || mat.name == smoke)) {
			mapping.scroll_index = atlas.set_scroll_material_texture(texture_names.diffuse_name, mat.name);
			if (mapping.scroll_index != -1) {
				mapping.godot_material = atlas.get_scroll_shader();
			} else {
				UtilityFunctions::push_warning(vformat(
					"Failed to register scrolling texture \"%s\" in the shader texture atlas, using fallback material",
					texture_names.diffuse_name
				));
				mapping.scroll_index = -1;
				mapping.godot_material = make_fallback_material(texture_names.diffuse_name, texture_names.normal_name);
			}
		} else {
			mapping.godot_material = make_fallback_material(texture_names.diffuse_name, texture_names.normal_name);
		}
		if (mapping.godot_material.is_valid()) {
			mapping.godot_material->set_render_priority(model_render_priority);
		}
		mappings.push_back(mapping);
	}
	return mappings;
}
