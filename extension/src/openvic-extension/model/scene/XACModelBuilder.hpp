#pragma once

#include <godot_cpp/classes/ref.hpp>

#include "../format/XACFormat.hpp"
#include "ShaderTextureAtlas.hpp"
#include "XACModel.hpp"

namespace OpenVic {
	class XACModelBuilder {
	public:
		/* Builds a cached XACModel resource from parsed XAC data. */
		static godot::Ref<XACModel> build_model(xac_model_data_t const& model, ShaderTextureAtlas& atlas);
	};
}
