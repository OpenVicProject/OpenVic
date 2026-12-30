#pragma once

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace OpenVic {
	/* A reference to a single XSM animation file used by an actor model, plus the scroll speed used when
	 * the animation is played. */
	class ActorAnimation : public godot::Resource {
		GDCLASS(ActorAnimation, godot::Resource)

		godot::String file;
		float scroll_time = 0.0;

	protected:
		static void _bind_methods();

	public:
		godot::String get_file() const {
			return file;
		}
		void set_file(godot::String const& file_in) {
			file = file_in;
		}
		float get_scroll_time() const {
			return scroll_time;
		}
		void set_scroll_time(float time_in) {
			scroll_time = time_in;
		}
	};

	class ActorModel;

	/* An actor model attached to a named bone/node of another actor model. */
	class ActorAttachment : public godot::Resource {
		GDCLASS(ActorAttachment, godot::Resource)

		godot::String node_name;
		godot::Ref<ActorModel> model;

	protected:
		static void _bind_methods();

	public:
		godot::String get_node_name() const {
			return node_name;
		}
		void set_node_name(godot::String const& node_name_in) {
			node_name = node_name_in;
		}
		godot::Ref<ActorModel> get_model() const {
			return model;
		}
		void set_model(godot::Ref<ActorModel> const& model_in) {
			model = model_in;
		}
	};

	/* The model data for a single GFX actor. */
	class ActorModel : public godot::Resource {
		GDCLASS(ActorModel, godot::Resource)

		godot::String file;
		float scale = 1.0;
		godot::Ref<ActorAnimation> idle_animation;
		godot::Ref<ActorAnimation> move_animation;
		godot::Ref<ActorAnimation> attack_animation;
		godot::TypedArray<ActorAttachment> attachments;

	protected:
		static void _bind_methods();

	public:
		godot::String get_file() const {
			return file;
		}
		void set_file(godot::String const& file_in) {
			file = file_in;
		}
		float get_scale() const {
			return scale;
		}
		void set_scale(float scale_in) {
			scale = scale_in;
		}
		godot::Ref<ActorAnimation> get_idle_animation() const {
			return idle_animation;
		}
		void set_idle_animation(godot::Ref<ActorAnimation> const& animation_in) {
			idle_animation = animation_in;
		}
		godot::Ref<ActorAnimation> get_move_animation() const {
			return move_animation;
		}
		void set_move_animation(godot::Ref<ActorAnimation> const& animation_in) {
			move_animation = animation_in;
		}
		godot::Ref<ActorAnimation> get_attack_animation() const {
			return attack_animation;
		}
		void set_attack_animation(godot::Ref<ActorAnimation> const& animation_in) {
			attack_animation = animation_in;
		}
		godot::TypedArray<ActorAttachment> get_attachments() const {
			return attachments;
		}
		void set_attachments(godot::TypedArray<ActorAttachment> const& attachments_in) {
			attachments = attachments_in;
		}
	};
}
