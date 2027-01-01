class_name ModelManager
extends Node3D

const MODEL_SCALE: float = 1.0 / 256.0
const UNIT_SCALE_CALIBRATION: float = 0.75

@export var _map_view: MapView
@export var _buildings: Node3D
@export var _units: Node3D


func generate_units() -> void:
	ModelSingleton.setup_flag_shader()

	for unit: UnitInfo in ModelSingleton.get_units():
		_generate_unit(unit)


func _generate_unit(unit: UnitInfo) -> void:
	var model: Node3D = _generate_model(unit.model, unit.culture)
	if not model:
		return

	if unit.mount_model != null:
		# This must be a UnitModel so we can attach the rider to it
		var mount_model: Node3D = _generate_model(unit.mount_model, unit.culture, true)
		if mount_model:
			if mount_model.attach_model(unit.mount_attach_node, model) == OK:
				model = mount_model
			else:
				mount_model.free()

	var rotation: float = unit.rotation

	var flag_info: ActorModel = ModelSingleton.get_flag_model(unit.flag_floating)
	if flag_info:
		var flag_model: UnitModel = _generate_model(flag_info, "", true)
		if flag_model:
			flag_model.set_flag_index(unit.flag_index)
			flag_model.current_anim = UnitModel.Anim.IDLE
			flag_model.scale /= model.scale
			flag_model.rotate_y(-rotation)

			model.add_child(flag_model)

	model.scale *= MODEL_SCALE
	model.rotate_y(PI + rotation)
	model.set_position(_map_view._map_to_world_coords(unit.position) + Vector3(0, 0.1 * MODEL_SCALE, 0))

	if model is UnitModel:
		model.current_anim = UnitModel.Anim.IDLE
		model.ground_shadow_enabled = true

		model.primary_colour = unit.primary_colour
		model.secondary_colour = unit.secondary_colour
		model.tertiary_colour = unit.tertiary_colour

	model.scale *= UNIT_SCALE_CALIBRATION
	_units.add_child(model)


func generate_buildings() -> void:
	for building: BuildingInfo in ModelSingleton.get_buildings():
		_generate_building(building)


func _generate_building(building: BuildingInfo) -> void:
	var model: Node3D = _generate_model(building.model)
	if not model:
		return

	model.scale *= MODEL_SCALE
	model.rotate_y(PI + building.rotation)
	model.set_position(_map_view._map_to_world_coords(building.position) + Vector3(0, 0.1 * MODEL_SCALE, 0))

	_buildings.add_child(model)


func _generate_model(model_info: ActorModel, culture: String = "", is_unit: bool = false) -> Node3D:
	# model_info can be null if an actor's model could not be resolved (e.g. cyclic attachments)
	if model_info == null or model_info.file.is_empty():
		return null

	# Model
	is_unit = is_unit or (
		# Needed for animations
		model_info.idle_animation != null
		or model_info.move_animation != null
		or model_info.attack_animation != null
		# Currently needs UnitModel's attach_model helper function
		or not model_info.attachments.is_empty()
	)

	# ResourceLoader caches XACModel resources internally by path
	var xac_model: XACModel = ResourceLoader.load(model_info.file, "XACModel")
	if not xac_model:
		return null
	var model: Node3D = xac_model.generate_node(is_unit)
	if model.has_method("unit_init"):
		model.call("unit_init")
	model.scale *= model_info.scale

	if model is UnitModel:
		# Animations (loaded as Animation resources via the XSM resource format loader)
		if model_info.idle_animation != null:
			model.set_idle_anim(ResourceLoader.load(model_info.idle_animation.file, "Animation"))
			model.scroll_speed_idle = model_info.idle_animation.scroll_time

		if model_info.move_animation != null:
			model.set_move_anim(ResourceLoader.load(model_info.move_animation.file, "Animation"))
			model.scroll_speed_move = model_info.move_animation.scroll_time

		if model_info.attack_animation != null:
			model.set_attack_anim(ResourceLoader.load(model_info.attack_animation.file, "Animation"))
			model.scroll_speed_attack = model_info.attack_animation.scroll_time

		# Attachments
		for attachment: ActorAttachment in model_info.attachments:
			var attachment_model: Node3D = _generate_model(attachment.model, culture)
			if attachment_model and model.attach_model(
				attachment.node_name,
				attachment_model,
			) != OK:
				attachment_model.free()

		if culture:
			const gun_bone_name: String = "GunNode"
			if model.has_bone(gun_bone_name):
				var gun_model_info: ActorModel = ModelSingleton.get_cultural_gun_model(culture)
				if gun_model_info:
					var gun_model: Node3D = _generate_model(gun_model_info, culture)
					if gun_model and model.attach_model(gun_bone_name, gun_model) != OK:
						gun_model.free()

			const helmet_bone_name: String = "HelmetNode"
			if model.has_bone(helmet_bone_name):
				var helmet_model_info: ActorModel = ModelSingleton.get_cultural_helmet_model(culture)
				if helmet_model_info:
					var helmet_model: Node3D = _generate_model(helmet_model_info, culture)
					if helmet_model and model.attach_model(helmet_bone_name, helmet_model) != OK:
						helmet_model.free()

	return model
