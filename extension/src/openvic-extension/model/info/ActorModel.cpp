#include "ActorModel.hpp"

#include <godot_cpp/classes/global_constants.hpp>

#include "openvic-extension/core/Bind.hpp"

using namespace OpenVic;
using namespace godot;

void ActorAnimation::_bind_methods() {
	OV_BIND_METHOD(ActorAnimation::get_file);
	OV_BIND_METHOD(ActorAnimation::set_file, { "file" });
	OV_BIND_METHOD(ActorAnimation::get_scroll_time);
	OV_BIND_METHOD(ActorAnimation::set_scroll_time, { "time" });

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "file"), "set_file", "get_file");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "scroll_time"), "set_scroll_time", "get_scroll_time");
}

void ActorAttachment::_bind_methods() {
	OV_BIND_METHOD(ActorAttachment::get_node_name);
	OV_BIND_METHOD(ActorAttachment::set_node_name, { "node_name" });
	OV_BIND_METHOD(ActorAttachment::get_model);
	OV_BIND_METHOD(ActorAttachment::set_model, { "model" });

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "node_name"), "set_node_name", "get_node_name");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "model", PROPERTY_HINT_RESOURCE_TYPE, "ActorModel"), "set_model", "get_model");
}

void ActorModel::_bind_methods() {
	OV_BIND_METHOD(ActorModel::get_file);
	OV_BIND_METHOD(ActorModel::set_file, { "file" });
	OV_BIND_METHOD(ActorModel::get_scale);
	OV_BIND_METHOD(ActorModel::set_scale, { "scale" });
	OV_BIND_METHOD(ActorModel::get_idle_animation);
	OV_BIND_METHOD(ActorModel::set_idle_animation, { "animation" });
	OV_BIND_METHOD(ActorModel::get_move_animation);
	OV_BIND_METHOD(ActorModel::set_move_animation, { "animation" });
	OV_BIND_METHOD(ActorModel::get_attack_animation);
	OV_BIND_METHOD(ActorModel::set_attack_animation, { "animation" });
	OV_BIND_METHOD(ActorModel::get_attachments);
	OV_BIND_METHOD(ActorModel::set_attachments, { "attachments" });

	ADD_PROPERTY(PropertyInfo(Variant::STRING, "file"), "set_file", "get_file");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "scale"), "set_scale", "get_scale");
	ADD_PROPERTY(
		PropertyInfo(Variant::OBJECT, "idle_animation", PROPERTY_HINT_RESOURCE_TYPE, "ActorAnimation"),
		"set_idle_animation",
		"get_idle_animation"
	);
	ADD_PROPERTY(
		PropertyInfo(Variant::OBJECT, "move_animation", PROPERTY_HINT_RESOURCE_TYPE, "ActorAnimation"),
		"set_move_animation",
		"get_move_animation"
	);
	ADD_PROPERTY(
		PropertyInfo(Variant::OBJECT, "attack_animation", PROPERTY_HINT_RESOURCE_TYPE, "ActorAnimation"),
		"set_attack_animation",
		"get_attack_animation"
	);
	ADD_PROPERTY(PropertyInfo(Variant::ARRAY, "attachments"), "set_attachments", "get_attachments");
}
