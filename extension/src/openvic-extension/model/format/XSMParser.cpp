#include "XSMParser.hpp"

#include <godot_cpp/variant/utility_functions.hpp>
using namespace ::OpenVic;
using namespace ::godot;
bool XSMParser::_read_xsm_header(Ref<FileAccess> const& file) {
	xsm_header_t header = {};
	ERR_FAIL_COND_V(!read_struct(file, header), false);
	ERR_FAIL_COND_V_MSG(
		header.format_identifier != XSM_FORMAT_SPECIFIER,
		false,
		vformat("Invalid XSM format identifier: %x (should be %x)", header.format_identifier, XSM_FORMAT_SPECIFIER)
	);
	ERR_FAIL_COND_V_MSG(
		header.version_major != XSM_VERSION_MAJOR || header.version_minor != XSM_VERSION_MINOR,
		false,
		vformat(
			"Invalid XSM version: %d.%d (should be %d.%d)",
			header.version_major,
			header.version_minor,
			XSM_VERSION_MAJOR,
			XSM_VERSION_MINOR
		)
	);
	ERR_FAIL_COND_V_MSG(header.big_endian != 0, false, "Invalid XSM endianness: big endian (only little endian is supported)");
	return true;
}
bool XSMParser::_read_xsm_metadata(Ref<FileAccess> const& file, xsm_metadata_t& metadata, int32_t version) {
	bool res = true;
	if (version != 1) {
		res &= read_struct(file, metadata.v2_data);
		metadata.has_v2_data = true;
	}
	res &= read_struct(file, metadata.packed);
	res &= read_string(file, metadata.source_app);
	res &= read_string(file, metadata.original_file_name);
	res &= read_string(file, metadata.export_date);
	res &= read_string(file, metadata.motion_name);
	return res;
}
bool XSMParser::_read_rot_keys(
	Ref<FileAccess> const& file, std::vector<rotation_key_t>* keys_out, int32_t count, int32_t version
) {
	bool res = true;
	if (version != 2) {
		std::vector<rotation_key_v1_t> rot_keys_v1;
		res &= read_struct_array(file, rot_keys_v1, count);
		for (rotation_key_v1_t const& key : rot_keys_v1) {
			keys_out->push_back({ quat_v1_to_godot(key.rotation), key.time });
		}
	} else {
		std::vector<rotation_key_v2_t> rot_keys_v2;
		res &= read_struct_array(file, rot_keys_v2, count);
		for (rotation_key_v2_t const& key : rot_keys_v2) {
			keys_out->push_back({ quat_v2_to_godot(key.rotation), key.time });
		}
	}
	return res;
}
bool XSMParser::_read_skeletal_submotion(Ref<FileAccess> const& file, skeletal_submotion_t& submotion, int32_t version) {
	bool res = true;
	if (version != 2) {
		submotion_rot_v1_pack_t rot_comps = {};
		res &= read_struct(file, rot_comps);
		submotion.pose_rotation = quat_v1_to_godot(rot_comps.pose_rotation);
		submotion.bind_pose_rotation = quat_v1_to_godot(rot_comps.bind_pose_rotation);
		submotion.pose_scale_rotation = quat_v1_to_godot(rot_comps.pose_scale_rotation);
		submotion.bind_pose_scale_rotation = quat_v1_to_godot(rot_comps.bind_pose_scale_rotation);
	} else {
		submotion_rot_v2_pack_t rot_comps = {};
		res &= read_struct(file, rot_comps);
		submotion.pose_rotation = quat_v2_to_godot(rot_comps.pose_rotation);
		submotion.bind_pose_rotation = quat_v2_to_godot(rot_comps.bind_pose_rotation);
		submotion.pose_scale_rotation = quat_v2_to_godot(rot_comps.pose_scale_rotation);
		submotion.bind_pose_scale_rotation = quat_v2_to_godot(rot_comps.bind_pose_scale_rotation);
	}
	ERR_FAIL_COND_V(!read_struct(file, submotion.packed), false);
	res &= read_string(file, submotion.node_name, true);
	res &= read_struct_array(file, submotion.position_keys, submotion.packed.position_key_count);
	res &= _read_rot_keys(file, &submotion.rotation_keys, submotion.packed.rotation_key_count, version);
	res &= read_struct_array(file, submotion.scale_keys, submotion.packed.scale_key_count);
	res &= _read_rot_keys(file, &submotion.scale_rotation_keys, submotion.packed.scale_rotation_key_count, version);
	return res;
}
bool XSMParser::_read_xsm_bone_animation(Ref<FileAccess> const& file, bone_animation_t& bone_animation, int32_t version) {
	bone_animation.submotion_count = file->get_32();
	if (bone_animation.submotion_count < 0) {
		return false;
	}
	for (int32_t i = 0; i < bone_animation.submotion_count; i++) {
		skeletal_submotion_t submotion;
		if (!_read_skeletal_submotion(file, submotion, version)) {
			return false;
		}
		bone_animation.submotions.push_back(submotion);
	}
	return true;
}
bool XSMParser::_read_node_submotion(Ref<FileAccess> const& file, std::vector<node_submotion_t>* submotions) {
	bool res = true;
	node_submotion_t submotion;
	submotion_rot_v1_pack_t rot_comps = {};
	res &= read_struct(file, rot_comps);
	submotion.pose_rotation = quat_v1_to_godot(rot_comps.pose_rotation);
	submotion.bind_pose_rotation = quat_v1_to_godot(rot_comps.bind_pose_rotation);
	submotion.pose_scale_rotation = quat_v1_to_godot(rot_comps.pose_scale_rotation);
	submotion.bind_pose_scale_rotation = quat_v1_to_godot(rot_comps.bind_pose_scale_rotation);
	res &= read_struct(file, submotion.packed);
	res &= read_string(file, submotion.node_name);
	res &= read_struct_array(file, submotion.position_keys, submotion.packed.position_key_count);
	res &= _read_rot_keys(file, &submotion.rotation_keys, submotion.packed.rotation_key_count, 1);
	res &= read_struct_array(file, submotion.scale_keys, submotion.packed.scale_key_count);
	res &= _read_rot_keys(file, &submotion.scale_rotation_keys, submotion.packed.scale_rotation_key_count, 1);
	if (res) {
		submotions->push_back(submotion);
	}
	return res;
}
template<typename T>
float XSMParser::_add_submotion(Ref<Animation> anim, T const& submotion) {
	static const StringName SKELETON_NODE_PATH = "./skeleton:%s";
	float max_time = 0;
	String skeleton_path = vformat(SKELETON_NODE_PATH, submotion.node_name);
	int32_t pos_id = anim->add_track(Animation::TYPE_POSITION_3D);
	int32_t rot_id = anim->add_track(Animation::TYPE_ROTATION_3D);
	anim->track_set_path(pos_id, skeleton_path);
	anim->track_set_path(rot_id, skeleton_path);
	for (position_key_t const& key : submotion.position_keys) {
		anim->position_track_insert_key(pos_id, key.time, vec3d_to_godot(key.position, true));
		if (key.time > max_time) {
			max_time = key.time;
		}
	}
	for (rotation_key_t const& key : submotion.rotation_keys) {
		anim->rotation_track_insert_key(rot_id, key.time, key.rotation);
		if (key.time > max_time) {
			max_time = key.time;
		}
	}
	if (!submotion.scale_keys.empty()) {
		int32_t scale_id = anim->add_track(Animation::TYPE_SCALE_3D);
		anim->track_set_path(scale_id, skeleton_path);
		for (scale_key_t const& key : submotion.scale_keys) {
			anim->scale_track_insert_key(scale_id, key.time, vec3d_to_godot(key.scale));
			if (key.time > max_time) {
				max_time = key.time;
			}
		}
	}
	for (rotation_key_t const& key : submotion.scale_rotation_keys) {
		if (key.time > max_time) {
			max_time = key.time;
		}
	}
	// Static bones without keyframes fall back to the submotion rest pose; tracks that do have keys
	// keep their own frame-0 keys rather than being overwritten by the rest pose.
	if (anim->track_get_key_count(pos_id) == 0) {
		anim->position_track_insert_key(pos_id, 0, vec3d_to_godot(submotion.packed.pose_position, true));
	}
	if (anim->track_get_key_count(rot_id) == 0) {
		anim->rotation_track_insert_key(rot_id, 0, submotion.pose_rotation);
	}
	return max_time;
}
Ref<Animation> XSMParser::load_xsm_animation(Ref<FileAccess> const& file) {
	xsm_metadata_t metadata = {};
	bone_animation_t bone_anim;
	std::vector<node_submotion_t> node_submotions;
	bool res = _read_xsm_header(file);
	// FileAccess::eof_reached() is only true after reading past the end, so compare positions instead
	while (res && file->get_position() < file->get_length()) {
		chunk_header_t header = {};
		const int64_t chunk_start = file->get_position();
		if (!read_chunk_header(file, header)) {
			UtilityFunctions::push_warning(
				vformat("Truncated XSM chunk header: file: %s at %x", file->get_path(), chunk_start)
			);
			res = false;
			break;
		}
		bool chunk_failed = false;
		if (header.type == XSM_CHUNK_METADATA) {
			chunk_failed = !_read_xsm_metadata(file, metadata, header.version);
		} else if (header.type == XSM_CHUNK_NODE_SUBMOTION) {
			chunk_failed = !_read_node_submotion(file, &node_submotions);
		} else if (header.type == XSM_CHUNK_BONE_ANIMATION) {
			chunk_failed = !_read_xsm_bone_animation(file, bone_anim, header.version);
		} else {
			UtilityFunctions::print(vformat(
				"Unsupported XSM chunk: file: %s, type = %x, length = %x, version = %d at %x",
				file->get_path(),
				header.type,
				header.length,
				header.version,
				file->get_position()
			));
			if (header.length >= 0 && header.length + file->get_position() <= file->get_length()) {
				file->get_buffer(header.length);
			} else {
				res = false;
				break;
			}
		}
		if (chunk_failed) {
			UtilityFunctions::push_warning(vformat(
				"Failed to read XSM chunk: file: %s, type = %x, version = %d at %x",
				file->get_path(),
				header.type,
				header.version,
				chunk_start
			));
			res = false;
			break;
		}
	}
	if (!res) {
		return {};
	}

	Ref<Animation> anim;
	anim.instantiate();
	if (metadata.packed.fps > 0) {
		anim->set_step(1.0 / metadata.packed.fps);
	}
	anim->set_loop_mode(Animation::LOOP_LINEAR);

	float animation_length = 0.0;
	for (skeletal_submotion_t const& submotion : bone_anim.submotions) {
		float submotion_len = _add_submotion(anim, submotion);
		if (submotion_len > animation_length) {
			animation_length = submotion_len;
		}
	}
	for (node_submotion_t const& submotion : node_submotions) {
		float submotion_len = _add_submotion(anim, submotion);
		if (submotion_len > animation_length) {
			animation_length = submotion_len;
		}
	}
	anim->set_length(animation_length);
	return anim;
}
