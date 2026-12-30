#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include "ActorModel.hpp"

namespace OpenVic {
	class UnitInfo : public godot::Resource {
		GDCLASS(UnitInfo, godot::Resource)

		godot::String culture;
		godot::Ref<ActorModel> model;
		godot::Ref<ActorModel> mount_model;
		godot::String mount_attach_node;
		int32_t flag_index = 0;
		bool flag_floating = false;
		godot::Vector2 position;
		float rotation = 0.0;
		godot::Color primary_colour;
		godot::Color secondary_colour;
		godot::Color tertiary_colour;

	protected:
		static void _bind_methods();

	public:
		godot::String get_culture() const {
			return culture;
		}
		void set_culture(godot::String const& culture_in) {
			culture = culture_in;
		}
		godot::Ref<ActorModel> get_model() const {
			return model;
		}
		void set_model(godot::Ref<ActorModel> const& model_in) {
			model = model_in;
		}
		godot::Ref<ActorModel> get_mount_model() const {
			return mount_model;
		}
		void set_mount_model(godot::Ref<ActorModel> const& mount_model_in) {
			mount_model = mount_model_in;
		}
		godot::String get_mount_attach_node() const {
			return mount_attach_node;
		}
		void set_mount_attach_node(godot::String const& node_name_in) {
			mount_attach_node = node_name_in;
		}
		int32_t get_flag_index() const {
			return flag_index;
		}
		void set_flag_index(int32_t index_in) {
			flag_index = index_in;
		}
		bool get_flag_floating() const {
			return flag_floating;
		}
		void set_flag_floating(bool floating_in) {
			flag_floating = floating_in;
		}
		godot::Vector2 get_position() const {
			return position;
		}
		void set_position(godot::Vector2 const& position_in) {
			position = position_in;
		}
		float get_rotation() const {
			return rotation;
		}
		void set_rotation(float rotation_in) {
			rotation = rotation_in;
		}
		godot::Color get_primary_colour() const {
			return primary_colour;
		}
		void set_primary_colour(godot::Color const& colour_in) {
			primary_colour = colour_in;
		}
		godot::Color get_secondary_colour() const {
			return secondary_colour;
		}
		void set_secondary_colour(godot::Color const& colour_in) {
			secondary_colour = colour_in;
		}
		godot::Color get_tertiary_colour() const {
			return tertiary_colour;
		}
		void set_tertiary_colour(godot::Color const& colour_in) {
			tertiary_colour = colour_in;
		}
	};
}
