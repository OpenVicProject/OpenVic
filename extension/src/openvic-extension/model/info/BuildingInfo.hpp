#pragma once

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include "ActorModel.hpp"

namespace OpenVic {
	class BuildingInfo : public godot::Resource {
		GDCLASS(BuildingInfo, godot::Resource)

		godot::Ref<ActorModel> model;
		godot::Vector2 position;
		float rotation = 0.0;

	protected:
		static void _bind_methods();

	public:
		godot::Ref<ActorModel> get_model() const {
			return model;
		}
		void set_model(godot::Ref<ActorModel> const& model_in) {
			model = model_in;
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
	};
}
