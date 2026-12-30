#pragma once

#include <godot_cpp/variant/typed_array.hpp>

#include <openvic-simulation/map/ProvinceInstance.hpp>

#include "BuildingInfo.hpp"
#include "ModelResolver.hpp"

namespace OpenVic {
	struct BuildingInstance;

	class BuildingModelProvider {
		ModelResolver& model_resolver;

		bool add_building(
			BuildingInstance const& building, ProvinceInstance const& province, godot::TypedArray<BuildingInfo>& building_array
		);

	public:
		BuildingModelProvider(ModelResolver& resolver) : model_resolver(resolver) {}

		godot::TypedArray<BuildingInfo> get_buildings();
	};
}
