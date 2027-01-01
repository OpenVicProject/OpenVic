#include "XACParser.hpp"

#include "XACUtilities.hpp"
#include "godot_cpp/variant/utility_functions.hpp"
using namespace ::OpenVic;
using namespace ::godot;
static bool read_xac_header(Ref<FileAccess> const& file) {
	xac_header_t header = {};
	ERR_FAIL_COND_V(!read_struct(file, header), false);
	ERR_FAIL_COND_V_MSG(
		header.format_identifier != XAC_FORMAT_SPECIFIER,
		false,
		vformat("Invalid XAC format identifier: %x (should be %x)", header.format_identifier, XAC_FORMAT_SPECIFIER)
	);
	ERR_FAIL_COND_V_MSG(
		header.version_major != XAC_VERSION_MAJOR || header.version_minor != XAC_VERSION_MINOR,
		false,
		vformat(
			"Invalid XAC version: %d.%d (should be %d.%d)",
			header.version_major,
			header.version_minor,
			XAC_VERSION_MAJOR,
			XAC_VERSION_MINOR
		)
	);
	ERR_FAIL_COND_V_MSG(header.big_endian != 0, false, "Invalid XAC endianness: big endian (only little endian is supported)");
	return true;
}
static bool read_xac_metadata(Ref<FileAccess> const& file, xac_metadata_v2_t& metadata) {
	bool ret = read_struct(file, metadata.packed);
	ret &= read_string(file, metadata.source_app, false);
	ret &= read_string(file, metadata.original_file_name, false);
	ret &= read_string(file, metadata.export_date, false);
	ret &= read_string(file, metadata.actor_name, true);
	return ret;
}
static bool read_node_data(Ref<FileAccess> const& file, node_data_t& node_data) {
	bool ret = read_struct(file, node_data.packed);
	ret &= read_string(file, node_data.name);
	return ret;
}
static bool read_node_hierarchy(Ref<FileAccess> const& file, node_hierarchy_t& hierarchy) {
	bool ret = read_struct(file, hierarchy.packed);
	for (int32_t i = 0; i < hierarchy.packed.node_count; i++) {
		node_data_t node;
		if (!read_node_data(file, node)) {
			return false;
		}
		hierarchy.node_data.push_back(node);
	}
	return ret;
}
static bool read_material_totals(Ref<FileAccess> const& file, material_totals_t& totals) {
	return read_struct(file, totals);
}
static bool read_layer(Ref<FileAccess> const& file, material_layer_t& layer, int32_t version) {
	bool ret = true;
	if (version == 1) {
		int32_t legacy_layer_prefix[3] = {};
		ret &= read_struct(file, legacy_layer_prefix);
	}
	ret &= read_struct(file, layer.packed);
	ret &= read_string(file, layer.texture, false);
	return ret;
}
static bool read_material_definition(Ref<FileAccess> const& file, material_definition_t& def, int32_t version) {
	bool ret = read_struct(file, def.packed);
	ret &= read_string(file, def.name, false);
	for (uint32_t i = 0; i < def.packed.layers_count; i++) {
		material_layer_t layer;
		ret &= read_layer(file, layer, version);
		def.layers.push_back(layer);
	}
	return ret;
}
static bool read_vertices_attribute(Ref<FileAccess> const& file, vertices_attribute_t& attribute, int32_t vertices_count) {
	bool ret = read_struct(file, attribute.packed);
	const int64_t data_size = static_cast<int64_t>(vertices_count) * static_cast<int64_t>(attribute.packed.attribute_size);
	if (vertices_count < 0 || attribute.packed.attribute_size < 0 || data_size > static_cast<int64_t>(UINT32_MAX)) {
		UtilityFunctions::push_error(vformat(
			"Invalid XAC vertex attribute size: %d vertices with %d bytes each", vertices_count, attribute.packed.attribute_size
		));
		return false;
	}
	ret &= read_struct_array(file, attribute.data, static_cast<uint32_t>(data_size));
	return ret;
}
static bool read_submesh(Ref<FileAccess> const& file, submesh_t& submesh) {
	bool ret = read_struct(file, submesh.packed);
	ret &= read_struct_array(file, submesh.relative_indices, submesh.packed.indices_count);
	ret &= read_struct_array(file, submesh.bone_ids, submesh.packed.bones_count);
	return ret;
}
static bool read_mesh(Ref<FileAccess> const& file, mesh_t& mesh) {
	bool ret = read_struct(file, mesh.packed);
	for (int32_t i = 0; i < mesh.packed.attribute_layers_count; i++) {
		vertices_attribute_t attribute;
		if (!read_vertices_attribute(file, attribute, mesh.packed.vertices_count)) {
			return false;
		}
		mesh.vertices_attributes.push_back(attribute);
	}
	for (int32_t i = 0; i < mesh.packed.submeshes_count; i++) {
		submesh_t submesh;
		if (!read_submesh(file, submesh)) {
			return false;
		}
		mesh.submeshes.push_back(submesh);
	}
	return ret;
}
static bool read_skinning(
	Ref<FileAccess> const& file,
	skinning_t& skin,
	std::vector<mesh_t> const& meshes,
	int32_t version,
	int64_t& deferred_ranges_offset
) {
	bool ret = read_struct(file, skin.node_id);
	if (version != 2) {
		ret &= read_struct(file, skin.local_bones_count);
	}
	ret &= read_struct(file, skin.packed);
	ret &= read_struct_array(file, skin.influence_data, skin.packed.influences_count);
	deferred_ranges_offset = -1;
	bool found = false;
	for (mesh_t const& mesh : meshes) {
		if (mesh.packed.is_collision_mesh == skin.packed.is_for_collision && mesh.packed.node_id == skin.node_id) {
			ret &= read_struct_array(file, skin.influence_ranges, mesh.packed.influence_ranges_count);
			found = true;
			break;
		}
	}
	if (!found) {
		deferred_ranges_offset = file->get_position();
	}
	return ret;
}
static bool read_node_chunk(Ref<FileAccess> const& file, node_chunk_t& node) {
	bool ret = read_struct(file, node.packed);
	ret &= read_string(file, node.name);
	return ret;
}
bool XACParser::parse_model(Ref<FileAccess> const& file, xac_model_data_t& model) {
	if (!read_xac_header(file)) {
		return false;
	}
	struct pending_skin_range_read {
		int32_t skin_index;
		int64_t offset;
		int64_t chunk_end;
	};
	std::vector<pending_skin_range_read> pending_skin_ranges;
	bool fatal = false;
	while (file->get_position() < file->get_length()) {
		chunk_header_t header = {};
		const int64_t chunk_start = file->get_position();
		if (!read_chunk_header(file, header)) {
			UtilityFunctions::push_warning(
				vformat("Truncated XAC chunk header: file: %s at %x", file->get_path(), chunk_start)
			);
			fatal = true;
			break;
		}
		bool chunk_failed = false;
		bool skin_ranges_deferred = false;
		if (header.type == XAC_CHUNK_METADATA && header.version == 2) {
			chunk_failed = !read_xac_metadata(file, model.metadata);
		} else if (header.type == XAC_CHUNK_NODE_HIERARCHY && header.version == 1) {
			if (read_node_hierarchy(file, model.hierarchy)) {
				model.hierarchy_read = true;
			} else {
				chunk_failed = true;
			}
		} else if (header.type == XAC_CHUNK_NODE && header.version == 3) {
			node_chunk_t node;
			if (read_node_chunk(file, node)) {
				model.node_chunks.push_back(node);
			} else {
				chunk_failed = true;
			}
		} else if (header.type == XAC_CHUNK_MESH && header.version == 1) {
			mesh_t mesh;
			if (read_mesh(file, mesh)) {
				model.meshes.push_back(mesh);
			} else {
				chunk_failed = true;
			}
		} else if (header.type == XAC_CHUNK_SKINNING) {
			skinning_t skin;
			int64_t deferred_ranges_offset = -1;
			if (read_skinning(file, skin, model.meshes, header.version, deferred_ranges_offset)) {
				if (deferred_ranges_offset != -1) {
					const int64_t chunk_end = chunk_start + static_cast<int64_t>(sizeof(chunk_header_t)) + header.length;
					if (header.length < 0 || chunk_end > file->get_length() || chunk_end < deferred_ranges_offset) {
						chunk_failed = true;
					} else {
						pending_skin_ranges.push_back(
							{ static_cast<int32_t>(model.skinnings.size()), deferred_ranges_offset, chunk_end }
						);
						skin_ranges_deferred = true;
					}
				}
				model.skinnings.push_back(skin);
			} else {
				chunk_failed = true;
			}
		} else if (header.type == XAC_CHUNK_MATERIAL_DEFINITION) {
			material_definition_t mat;
			if (read_material_definition(file, mat, header.version)) {
				model.materials.push_back(mat);
			} else {
				chunk_failed = true;
			}
		} else if (header.type == XAC_CHUNK_MATERIAL_LAYER && header.version == 2) {
			material_layer_t layer;
			if (read_layer(file, layer, header.version)) {
				if (layer.packed.material_id >= 0 && static_cast<size_t>(layer.packed.material_id) < model.materials.size()) {
					model.materials[layer.packed.material_id].layers.push_back(layer);
				} else {
					UtilityFunctions::push_error(vformat("No material of id %d to attach layer to", layer.packed.material_id));
				}
			} else {
				chunk_failed = true;
			}
		} else if (header.type == XAC_CHUNK_MATERIAL_TOTALS && header.version == 1) {
			chunk_failed = !read_material_totals(file, model.material_totals);
		} else if (header.type == XAC_CHUNK_JUNK || header.type == XAC_CHUNK_UNKNOWN) {
			if (header.length >= 0 && header.length + file->get_position() <= file->get_length()) {
				file->get_buffer(header.length);
			} else {
				fatal = true;
				break;
			}
		} else {
			UtilityFunctions::print(vformat(
				"Unsupported XAC chunk: type = %x, length = %x, version = %d at %x",
				header.type,
				header.length,
				header.version,
				file->get_position()
			));
			if (header.length >= 0 && header.length + file->get_position() <= file->get_length()) {
				file->get_buffer(header.length);
			} else {
				fatal = true;
				break;
			}
		}
		if (chunk_failed) {
			UtilityFunctions::push_warning(vformat(
				"Failed to read XAC chunk: file: %s, type = %x, version = %d at %x",
				file->get_path(),
				header.type,
				header.version,
				chunk_start
			));
			fatal = true;
			break;
		}
		if (skin_ranges_deferred) {
			// Chunk bounds were validated when the deferred range read was registered
			file->seek(chunk_start + static_cast<int64_t>(sizeof(chunk_header_t)) + header.length);
		}
	}
	if (fatal) {
		return false;
	}
	for (pending_skin_range_read const& pending : pending_skin_ranges) {
		skinning_t& skin = model.skinnings[pending.skin_index];
		bool found = false;
		for (mesh_t const& mesh : model.meshes) {
			if (mesh.packed.is_collision_mesh == skin.packed.is_for_collision && mesh.packed.node_id == skin.node_id) {
				file->seek(pending.offset);
				const int64_t ranges_count = mesh.packed.influence_ranges_count;
				const int64_t ranges_end = pending.offset + ranges_count * static_cast<int64_t>(sizeof(influence_range_t));
				if (ranges_count < 0 || ranges_end > pending.chunk_end) {
					UtilityFunctions::push_warning(
						vformat("Influence ranges for skinning chunk of node %d extend past the chunk end", skin.node_id)
					);
				} else if (!read_struct_array(file, skin.influence_ranges, static_cast<uint32_t>(ranges_count))) {
					UtilityFunctions::push_warning(
						vformat("Failed to read influence ranges for skinning chunk of node %d", skin.node_id)
					);
				}
				found = true;
				break;
			}
		}
		if (!found) {
			UtilityFunctions::push_warning(vformat("No mesh chunk found for skinning chunk of node %d", skin.node_id));
		}
	}
	return true;
}
