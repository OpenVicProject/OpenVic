#pragma once
#include <cstdint>
#include <vector>

#include <godot_cpp/variant/string.hpp>

#include "XACUtilities.hpp"

namespace OpenVic {
	// ' CAX' as a multi-character literal is implementation-defined; spell out the value instead
	static constexpr uint32_t XAC_FORMAT_SPECIFIER = 0x20434158; // ' CAX'
	static constexpr uint8_t XAC_VERSION_MAJOR = 1, XAC_VERSION_MINOR = 0;
	static constexpr int32_t XAC_CHUNK_NODE = 0x0;
	static constexpr int32_t XAC_CHUNK_MESH = 0x1;
	static constexpr int32_t XAC_CHUNK_SKINNING = 0x2;
	static constexpr int32_t XAC_CHUNK_MATERIAL_DEFINITION = 0x3;
	static constexpr int32_t XAC_CHUNK_MATERIAL_LAYER = 0x4;
	static constexpr int32_t XAC_CHUNK_METADATA = 0x7;
	static constexpr int32_t XAC_CHUNK_JUNK = 0x8;
	static constexpr int32_t XAC_CHUNK_UNKNOWN = 0xA;
	static constexpr int32_t XAC_CHUNK_NODE_HIERARCHY = 0xB;
	static constexpr int32_t XAC_CHUNK_MATERIAL_TOTALS = 0xD;
#pragma pack(push)
#pragma pack(1)
	struct xac_header_t {
		uint32_t format_identifier;
		uint8_t version_major;
		uint8_t version_minor;
		uint8_t big_endian;
		uint8_t multiply_order;
	};
	struct xac_metadata_v2_pack_t {
		uint32_t reposition_mask;
		int32_t repositioning_node;
		uint8_t exporter_major_version;
		uint8_t exporter_minor_version;
		uint16_t pad;
		float retarget_root_offset;
	};
	struct node_hierarchy_pack_t {
		int32_t node_count;
		int32_t root_node_count;
	};
	struct node_data_pack_t {
		quat_v1_t rotation;
		quat_v1_t scale_rotation;
		vec3d_t position;
		vec3d_t scale;
		float unused[3];
		int32_t unknown[2];
		int32_t parent_node_id;
		int32_t child_nodes_count;
		int32_t include_in_bounds_calculation;
		matrix44_t transform;
		float importance_factor;
	};
	struct material_totals_t {
		int32_t total_materials_count;
		int32_t standard_materials_count;
		int32_t fx_materials_count;
	};
	struct material_definition_pack_t {
		vec4d_t ambient_color;
		vec4d_t diffuse_color;
		vec4d_t specular_color;
		vec4d_t emissive_color;
		float shine;
		float shine_strength;
		float opacity;
		float ior;
		uint8_t double_sided;
		uint8_t wireframe;
		uint8_t unused;
		uint8_t layers_count;
	};
	struct material_layer_pack_t {
		float amount;
		vec2d_t uv_offset;
		vec2d_t uv_tiling;
		float rotation_in_radians;
		int16_t material_id;
		uint8_t map_type;
		uint8_t unused;
	};
	struct mesh_pack_t {
		int32_t node_id;
		int32_t influence_ranges_count;
		int32_t vertices_count;
		int32_t indices_count;
		int32_t submeshes_count;
		int32_t attribute_layers_count;
		uint8_t is_collision_mesh;
		uint8_t pad[3];
	};
	struct ATTRIBUTE {
		enum Values : int32_t {
			POSITION,
			NORMAL,
			TANGENT,
			UV,
			COL_32,
			INFLUENCE_RANGE,
			COL_128
		};
	};
	struct vertices_attribute_pack_t {
		int32_t type;
		int32_t attribute_size;
		uint8_t keep_originals;
		uint8_t is_scale_factor;
		uint16_t pad;
	};
	struct submesh_pack_t {
		int32_t indices_count;
		int32_t vertices_count;
		int32_t material_id;
		int32_t bones_count;
	};
	struct skinning_pack_t {
		int32_t influences_count;
		uint8_t is_for_collision;
		uint8_t pad[3];
	};
	struct influence_data_t {
		float weight;
		int16_t bone_id;
		int16_t pad;
	};
	struct influence_range_t {
		int32_t first_influence_index;
		int32_t influences_count;
	};
	struct node_chunk_pack_t {
		quat_v1_t rotation;
		quat_v1_t scale_rotation;
		vec3d_t position;
		vec3d_t scale;
		vec3d_t unused;
		int32_t unknown;
		int32_t parent_node_id;
		float uncertain[17];
	};
#pragma pack(pop)
	struct xac_metadata_v2_t {
		xac_metadata_v2_pack_t packed = {};
		godot::String source_app;
		godot::String original_file_name;
		godot::String export_date;
		godot::String actor_name;
	};
	struct node_data_t {
		node_data_pack_t packed = {};
		godot::String name;
	};
	struct node_hierarchy_t {
		node_hierarchy_pack_t packed = {};
		std::vector<node_data_t> node_data;
	};
	struct material_layer_t {
		material_layer_pack_t packed = {};
		godot::String texture;
	};
	struct material_definition_t {
		material_definition_pack_t packed = {};
		godot::String name;
		std::vector<material_layer_t> layers;
	};
	struct vertices_attribute_t {
		vertices_attribute_pack_t packed = {};
		std::vector<uint8_t> data;
	};
	struct submesh_t {
		submesh_pack_t packed = {};
		std::vector<int32_t> relative_indices;
		std::vector<int32_t> bone_ids;
	};
	struct mesh_t {
		mesh_pack_t packed = {};
		std::vector<vertices_attribute_t> vertices_attributes;
		std::vector<submesh_t> submeshes;
	};
	struct skinning_t {
		int32_t node_id = 0;
		int32_t local_bones_count = -1;
		skinning_pack_t packed = {};
		std::vector<influence_data_t> influence_data;
		std::vector<influence_range_t> influence_ranges;
	};
	struct node_chunk_t {
		node_chunk_pack_t packed = {};
		godot::String name;
	};
	struct xac_model_data_t {
		xac_metadata_v2_t metadata = {};
		bool hierarchy_read = false;
		node_hierarchy_t hierarchy = {};
		std::vector<node_chunk_t> node_chunks;
		material_totals_t material_totals = {};
		std::vector<material_definition_t> materials;
		std::vector<mesh_t> meshes;
		std::vector<skinning_t> skinnings;
	};
}
