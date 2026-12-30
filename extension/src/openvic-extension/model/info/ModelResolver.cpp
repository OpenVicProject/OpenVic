#include "ModelResolver.hpp"

#include <cstddef>
#include <optional>
#include <span>

#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <openvic-simulation/core/memory/String.hpp>
#include <openvic-simulation/core/string/Utility.hpp>
#include <openvic-simulation/population/Culture.hpp>

#include "openvic-extension/core/Convert.hpp"
#include "openvic-extension/singletons/GameSingleton.hpp"
#include "openvic-extension/utility/Utilities.hpp"

using namespace godot;
using namespace OpenVic;

GFX::Actor const* ModelResolver::get_actor(std::string_view name, bool error_on_fail) const {
	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, nullptr);

	GFX::Actor const* actor =
		game_singleton->get_definition_manager().get_ui_manager().get_cast_object_by_identifier<GFX::Actor>(name);

	if (error_on_fail) {
		ERR_FAIL_NULL_V_MSG(actor, nullptr, Utilities::format("Failed to find actor \"%s\"", convert_to<String>(name)));
	}

	return actor;
}

GFX::Actor const* ModelResolver::get_cultural_actor(
	std::string_view culture, std::string_view name, std::string_view fallback_name
) const {
	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, nullptr);

	ERR_FAIL_COND_V_MSG(
		culture.empty() || name.empty(),
		nullptr,
		Utilities::format(
			"Failed to find actor \"%s\" for culture \"%s\" - neither can be empty",
			convert_to<String>(name),
			convert_to<String>(culture)
		)
	);

	memory::string actor_name = append_string_views(culture, name);

	GFX::Actor const* actor = get_actor(actor_name, false);

	if (actor == nullptr) {
		CultureManager const& manager = game_singleton->get_definition_manager().get_pop_manager().get_culture_manager();
		/* If no Actor exists for the specified GraphicalCultureType then try the default instead. */
		GraphicalCultureType const* default_graphical_culture_type = manager.get_default_graphical_culture_type();

		if (default_graphical_culture_type != nullptr && default_graphical_culture_type->get_identifier() != culture) {
			actor_name = append_string_views(default_graphical_culture_type->get_identifier(), name);

			actor = get_actor(actor_name, false);
		}

		if (actor == nullptr && !fallback_name.empty() && fallback_name != name) {
			return get_cultural_actor(culture, fallback_name, {});
		}
	}

	ERR_FAIL_NULL_V_MSG(
		actor,
		nullptr,
		Utilities::format(
			"Failed to find actor \"%s\" for culture \"%s\"", convert_to<String>(name), convert_to<String>(culture)
		)
	);

	return actor;
}

Ref<ActorAnimation> ModelResolver::get_actor_animation(GFX::Actor::Animation const& animation) {
	const animation_map_t::const_iterator it = animation_cache.find(&animation);
	if (it != animation_cache.end()) {
		return it->second;
	}

	Ref<ActorAnimation> actor_animation;
	actor_animation.instantiate();

	actor_animation->set_file(resolve_game_file_path(animation.get_file()));
	actor_animation->set_scroll_time(static_cast<float>(animation.get_scroll_time()));

	animation_cache.emplace(&animation, actor_animation);

	return actor_animation;
}

/* Resolves a file referenced by game definitions against the game's file paths so it can be loaded
 * directly via ResourceLoader (see ResourceFormatLoaderXAC / ResourceFormatLoaderXSM). */
String ModelResolver::resolve_game_file_path(std::string_view file) const {
	String resolved_file = convert_to<String>(file);
	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	if (game_singleton != nullptr) {
		String const resolved_path = game_singleton->lookup_file_path(resolved_file);
		if (!resolved_path.is_empty()) {
			resolved_file = resolved_path;
		}
	}
	return resolved_file;
}

Ref<ActorModel> ModelResolver::get_actor_model(GFX::Actor const& actor) {
	const model_map_t::const_iterator it = model_cache.find(&actor);
	if (it != model_cache.end()) {
		return it->second;
	}

	Ref<ActorModel> actor_model;
	actor_model.instantiate();

	/* Guard against cyclic actor attachments, which would otherwise recurse until the stack overflows */
	if (!actors_being_built.insert(&actor).second) {
		UtilityFunctions::push_error(
			vformat("Cyclic actor attachment detected for actor \"%s\"", convert_to<String>(actor.get_name()))
		);
		return {};
	}

	actor_model->set_file(resolve_game_file_path(actor.get_model_file()));
	actor_model->set_scale(static_cast<float>(actor.get_scale()));

	if (std::optional<GFX::Actor::Animation> const& idle_animation = actor.get_idle_animation(); idle_animation) {
		actor_model->set_idle_animation(get_actor_animation(*idle_animation));
	}

	if (std::optional<GFX::Actor::Animation> const& move_animation = actor.get_move_animation(); move_animation) {
		actor_model->set_move_animation(get_actor_animation(*move_animation));
	}

	if (std::optional<GFX::Actor::Animation> const& attack_animation = actor.get_attack_animation(); attack_animation) {
		actor_model->set_attack_animation(get_actor_animation(*attack_animation));
	}

	std::span<const GFX::Actor::Attachment> const attachments = actor.get_attachments();

	if (!attachments.empty()) {
		TypedArray<ActorAttachment> attachments_array;

		for (size_t idx = 0; idx < attachments.size(); ++idx) {
			GFX::Actor::Attachment const& attachment = attachments[idx];

			GFX::Actor const* const attachment_actor = get_actor(attachment.get_actor_name());

			ERR_CONTINUE_MSG(
				attachment_actor == nullptr,
				Utilities::format(
					"Failed to find \"%s\" attachment actor for actor \"%s\"",
					convert_to<String>(attachment.get_actor_name()),
					convert_to<String>(actor.get_name())
				)
			);

			Ref<ActorModel> const attachment_model = get_actor_model(*attachment_actor);
			if (attachment_model.is_null()) {
				continue;
			}

			Ref<ActorAttachment> actor_attachment;
			actor_attachment.instantiate();

			actor_attachment->set_node_name(convert_to<String>(attachment.get_attach_node()));
			actor_attachment->set_model(attachment_model);

			attachments_array.push_back(actor_attachment);
		}

		if (!attachments_array.is_empty()) {
			actor_model->set_attachments(attachments_array);
		}
	}

	model_cache.emplace(&actor, actor_model);
	actors_being_built.erase(&actor);

	return actor_model;
}

Ref<ActorModel> ModelResolver::get_cultural_gun_model(String const& culture) {
	static constexpr std::string_view gun_actor_name = "Gun1";

	GFX::Actor const* actor = get_cultural_actor(convert_to<std::string>(culture), gun_actor_name, {});

	ERR_FAIL_NULL_V(actor, nullptr);

	return get_actor_model(*actor);
}

Ref<ActorModel> ModelResolver::get_cultural_helmet_model(String const& culture) {
	static constexpr std::string_view helmet_actor_name = "Helmet1";

	GFX::Actor const* actor = get_cultural_actor(convert_to<std::string>(culture), helmet_actor_name, {});

	ERR_FAIL_NULL_V(actor, nullptr);

	return get_actor_model(*actor);
}

Ref<ActorModel> ModelResolver::get_flag_model(bool floating) {
	static constexpr std::string_view flag_name = "Flag";
	static constexpr std::string_view flag_floating_name = "FlagFloating";

	GFX::Actor const* actor = get_actor(floating ? flag_floating_name : flag_name);

	ERR_FAIL_NULL_V(actor, nullptr);

	return get_actor_model(*actor);
}
