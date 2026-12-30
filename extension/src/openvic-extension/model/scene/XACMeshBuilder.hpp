#pragma once

#include <vector>

#include "../format/XACFormat.hpp"
#include "XACMaterialBuilder.hpp"
#include "XACModel.hpp"

namespace OpenVic {
	class XACMeshBuilder {
	public:
		/* Pre-builds one mesh part per submesh of the given mesh, skinning vertices when skinning data is
		 * provided. */
		static std::vector<xac_mesh_part> build_mesh(
			mesh_t const& mesh, skinning_t const* skin, std::vector<material_mapping> const& materials
		);

		static bool mesh_is_skinned(mesh_t const& mesh, skinning_t const* skin);
	};
}
