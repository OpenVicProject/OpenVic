#include "XACMeshBuilder.hpp"

#include <span>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/surface_tool.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/plane.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

using namespace ::OpenVic;
using namespace ::godot;

namespace {
	template<typename T>
	struct byte_array_wrapper : std::span<const T> {
		byte_array_wrapper() = default;
		byte_array_wrapper(std::vector<uint8_t> const& source) :
			std::span<const T>(reinterpret_cast<T const* const>(source.data()), source.size() / sizeof(T)) {}
	};

	template<typename T>
	byte_array_wrapper<T> wrap_vertices_attribute(vertices_attribute_t const& attribute) {
		if (attribute.packed.attribute_size != static_cast<int32_t>(sizeof(T))) {
			UtilityFunctions::push_warning(vformat(
				"XAC vertex attribute of type %d has size %d, expected %d - skipping it",
				attribute.packed.type,
				attribute.packed.attribute_size,
				static_cast<int32_t>(sizeof(T))
			));
			return {};
		}
		return byte_array_wrapper<T>(attribute.data);
	}
}

bool XACMeshBuilder::mesh_is_skinned(mesh_t const& mesh, skinning_t const* skin) {
	if (skin == nullptr) {
		return false;
	}
	for (vertices_attribute_t const& attribute : mesh.vertices_attributes) {
		if (attribute.packed.type == ATTRIBUTE::INFLUENCE_RANGE) {
			return true;
		}
	}
	return false;
}

std::vector<xac_mesh_part> XACMeshBuilder::build_mesh(
	mesh_t const& mesh_chunk, skinning_t const* skin, std::vector<material_mapping> const& materials
) {
	std::vector<xac_mesh_part> meshes = {};
	byte_array_wrapper<vec3d_t> verts;
	byte_array_wrapper<vec3d_t> normals;
	byte_array_wrapper<vec4d_t> tangents;
	uint32_t uvs_read = 0;
	byte_array_wrapper<vec2d_t> uv1;
	byte_array_wrapper<vec2d_t> uv2;
	byte_array_wrapper<uint32_t> influence_range_indices;
	for (vertices_attribute_t const& attribute : mesh_chunk.vertices_attributes) {
		switch (attribute.packed.type) {
		case ATTRIBUTE::POSITION: verts = wrap_vertices_attribute<vec3d_t>(attribute); break;
		case ATTRIBUTE::NORMAL:   normals = wrap_vertices_attribute<vec3d_t>(attribute); break;
		case ATTRIBUTE::TANGENT:  tangents = wrap_vertices_attribute<vec4d_t>(attribute); break;
		case ATTRIBUTE::UV:       {
			byte_array_wrapper<vec2d_t> const uv = wrap_vertices_attribute<vec2d_t>(attribute);
			if (uvs_read == 0) {
				uv1 = uv;
			} else if (uvs_read == 1) {
				uv2 = uv;
			}
			uvs_read += 1;
			break;
		}
		case ATTRIBUTE::INFLUENCE_RANGE:
			if (skin == nullptr) {
				UtilityFunctions::push_warning("Mesh chunk has influence attribute but no corresponding skinning chunk");
				break;
			}
			influence_range_indices = wrap_vertices_attribute<uint32_t>(attribute);
			break;
		case ATTRIBUTE::COL_32:
		case ATTRIBUTE::COL_128:
		default:                 break;
		}
	}
	uint32_t vert_total = 0;
	Ref<SurfaceTool> st = Ref<SurfaceTool>();
	st.instantiate();
	for (submesh_t const& submesh : mesh_chunk.submeshes) {
		Ref<ArrayMesh> mesh = Ref<ArrayMesh>();
		mesh.instantiate();
		st->begin(Mesh::PRIMITIVE_TRIANGLES);
		bool submesh_valid = true;
		for (size_t j = 0; j < submesh.relative_indices.size(); j++) {
			int64_t rel_index = static_cast<int64_t>(submesh.relative_indices[j]) + vert_total;
			if (rel_index < 0 || static_cast<size_t>(rel_index) >= verts.size() ||
			    (!normals.empty() && static_cast<size_t>(rel_index) >= normals.size()) ||
			    (!tangents.empty() && static_cast<size_t>(rel_index) >= tangents.size()) ||
			    (!uv1.empty() && static_cast<size_t>(rel_index) >= uv1.size()) ||
			    (!uv2.empty() && static_cast<size_t>(rel_index) >= uv2.size())) {
				UtilityFunctions::push_error("XAC mesh vertex index out of bounds");
				submesh_valid = false;
				break;
			}
			if (!normals.empty()) {
				st->set_normal(vec3d_to_godot(normals[rel_index], true));
			}
			if (!tangents.empty()) {
				vec4d_t const& v4 = tangents[rel_index];
				st->set_tangent(Plane(-v4.x, v4.y, v4.z, v4.w));
			}
			if (!uv1.empty()) {
				st->set_uv(vec2d_to_godot(uv1[rel_index]));
			}
			if (!uv2.empty()) {
				st->set_uv2(vec2d_to_godot(uv2[rel_index]));
			}
			if (skin != nullptr && !influence_range_indices.empty()) {
				if (static_cast<size_t>(rel_index) >= influence_range_indices.size()) {
					UtilityFunctions::push_error("XAC mesh influence range index out of bounds");
					submesh_valid = false;
					break;
				}
				uint32_t const influence_range_index = influence_range_indices[rel_index];
				if (influence_range_index >= skin->influence_ranges.size()) {
					UtilityFunctions::push_error("XAC mesh influence range entry out of bounds");
					submesh_valid = false;
					break;
				}
				PackedInt32Array bone_ids = { 0, 0, 0, 0 };
				PackedFloat32Array weights = { 0, 0, 0, 0 };
				influence_range_t const& infl_range = skin->influence_ranges[influence_range_index];
				int32_t first = infl_range.first_influence_index;
				int32_t count = Math::min(infl_range.influences_count, 4);
				for (int32_t i = 0; i < count; i++) {
					if (first < 0 || static_cast<int64_t>(first) + i >= static_cast<int64_t>(skin->influence_data.size())) {
						UtilityFunctions::push_error("XAC mesh influence data index out of bounds");
						submesh_valid = false;
						break;
					}
					influence_data_t const& infl_data = skin->influence_data[first + i];
					bone_ids[i] = infl_data.bone_id;
					weights[i] = infl_data.weight;
				}
				if (!submesh_valid) {
					break;
				}
				st->set_bones(bone_ids);
				st->set_weights(weights);
			}
			st->add_vertex(vec3d_to_godot(verts[rel_index], true));
		}
		if (!submesh_valid) {
			st->clear();
			vert_total += submesh.packed.vertices_count;
			continue;
		}
		int32_t const material_id = submesh.packed.material_id;
		if (material_id < 0 || static_cast<size_t>(material_id) >= materials.size()) {
			UtilityFunctions::push_error(vformat("XAC submesh references invalid material id %d", material_id));
		}
		material_mapping const default_mapping = {};
		material_mapping const& mapping =
			(material_id >= 0 && static_cast<size_t>(material_id) < materials.size())
				? materials[material_id]
				: default_mapping;
		st->set_material(mapping.godot_material);
		mesh = st->commit(mesh);
		st->clear();
		vert_total += submesh.packed.vertices_count;
		xac_mesh_part part;
		part.mesh = mesh;
		part.diffuse_texture_index = mapping.diffuse_texture_index;
		part.specular_texture_index = mapping.specular_texture_index;
		part.scroll_index = mapping.scroll_index;
		meshes.push_back(part);
	}
	return meshes;
}
