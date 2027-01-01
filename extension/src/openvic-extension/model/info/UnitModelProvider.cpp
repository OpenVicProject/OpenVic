#include "UnitModelProvider.hpp"

#include <numbers>
#include <string_view>

#include <godot_cpp/variant/utility_functions.hpp>

#include <openvic-simulation/map/ProvinceInstance.hpp>
#include <openvic-simulation/politics/Government.hpp>
#include <openvic-simulation/population/Culture.hpp>

#include "openvic-extension/core/Convert.hpp"
#include "openvic-extension/singletons/GameSingleton.hpp"
#include "openvic-extension/utility/Utilities.hpp"

using namespace godot;
using namespace OpenVic;

/* Returns false if an error occurs while trying to add a unit model for the province, true otherwise.
 * Returning true doesn't necessarily mean a unit was added, e.g. when units is empty. */
template<unit_branch_t Branch>
bool UnitModelProvider::add_unit(
	std::span<const std::reference_wrapper<UnitInstanceGroupBranched<Branch>>> units, TypedArray<UnitInfo>& unit_array
) {
	using _UnitInstanceGroup = UnitInstanceGroupBranched<Branch>;

	GameSingleton* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, false);

	if (units.empty()) {
		return true;
	}

	bool ret = true;

	/* Last unit to enter the province is shown on top. */
	std::span<const std::reference_wrapper<UnitInstanceGroupBranched<Branch>>> visible_units = units;
	if constexpr (Branch == unit_branch_t::LAND) {
		while (!visible_units.empty() && visible_units.back().get().get_transport_navy() != nullptr) {
			visible_units = visible_units.first(visible_units.size() - 1);
		}
	}

	if (visible_units.empty()) {
		return true;
	}

	_UnitInstanceGroup& unit = visible_units.back().get();
	ERR_FAIL_COND_V_MSG(unit.empty(), false, Utilities::format("Empty unit \"%s\"", convert_to<String>(unit.get_name())));

	CountryDefinition const& country_definition = unit.get_country().country_definition;

	GraphicalCultureType const& graphical_culture_type = country_definition.graphical_culture;
	UnitType const* display_unit_type = unit.get_display_unit_type();
	ERR_FAIL_NULL_V_MSG(
		display_unit_type,
		false,
		Utilities::format("Failed to get display unit type for unit \"%s\"", convert_to<String>(unit.get_name()))
	);

	std::string_view actor_name = display_unit_type->get_sprite();
	std::string_view mount_actor_name, mount_attach_node_name;

	if constexpr (Branch == unit_branch_t::LAND) {
		RegimentType const* regiment_type = static_cast<RegimentType const*>(display_unit_type);

		if (!regiment_type->get_sprite_override().empty()) {
			actor_name = regiment_type->get_sprite_override();
		}

		if (regiment_type->get_sprite_mount().empty() == regiment_type->get_sprite_mount_attach_node().empty()) {
			if (!regiment_type->get_sprite_mount().empty()) {
				mount_actor_name = regiment_type->get_sprite_mount();
				mount_attach_node_name = regiment_type->get_sprite_mount_attach_node();
			}
		} else {
			UtilityFunctions::push_error(
				"Mount sprite and attach node must both be set or both be empty - regiment type \"",
				convert_to<String>(regiment_type->get_identifier()),
				"\" has mount \"",
				convert_to<String>(regiment_type->get_sprite_mount()),
				"\" and attach node \"",
				convert_to<String>(regiment_type->get_sprite_mount_attach_node()),
				"\""
			);
			ret = false;
		}
	}

	static constexpr std::string_view default_fallback_actor_name = "Infantry";
	GFX::Actor const* actor = model_resolver.get_cultural_actor(
		graphical_culture_type.get_identifier(), actor_name, default_fallback_actor_name
	);

	ERR_FAIL_NULL_V_MSG(
		actor,
		false,
		Utilities::format(
			"Failed to find \"%s\" actor of graphical culture type \"%s\" for unit \"%s\"",
			convert_to<String>(display_unit_type->get_sprite()),
			convert_to<String>(graphical_culture_type.get_identifier()),
			convert_to<String>(unit.get_name())
		)
	);

	Ref<UnitInfo> unit_info;
	unit_info.instantiate();

	unit_info->set_culture(convert_to<String>(graphical_culture_type.get_identifier()));

	unit_info->set_model(model_resolver.get_actor_model(*actor));

	if (!mount_actor_name.empty() && !mount_attach_node_name.empty()) {
		GFX::Actor const* mount_actor = model_resolver.get_actor(mount_actor_name);

		if (mount_actor != nullptr) {
			unit_info->set_mount_model(model_resolver.get_actor_model(*mount_actor));
			unit_info->set_mount_attach_node(convert_to<String>(mount_attach_node_name));
		} else {
			UtilityFunctions::push_error(
				Utilities::format(
					"Failed to find \"%s\" mount actor of graphical culture type \"%s\" for unit \"%s\"",
					convert_to<String>(mount_actor_name),
					convert_to<String>(graphical_culture_type.get_identifier()),
					convert_to<String>(unit.get_name())
				)
			);
			ret = false;
		}
	}

	StringName flag_type;
	CountryInstance* const country_instance =
		game_singleton->get_instance_manager()->get_country_instance_manager().get_country_instance_by_identifier(
			country_definition.get_identifier()
		);
	if (country_instance != nullptr) {
		if (GovernmentType const* const flag_government = country_instance->flag_government_type.get_untracked()) {
			flag_type = convert_to<StringName>(flag_government->get_flag_type());
		}
	}
	unit_info->set_flag_index(game_singleton->get_flag_sheet_index(country_definition.index, flag_type));

	unit_info->set_flag_floating(display_unit_type->has_floating_flag);

	unit_info->set_position(
		game_singleton->normalise_map_position(unit.get_location().province_definition.get_unit_position())
	);

	if (display_unit_type->unit_category != UnitType::unit_category_t::INFANTRY) {
		unit_info->set_rotation(-0.25f * std::numbers::pi_v<float>);
	}

	unit_info->set_primary_colour(convert_to<Color>(country_definition.get_primary_unit_colour()));
	unit_info->set_secondary_colour(convert_to<Color>(country_definition.get_secondary_unit_colour()));
	unit_info->set_tertiary_colour(convert_to<Color>(country_definition.get_tertiary_unit_colour()));

	unit_array.push_back(unit_info);

	return ret;
}

TypedArray<UnitInfo> UnitModelProvider::get_units() {
	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, {});
	InstanceManager const* instance_manager = game_singleton->get_instance_manager();
	ERR_FAIL_NULL_V(instance_manager, {});

	TypedArray<UnitInfo> ret;

	for (ProvinceInstance const& province : instance_manager->get_map_instance().get_province_instances()) {
		if (province.province_definition.is_water()) {
			if (!add_unit(std::span { province.get_navies() }, ret)) {
				UtilityFunctions::push_error(
					"Error adding navy to province \"", convert_to<String>(province.get_identifier()), "\""
				);
			}
		} else {
			if (!add_unit(std::span { province.get_armies() }, ret)) {
				UtilityFunctions::push_error(
					"Error adding army to province \"", convert_to<String>(province.get_identifier()), "\""
				);
			}
		}
	}

	return ret;
}
