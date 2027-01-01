#pragma once
#include <cstdint>

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/quaternion.hpp>
namespace OpenVic {
	enum class MAP_TYPE {
		DIFFUSE = 2,
		SPECULAR,
		SHADOW,
		NORMAL
	};
#pragma pack(push)
#pragma pack(1)
	struct chunk_header_t {
		int32_t type;
		int32_t length;
		int32_t version;
	};
	struct vec2d_t {
		float x;
		float y;
	};
	struct vec3d_t {
		float x;
		float y;
		float z;
	};
	struct vec4d_t {
		float x;
		float y;
		float z;
		float w;
	};
	struct quat_v1_t {
		float x;
		float y;
		float z;
		float w;
	};
	struct quat_v2_t {
		int16_t x;
		int16_t y;
		int16_t z;
		int16_t w;
	};
	struct matrix44_t {
		vec4d_t col1;
		vec4d_t col2;
		vec4d_t col3;
		vec4d_t col4;
	};
#pragma pack(pop)
	static bool read_string(godot::Ref<godot::FileAccess> const& file, godot::String& str, bool replace_chars = true) {
		if (file->get_length() - file->get_position() < sizeof(uint32_t)) {
			return false;
		}
		uint32_t length = file->get_32();
		if (file->get_length() - file->get_position() < length) {
			return false;
		}
		str = file->get_buffer(length).get_string_from_ascii();
		if (replace_chars) {
			str = str.replace(":", "_");
			str = str.replace("\\", "_");
			str = str.replace("/", "_");
		}
		return true;
	}
	template<typename T>
	static bool read_struct(godot::Ref<godot::FileAccess> const& file, T& t) {
		if (file->get_length() - file->get_position() < sizeof(T)) {
			return false;
		}
		bool res = file->get_buffer(reinterpret_cast<uint8_t*>(&t), sizeof(t)) == sizeof(t);
		return res;
	}
	template<typename T>
	static bool read_struct_array(godot::Ref<godot::FileAccess> const& file, std::vector<T>& t, int64_t size) {
		if (size < 0 || static_cast<uint64_t>(size) > UINT64_MAX / sizeof(T)) {
			return false;
		}
		const uint64_t byte_count = static_cast<uint64_t>(size) * sizeof(T);
		const int64_t remaining = file->get_length() - file->get_position();
		if (remaining < 0 || static_cast<uint64_t>(remaining) < byte_count) {
			return false;
		}
		t.resize(static_cast<size_t>(size));
		const int64_t read_count = file->get_buffer(reinterpret_cast<uint8_t*>(t.data()), static_cast<int64_t>(byte_count));
		return read_count == static_cast<int64_t>(byte_count);
	}
	static bool read_chunk_header(godot::Ref<godot::FileAccess> const& file, chunk_header_t& header) {
		bool res = read_struct(file, header);
		return res;
	}
	static godot::Vector2 vec2d_to_godot(vec2d_t const& vec2_in) {
		godot::Vector2 vec2_out = { vec2_in.x, vec2_in.y };
		return vec2_out;
	}
	static godot::Vector3 vec3d_to_godot(vec3d_t const& vec3_in, bool is_position = false) {
		godot::Vector3 vec3_out = { vec3_in.x, vec3_in.y, vec3_in.z };
		if (is_position) {
			vec3_out.x *= -1;
		}
		return vec3_out;
	}
	static godot::Quaternion quat_v1_to_godot(quat_v1_t const& quat_in) {
		return godot::Quaternion(quat_in.x, -quat_in.y, -quat_in.z, quat_in.w);
	}
	static godot::Quaternion quat_v2_to_godot(quat_v2_t const& quat_in) {
		static const float scale = 32767;
		return godot::Quaternion(
			static_cast<float>(quat_in.x) / scale,
			static_cast<float>(-quat_in.y) / scale,
			static_cast<float>(-quat_in.z) / scale,
			static_cast<float>(quat_in.w) / scale
		);
	}
}
