#pragma once

#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include "openvic-extension/model/info/BuildingInfo.hpp"
#include "openvic-extension/model/info/BuildingModelProvider.hpp"
#include "openvic-extension/model/info/ModelResolver.hpp"
#include "openvic-extension/model/info/UnitInfo.hpp"
#include "openvic-extension/model/info/UnitModelProvider.hpp"
#include "openvic-extension/model/scene/ShaderTextureAtlas.hpp"

namespace OpenVic {
	class ModelSingleton : public godot::Object {
		GDCLASS(ModelSingleton, godot::Object)

		static inline ModelSingleton* singleton = nullptr;

		ModelResolver model_resolver;
		UnitModelProvider unit_model_provider;
		BuildingModelProvider building_model_provider;
		ShaderTextureAtlas shader_texture_atlas;

	protected:
		static void _bind_methods();

	public:
		static ModelSingleton* get_singleton();

		ModelSingleton();
		~ModelSingleton();

		godot::TypedArray<UnitInfo> get_units();
		godot::Ref<ActorModel> get_cultural_gun_model(godot::String const& culture);
		godot::Ref<ActorModel> get_cultural_helmet_model(godot::String const& culture);
		godot::Ref<ActorModel> get_flag_model(bool floating);
		godot::TypedArray<BuildingInfo> get_buildings();
		ShaderTextureAtlas& get_shader_texture_atlas();
		godot::Error setup_flag_shader();
	};
}
