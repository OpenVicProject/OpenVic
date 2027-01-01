#pragma once
#include <cstdint>
#include <vector>

#include <godot_cpp/variant/quaternion.hpp>
#include <godot_cpp/variant/string.hpp>

#include "XACUtilities.hpp"
namespace OpenVic {
	// ' MSX' as a multi-character literal is implementation-defined; spell out the value instead
	static constexpr uint32_t XSM_FORMAT_SPECIFIER = 0x204D5358; // ' MSX'
	static constexpr uint8_t XSM_VERSION_MAJOR = 1, XSM_VERSION_MINOR = 0;
	static constexpr int32_t XSM_CHUNK_NODE_SUBMOTION = 0xC8;
	static constexpr int32_t XSM_CHUNK_METADATA = 0xC9;
	static constexpr int32_t XSM_CHUNK_BONE_ANIMATION = 0xCA;
#pragma pack(push)
#pragma pack(1)
	struct xsm_header_t {
		uint32_t format_identifier;
		uint8_t version_major;
		uint8_t version_minor;
		uint8_t big_endian;
		uint8_t pad;
	};
	struct xsm_metadata_v2_pack_extra_t {
		float unused;
		float max_acceptable_error;
	};
	struct xsm_metadata_pack_t {
		int32_t fps;
		uint8_t exporter_version_major;
		uint8_t exporter_version_minor;
		uint16_t pad;
	};
	struct position_key_t {
		vec3d_t position;
		float time;
	};
	struct rotation_key_v2_t {
		quat_v2_t rotation;
		float time;
	};
	struct rotation_key_v1_t {
		quat_v1_t rotation;
		float time;
	};
	struct scale_key_t {
		vec3d_t scale;
		float time;
	};
	struct submotion_rot_v2_pack_t {
		quat_v2_t pose_rotation;
		quat_v2_t bind_pose_rotation;
		quat_v2_t pose_scale_rotation;
		quat_v2_t bind_pose_scale_rotation;
	};
	struct submotion_rot_v1_pack_t {
		quat_v1_t pose_rotation;
		quat_v1_t bind_pose_rotation;
		quat_v1_t pose_scale_rotation;
		quat_v1_t bind_pose_scale_rotation;
	};
	struct skeletal_submotion_pack_t {
		vec3d_t pose_position;
		vec3d_t pose_scale;
		vec3d_t bind_pose_position;
		vec3d_t bind_pose_scale;
		int32_t position_key_count;
		int32_t rotation_key_count;
		int32_t scale_key_count;
		int32_t scale_rotation_key_count;
		float max_error;
	};
	struct node_submotion_pack_t {
		vec3d_t pose_position;
		vec3d_t pose_scale;
		vec3d_t bind_pose_position;
		vec3d_t bind_pose_scale;
		int32_t position_key_count;
		int32_t rotation_key_count;
		int32_t scale_key_count;
		int32_t scale_rotation_key_count;
	};
#pragma pack(pop)
	struct xsm_metadata_t {
		bool has_v2_data = false;
		xsm_metadata_v2_pack_extra_t v2_data = {};
		xsm_metadata_pack_t packed = {};
		godot::String source_app;
		godot::String original_file_name;
		godot::String export_date;
		godot::String motion_name;
	};
	struct rotation_key_t {
		godot::Quaternion rotation;
		float time;
	};
	struct skeletal_submotion_t {
		godot::Quaternion pose_rotation;
		godot::Quaternion bind_pose_rotation;
		godot::Quaternion pose_scale_rotation;
		godot::Quaternion bind_pose_scale_rotation;
		skeletal_submotion_pack_t packed = {};
		godot::String node_name;
		std::vector<position_key_t> position_keys;
		std::vector<rotation_key_t> rotation_keys;
		std::vector<scale_key_t> scale_keys;
		std::vector<rotation_key_t> scale_rotation_keys;
	};
	struct bone_animation_t {
		int32_t submotion_count = 0;
		std::vector<skeletal_submotion_t> submotions;
	};
	struct node_submotion_t {
		godot::Quaternion pose_rotation;
		godot::Quaternion bind_pose_rotation;
		godot::Quaternion pose_scale_rotation;
		godot::Quaternion bind_pose_scale_rotation;
		node_submotion_pack_t packed = {};
		godot::String node_name;
		std::vector<position_key_t> position_keys;
		std::vector<rotation_key_t> rotation_keys;
		std::vector<scale_key_t> scale_keys;
		std::vector<rotation_key_t> scale_rotation_keys;
	};
}
