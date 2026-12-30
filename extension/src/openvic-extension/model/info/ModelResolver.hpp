#pragma once

#include <string_view>
#include <unordered_set>

#include <godot_cpp/variant/string.hpp>

#include <openvic-simulation/interface/GFXObject.hpp>
#include <openvic-simulation/types/OrderedContainers.hpp>

#include "ActorModel.hpp"

namespace OpenVic {
	class ModelResolver {
		using animation_map_t = deque_ordered_map<GFX::Actor::Animation const*, godot::Ref<ActorAnimation>>;
		using model_map_t = deque_ordered_map<GFX::Actor const*, godot::Ref<ActorModel>>;

		animation_map_t animation_cache;
		model_map_t model_cache;
		std::unordered_set<GFX::Actor const*> actors_being_built;

		godot::String resolve_game_file_path(std::string_view file) const;
		godot::Ref<ActorAnimation> get_actor_animation(GFX::Actor::Animation const& animation);

	public:
		GFX::Actor const* get_actor(std::string_view name, bool error_on_fail = true) const;
		GFX::Actor const* get_cultural_actor(
			std::string_view culture, std::string_view name, std::string_view fallback_name
		) const;
		godot::Ref<ActorModel> get_actor_model(GFX::Actor const& actor);
		godot::Ref<ActorModel> get_cultural_gun_model(godot::String const& culture);
		godot::Ref<ActorModel> get_cultural_helmet_model(godot::String const& culture);
		godot::Ref<ActorModel> get_flag_model(bool floating);
	};
}
