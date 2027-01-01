#pragma once

#include <vector>

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/variant/string.hpp>

#include "../format/XACFormat.hpp"
#include "ShaderTextureAtlas.hpp"

namespace OpenVic {
	/* Maps a parsed XAC material definition to the Godot material it renders with, plus the texture atlas
	 * indices used by the unit and scrolling shaders (-1 when the shader feature isn't used). */
	struct material_mapping {
		godot::Ref<godot::Material> godot_material;
		int32_t diffuse_texture_index = -1;
		int32_t specular_texture_index = -1;
		int32_t scroll_index = -1;
	};

	class XACMaterialBuilder {
	public:
		/* Resolves the textures referenced by each material definition against the shared texture atlas and
		 * builds the matching Godot materials. */
		static std::vector<material_mapping> build_materials(
			std::vector<material_definition_t> const& materials, ShaderTextureAtlas& atlas
		);
	};
}
