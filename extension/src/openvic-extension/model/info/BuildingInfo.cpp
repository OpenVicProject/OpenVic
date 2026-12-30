#include "BuildingInfo.hpp"

#include <godot_cpp/classes/global_constants.hpp>

#include "openvic-extension/core/Bind.hpp"

using namespace OpenVic;
using namespace godot;

void BuildingInfo::_bind_methods() {
	OV_BIND_METHOD(BuildingInfo::get_model);
	OV_BIND_METHOD(BuildingInfo::set_model, { "model" });
	OV_BIND_METHOD(BuildingInfo::get_position);
	OV_BIND_METHOD(BuildingInfo::set_position, { "position" });
	OV_BIND_METHOD(BuildingInfo::get_rotation);
	OV_BIND_METHOD(BuildingInfo::set_rotation, { "rotation" });

	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "model", PROPERTY_HINT_RESOURCE_TYPE, "ActorModel"), "set_model", "get_model");
	ADD_PROPERTY(PropertyInfo(Variant::VECTOR2, "position"), "set_position", "get_position");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "rotation"), "set_rotation", "get_rotation");
}
