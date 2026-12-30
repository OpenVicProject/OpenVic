#include "ModelSingleton.hpp"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/string_name.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "openvic-extension/core/Bind.hpp"
#include "openvic-extension/singletons/GameSingleton.hpp"

using namespace godot;
using namespace OpenVic;

void ModelSingleton::_bind_methods() {
	OV_BIND_METHOD(ModelSingleton::get_units);
	OV_BIND_METHOD(ModelSingleton::get_cultural_gun_model, { "culture" });
	OV_BIND_METHOD(ModelSingleton::get_cultural_helmet_model, { "culture" });
	OV_BIND_METHOD(ModelSingleton::get_flag_model, { "floating" });
	OV_BIND_METHOD(ModelSingleton::get_buildings);
	OV_BIND_METHOD(ModelSingleton::setup_flag_shader);
}

ModelSingleton* ModelSingleton::get_singleton() {
	return singleton;
}

ModelSingleton::ModelSingleton() : unit_model_provider(model_resolver), building_model_provider(model_resolver) {
	ERR_FAIL_COND(singleton != nullptr);
	singleton = this;
}

ModelSingleton::~ModelSingleton() {
	ERR_FAIL_COND(singleton != this);
	singleton = nullptr;
}

TypedArray<UnitInfo> ModelSingleton::get_units() {
	return unit_model_provider.get_units();
}

Ref<ActorModel> ModelSingleton::get_cultural_gun_model(String const& culture) {
	return model_resolver.get_cultural_gun_model(culture);
}

Ref<ActorModel> ModelSingleton::get_cultural_helmet_model(String const& culture) {
	return model_resolver.get_cultural_helmet_model(culture);
}

Ref<ActorModel> ModelSingleton::get_flag_model(bool floating) {
	return model_resolver.get_flag_model(floating);
}

TypedArray<BuildingInfo> ModelSingleton::get_buildings() {
	return building_model_provider.get_buildings();
}

ShaderTextureAtlas& ModelSingleton::get_shader_texture_atlas() {
	return shader_texture_atlas;
}

godot::Error ModelSingleton::setup_flag_shader() {
	godot::Error result = OK;
	GameSingleton const* game_singleton = GameSingleton::get_singleton();
	ERR_FAIL_NULL_V(game_singleton, FAILED);

	static const StringName Param_flag_dimensions = "flag_dims";
	static const StringName Param_flag_texture_sheet = "texture_flag_sheet_diffuse";
	ResourceLoader* loader = ResourceLoader::get_singleton();
	Ref<ShaderMaterial> flag_shader = loader->load("res://src/Model/flag_mat.tres");

	if (flag_shader.is_null()) {
		UtilityFunctions::push_error("Failed to load flag shader material: res://src/Model/flag_mat.tres");
		return ERR_CANT_OPEN;
	}
	if (game_singleton->get_flag_sheet_texture().is_null()) {
		UtilityFunctions::push_error("Flag sheet texture is not available when setting up the flag shader");
		return FAILED;
	}

	flag_shader->set_shader_parameter(Param_flag_dimensions, game_singleton->get_flag_dims());
	flag_shader->set_shader_parameter(Param_flag_texture_sheet, game_singleton->get_flag_sheet_texture());
	return result;
}
