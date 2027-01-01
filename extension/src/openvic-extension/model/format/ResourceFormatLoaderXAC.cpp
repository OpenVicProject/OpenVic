#include "ResourceFormatLoaderXAC.hpp"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "openvic-extension/singletons/ModelSingleton.hpp"

#include "../scene/XACModelBuilder.hpp"
#include "XACParser.hpp"

using namespace ::OpenVic;
using namespace ::godot;

Variant ResourceFormatLoaderXAC::_load(
	String const& path, String const& original_path, bool use_sub_threads, int32_t cache_mode
) const {
	Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
	ERR_FAIL_COND_V_MSG(file.is_null(), Ref<XACModel>(), vformat("Could not open XAC file %s", path));

	ModelSingleton* model_singleton = ModelSingleton::get_singleton();
	ERR_FAIL_NULL_V(model_singleton, Ref<XACModel>());

	xac_model_data_t model;
	ERR_FAIL_COND_V_MSG(!XACParser::parse_model(file, model), Ref<XACModel>(), vformat("Failed to parse XAC file %s", path));

	return XACModelBuilder::build_model(model, model_singleton->get_shader_texture_atlas());
}

PackedStringArray ResourceFormatLoaderXAC::_get_recognized_extensions() const {
	return { "xac" };
}

bool ResourceFormatLoaderXAC::_handles_type(StringName const& type) const {
	return ClassDB::is_parent_class(type, "XACModel");
}

String ResourceFormatLoaderXAC::_get_resource_type(String const& path) const {
	return path.get_extension().to_lower() == "xac" ? "XACModel" : "";
}
