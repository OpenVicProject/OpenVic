#pragma once
#include <vector>

#include <godot_cpp/classes/animation.hpp>
#include <godot_cpp/classes/file_access.hpp>

#include "XSMFormat.hpp"
namespace OpenVic {
	class XSMParser {
	private:
		static bool _read_xsm_header(godot::Ref<godot::FileAccess> const& file);
		static bool _read_xsm_metadata(godot::Ref<godot::FileAccess> const& file, xsm_metadata_t& metadata, int32_t version);
		static bool _read_rot_keys(
			godot::Ref<godot::FileAccess> const& file, std::vector<rotation_key_t>* keys_out, int32_t count, int32_t version
		);
		static bool _read_skeletal_submotion(
			godot::Ref<godot::FileAccess> const& file, skeletal_submotion_t& submotion, int32_t version
		);
		static bool _read_xsm_bone_animation(
			godot::Ref<godot::FileAccess> const& file, bone_animation_t& bone_animation, int32_t version
		);
		static bool _read_node_submotion(godot::Ref<godot::FileAccess> const& file, std::vector<node_submotion_t>* submotions);
		template<typename T>
		static float _add_submotion(godot::Ref<godot::Animation> anim, T const& submotion);

	public:
		static godot::Ref<godot::Animation> load_xsm_animation(godot::Ref<godot::FileAccess> const& file);
	};
}
