#pragma once

#include <functional>
#include <span>

#include <godot_cpp/variant/typed_array.hpp>

#include <openvic-simulation/military/UnitInstanceGroup.hpp>
#include <openvic-simulation/types/UnitBranchType.hpp>

#include "ModelResolver.hpp"
#include "UnitInfo.hpp"

namespace OpenVic {
	class UnitModelProvider {
		ModelResolver& model_resolver;

		template<unit_branch_t Branch>
		bool add_unit(
			std::span<const std::reference_wrapper<UnitInstanceGroupBranched<Branch>>> units,
			godot::TypedArray<UnitInfo>& unit_array
		);

	public:
		UnitModelProvider(ModelResolver& resolver) : model_resolver(resolver) {}

		godot::TypedArray<UnitInfo> get_units();
	};
}
