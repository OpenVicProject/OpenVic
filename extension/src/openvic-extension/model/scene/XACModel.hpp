#pragma once

#include <vector>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/transform3d.hpp>

namespace OpenVic {
	class XACModelBuilder;

	/* A bone in an XAC model's skeleton. */
	struct xac_bone {
		godot::String name;
		godot::Transform3D transform;
		int32_t parent = -1;
	};

	/* A pre-built submesh instantiated by XACModel::generate_node(). */
	struct xac_mesh_part {
		godot::Ref<godot::ArrayMesh> mesh;
		godot::String instance_name;
		int32_t diffuse_texture_index = -1;
		int32_t specular_texture_index = -1;
		int32_t scroll_index = -1;
	};

	/* A cached XAC model: skinned geometry and materials built once per file, from which cheap node
	 * instances are generated for each unit/building placed on the map. Loaded through ResourceLoader. */
	class XACModel : public godot::Resource {
		GDCLASS(XACModel, godot::Resource)

		friend class XACModelBuilder;

		godot::String base_name;
		bool has_specular_material = false;
		std::vector<xac_bone> bones;
		std::vector<xac_mesh_part> meshes;

	protected:
		static void _bind_methods();

	public:
		/* Builds a fresh node tree for this model. */
		godot::Node3D* generate_node(bool force_unit_script = false) const;
	};
}
