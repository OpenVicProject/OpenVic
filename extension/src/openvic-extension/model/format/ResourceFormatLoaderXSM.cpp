#include "ResourceFormatLoaderXSM.hpp"

#include <godot_cpp/classes/animation.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "XSMParser.hpp"

using namespace ::OpenVic;
using namespace ::godot;

Variant ResourceFormatLoaderXSM::_load(
	String const& path, String const& original_path, bool use_sub_threads, int32_t cache_mode
) const {
	Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
	ERR_FAIL_COND_V_MSG(file.is_null(), Ref<Animation>(), vformat("Could not open XSM file %s", path));

	Ref<Animation> animation = XSMParser::load_xsm_animation(file);
	ERR_FAIL_COND_V_MSG(animation.is_null(), animation, vformat("Failed to parse XSM animation %s", path));
	return animation;
}

PackedStringArray ResourceFormatLoaderXSM::_get_recognized_extensions() const {
	return { "xsm" };
}

bool ResourceFormatLoaderXSM::_handles_type(StringName const& type) const {
	return ClassDB::is_parent_class(type, "Animation");
}

String ResourceFormatLoaderXSM::_get_resource_type(String const& path) const {
	return path.get_extension().to_lower() == "xsm" ? "Animation" : "";
}
