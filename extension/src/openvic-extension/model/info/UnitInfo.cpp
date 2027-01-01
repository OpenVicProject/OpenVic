#include "UnitInfo.hpp"

#include <godot_cpp/classes/global_constants.hpp>

#include "openvic-extension/core/Bind.hpp"

using namespace OpenVic;
using namespace godot;

void UnitInfo::_bind_methods() {
	OV_BIND_METHOD(UnitInfo::get_culture);
	OV_BIND_METHOD(UnitInfo::set_culture, { "culture" });
	OV_BIND_METHOD(UnitInfo::get_model);
	OV_BIND_METHOD(UnitInfo::set_model, { "model" });
	OV_BIND_METHOD(UnitInfo::get_mount_model);
	OV_BIND_METHOD(UnitInfo::set_mount_model, { "model" });
	OV_BIND_METHOD(UnitInfo::get_mount_attach_node);
	OV_BIND_METHOD(UnitInfo::set_mount_attach_node, { "node_name" });
	OV_BIND_METHOD(UnitInfo::get_flag_index);
	OV_BIND_METHOD(UnitInfo::set_flag_index, { "index" });
	OV_BIND_METHOD(UnitInfo::get_flag_floating);
	OV_BIND_METHOD(UnitInfo::set_flag_floating, { "floating" });
	OV_BIND_METHOD(UnitInfo::get_position);
	OV_BIND_METHOD(UnitInfo::set_position, { "position" });
	OV_BIND_METHOD(UnitInfo::get_rotation);
	OV_BIND_METHOD(UnitInfo::set_rotation, { "rotation" });
	OV_BIND_METHOD(UnitInfo::get_primary_colour);
	OV_BIND_METHOD(UnitInfo::set_primary_colour, { "colour" });
	OV_BIND_METHOD(UnitInfo::get_secondary_colour);
	OV_BIND_METHOD(UnitInfo::set_secondary_colour, { "colour" });
	OV_BIND_METHOD(UnitInfo::get_tertiary_colour);
	OV_BIND_METHOD(UnitInfo::set_tertiary_colour, { "colour" });

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "culture"), "set_culture", "get_culture");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "model", PROPERTY_HINT_RESOURCE_TYPE, "ActorModel"), "set_model", "get_model");
	ADD_PROPERTY(
		PropertyInfo(Variant::OBJECT, "mount_model", PROPERTY_HINT_RESOURCE_TYPE, "ActorModel"),
		"set_mount_model",
		"get_mount_model"
	);
	ADD_PROPERTY(PropertyInfo(Variant::STRING, "mount_attach_node"), "set_mount_attach_node", "get_mount_attach_node");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "flag_index"), "set_flag_index", "get_flag_index");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "flag_floating"), "set_flag_floating", "get_flag_floating");
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "position"), "set_position", "get_position");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "rotation"), "set_rotation", "get_rotation");
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "primary_colour"), "set_primary_colour", "get_primary_colour");
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "secondary_colour"), "set_secondary_colour", "get_secondary_colour");
	ADD_PROPERTY(PropertyInfo(Variant::COLOR, "tertiary_colour"), "set_tertiary_colour", "get_tertiary_colour");
}
