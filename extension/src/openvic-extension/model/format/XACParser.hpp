#pragma once

#include <godot_cpp/classes/file_access.hpp>

#include "XACFormat.hpp"

namespace OpenVic {
	class XACParser {
	public:
		static bool parse_model(godot::Ref<godot::FileAccess> const& file, xac_model_data_t& model);
	};
}
