#include "XACModel.hpp"

#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/script.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/variant/string_name.hpp>

#include "openvic-extension/core/Bind.hpp"

using namespace ::OpenVic;
using namespace ::godot;

void XACModel::_bind_methods() {
	OV_BIND_METHOD(XACModel::generate_node, { "force_unit_script" }, false);
}

Node3D* XACModel::generate_node(bool force_unit_script) const {
	static const StringName skeleton_name = "skeleton";
	static const uint32_t extra_cull_margin = 2;
	static const float mesh_sorting_offset = 20.0;
	static const StringName key_diffuse = "tex_index_diffuse";
	static const StringName key_specular = "tex_index_specular";
	static const StringName key_scroll = "scroll_tex_index_diffuse";

	Node3D* node = memnew(Node3D);
	node->set_name(base_name);

	Skeleton3D* skeleton = nullptr;
	if (!bones.empty()) {
		skeleton = memnew(Skeleton3D);
		skeleton->set_name(skeleton_name);
		for (size_t i = 0; i < bones.size(); i++) {
			xac_bone const& bone = bones[i];
			int32_t const bone_id = static_cast<int32_t>(i);
			skeleton->add_bone(bone.name);
			skeleton->set_bone_parent(bone_id, bone.parent);
			skeleton->set_bone_rest(bone_id, bone.transform);
			skeleton->set_bone_pose(bone_id, bone.transform);
		}
		node->add_child(skeleton);
	}

	for (xac_mesh_part const& part : meshes) {
		MeshInstance3D* mesh_inst = memnew(MeshInstance3D);
		mesh_inst->set_mesh(part.mesh);
		mesh_inst->set_extra_cull_margin(extra_cull_margin);
		mesh_inst->set_sorting_offset(mesh_sorting_offset);
		node->add_child(mesh_inst);
		mesh_inst->set_owner(node);
		if (skeleton != nullptr) {
			mesh_inst->set_skeleton_path(mesh_inst->get_path_to(skeleton));
			if (!part.instance_name.is_empty()) {
				mesh_inst->set_name(part.instance_name);
			}
		}
		if (part.diffuse_texture_index != -1) {
			mesh_inst->set_instance_shader_parameter(key_diffuse, part.diffuse_texture_index);
		}
		if (part.specular_texture_index != -1) {
			mesh_inst->set_instance_shader_parameter(key_specular, part.specular_texture_index);
		}
		if (part.scroll_index != -1) {
			mesh_inst->set_instance_shader_parameter(key_scroll, part.scroll_index);
		}
	}

	if (force_unit_script || has_specular_material) {
		static Ref<Script> const unit_model_script = ResourceLoader::get_singleton()->load("res://src/Model/UnitModel.gd");
		node->set_script(unit_model_script);
	}
	return node;
}
