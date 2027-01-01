#include "BuildingModelProvider.hpp"

#include <string>

#include <godot_cpp/variant/utility_functions.hpp>

#include <openvic-simulation/core/memory/String.hpp>
#include <openvic-simulation/core/string/Utility.hpp>

#include "openvic-extension/core/Convert.hpp"
#include "openvic-extension/singletons/GameSingleton.hpp"
#include "openvic-extension/utility/Utilities.hpp"

using namespace godot;
using namespace OpenVic;

bool BuildingModelProvider::add_building(
	BuildingInstance const& building, ProvinceInstance const& province, TypedArray<BuildingInfo>& building_array
) {
	ProvinceDefinition const& province_definition = province.province_definition;

	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, false);

	std::string suffix;

	BuildingTypeManager const& manager =
		game_singleton->get_definition_manager().get_economy_manager().get_building_type_manager();
	if (&building.building_type == manager.get_port_building_type()) {
		/* Port */
		if (!province_definition.has_port()) {
			return true;
		}

		if (building.get_level() > building_level_t(0)) {
			suffix = std::to_string(type_safe::get(building.get_level()));
		}

		if (!province.get_navies().empty()) {
			suffix += "_ships";
		}
	} else if (building.get_identifier() == "fort") {
		/* Fort */
		if (building.get_level() < building_level_t(1)) {
			return true;
		}

		if (building.get_level() > building_level_t(1)) {
			suffix = std::to_string(type_safe::get(building.get_level()));
		}
	} else {
		// TODO - railroad (trainstations)
		return true;
	}

	fvec2_t const* position_ptr = province_definition.get_building_position(&building.building_type);
	const float rotation = static_cast<float>(province_definition.get_building_rotation(&building.building_type));

	const memory::string actor_name = append_string_views("building_", building.get_identifier(), suffix);

	GFX::Actor const* actor = model_resolver.get_actor(actor_name);
	ERR_FAIL_NULL_V_MSG(
		actor,
		false,
		Utilities::format(
			"Failed to find \"%s\" actor for building \"%s\" in province \"%s\"",
			convert_to<String>(actor_name),
			convert_to<String>(building.get_identifier()),
			convert_to<String>(province.get_identifier())
		)
	);

	Ref<BuildingInfo> building_info;
	building_info.instantiate();

	building_info->set_model(model_resolver.get_actor_model(*actor));

	building_info->set_position(
		game_singleton->normalise_map_position(position_ptr != nullptr ? *position_ptr : province_definition.get_centre())
	);

	building_info->set_rotation(rotation);

	building_array.push_back(building_info);

	return true;
}

TypedArray<BuildingInfo> BuildingModelProvider::get_buildings() {
	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, {});
	InstanceManager const* instance_manager = game_singleton->get_instance_manager();
	ERR_FAIL_NULL_V(instance_manager, {});

	TypedArray<BuildingInfo> ret;

	for (ProvinceInstance const& province : instance_manager->get_map_instance().get_province_instances()) {
		if (!province.province_definition.is_water()) {
			for (BuildingInstance const& building : province.get_buildings()) {
				if (!add_building(building, province, ret)) {
					UtilityFunctions::push_error(
						"Error adding building \"",
						convert_to<String>(building.get_identifier()),
						"\" to province \"",
						convert_to<String>(province.get_identifier()),
						"\""
					);
				}
			}
		}
	}

	return ret;
}
