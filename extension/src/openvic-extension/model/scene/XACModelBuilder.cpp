#include "XACModelBuilder.hpp"

#include <set>

#include <godot_cpp/templates/mutex.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "../format/XACUtilities.hpp"
#include "XACMaterialBuilder.hpp"
#include "XACMeshBuilder.hpp"

using namespace ::OpenVic;
using namespace ::godot;

namespace {
	Transform3D make_transform(vec3d_t const& position, quat_v1_t const& quaternion, vec3d_t const& scale) {
		Basis basis = Basis();
		basis.set_quaternion(quat_v1_to_godot(quaternion));
		basis.scale(vec3d_to_godot(scale));
		return Transform3D(basis, vec3d_to_godot(position, true));
	}

	template<typename NodeT>
	std::vector<xac_bone> extract_bones(std::vector<NodeT> const& nodes) {
		std::vector<xac_bone> bones;
		bones.reserve(nodes.size());
		for (NodeT const& node : nodes) {
			xac_bone bone;
			bone.name = node.name;
			bone.transform = make_transform(node.packed.position, node.packed.rotation, node.packed.scale);
			int32_t parent_id = node.packed.parent_node_id;
			if (parent_id != -1 && (parent_id < 0 || parent_id >= static_cast<int32_t>(nodes.size()))) {
				UtilityFunctions::push_warning(
					vformat("Invalid bone parent %d for bone \"%s\", treating it as a root bone", parent_id, node.name)
				);
				parent_id = -1;
			}
			bone.parent = parent_id;
			bones.push_back(bone);
		}
		return bones;
	}
}

Ref<XACModel> XACModelBuilder::build_model(xac_model_data_t const& model, ShaderTextureAtlas& atlas) {
	// Workarounds for broken/unused meshes left in some Paradox models, carried over from the old GDScript loader
	static const StringName mesh_unused = "polySurface95";
	// Corresponds to the "arab_infantry_helmet" and is only valid as an attachment (i.e. skinned)
	// or when it is the model's sole mesh
	static const StringName mesh_helmet = "polySurface97";
	// FIXME: find a better solution if possible - some cruiser models don't properly mark their collision mesh, so the
	// collision cube is identified by name instead
	static const StringName mesh_collision_cube = "pCube1";

	Ref<XACModel> xac_model;
	xac_model.instantiate();

	xac_model->base_name = model.metadata.original_file_name.replace("\\", "/").get_file().get_basename();

	if (model.hierarchy_read) {
		xac_model->bones = extract_bones(model.hierarchy.node_data);
	} else {
		xac_model->bones = extract_bones(model.node_chunks);
	}

	std::vector<material_mapping> const material_mappings = XACMaterialBuilder::build_materials(model.materials, atlas);
	for (material_mapping const& material : material_mappings) {
		if (material.specular_texture_index != -1) {
			xac_model->has_specular_material = true;
			break;
		}
	}

	for (mesh_t const& mesh : model.meshes) {
		String mesh_node_name;
		int32_t const node_id = mesh.packed.node_id;
		bool node_id_resolved = false;
		if (model.hierarchy_read && node_id >= 0 && node_id < static_cast<int32_t>(model.hierarchy.node_data.size())) {
			mesh_node_name = model.hierarchy.node_data[node_id].name;
			node_id_resolved = true;
		} else if (node_id >= 0 && node_id < static_cast<int32_t>(model.node_chunks.size())) {
			mesh_node_name = model.node_chunks[node_id].name;
			node_id_resolved = true;
		}
		if (!node_id_resolved && node_id >= 0) {
			UtilityFunctions::push_warning(
				vformat("Mesh in model \"%s\" references node id %d which is out of range", xac_model->base_name, node_id)
			);
		}
		if (mesh_node_name == mesh_unused) {
			static std::set<StringName> warned_unused;
			static godot::Mutex warned_unused_mutex;
			godot::MutexLock warned_unused_lock(warned_unused_mutex);
			if (warned_unused.insert(mesh_node_name).second) {
				UtilityFunctions::push_warning(
					vformat("Skipping unused mesh \"%s\" in model \"%s\"", mesh_node_name, xac_model->base_name)
				);
			}
			continue;
		}
		if (mesh.packed.is_collision_mesh || mesh_node_name == mesh_collision_cube) {
			continue;
		}
		skinning_t const* mesh_skin = nullptr;
		for (skinning_t const& skin : model.skinnings) {
			if (skin.node_id == mesh.packed.node_id && skin.packed.is_for_collision == mesh.packed.is_collision_mesh) {
				mesh_skin = &skin;
				break;
			}
		}
		if (mesh_node_name == mesh_helmet && model.meshes.size() != 1 && !XACMeshBuilder::mesh_is_skinned(mesh, mesh_skin)) {
			UtilityFunctions::push_warning(vformat(
				"Skipping unused mesh \"%s\" in model \"%s\" because it was not the only mesh chunk in its file",
				mesh_node_name,
				xac_model->base_name
			));
			continue;
		}
		std::vector<xac_mesh_part> mesh_parts = XACMeshBuilder::build_mesh(mesh, mesh_skin, material_mappings);
		for (xac_mesh_part& mesh_part : mesh_parts) {
			mesh_part.instance_name = mesh_node_name;
		}
		xac_model->meshes.insert(xac_model->meshes.end(), mesh_parts.begin(), mesh_parts.end());
	}
	return xac_model;
}
