extends Control

signal back_button_pressed

@export var _mod_list_box: VBoxContainer

var _selected_mods: Dictionary = {}
var _checkboxes: Dictionary = {}
var _mod_aliases: Dictionary = {}


func _ready() -> void:
	ModSettings.changed.connect(_on_mod_settings_changed)
	_resync_mod_selection()


func _resync_mod_selection() -> void:
	_selected_mods.clear()

	for mod_info: Dictionary in GameSingleton.get_mod_info():
		var identifier: String = mod_info["identifier"]
		if not _checkboxes.has(identifier):
			_add_mod_checkbox(identifier)

		var user_dir: String = mod_info["user_dir"]
		if user_dir != "" and user_dir != identifier and user_dir not in _mod_aliases:
			_mod_aliases[user_dir] = identifier

	for entry: String in ModSettings.get_load_list():
		if _checkboxes.has(entry):
			_select_mod(entry, true)
		elif _mod_aliases.has(entry):
			_select_mod(_mod_aliases[entry], true)

	_update_mod_selection()


func _add_mod_checkbox(identifier: String) -> void:
	var checkbox := CheckBox.new()
	checkbox.text = identifier
	checkbox.toggled.connect(_on_mod_checkbox_toggled.bind(identifier))
	_checkboxes[identifier] = checkbox
	_mod_list_box.add_child(checkbox)


func _select_mod(identifier: String, explicit: bool) -> void:
	_selected_mods[identifier] = explicit or _selected_mods.get(identifier, false)
	for dependency: String in GameSingleton.get_mod_dependency_list(identifier):
		_selected_mods[dependency] = _selected_mods.get(dependency, false)


func _on_mod_checkbox_toggled(is_pressed: bool, identifier: String) -> void:
	if is_pressed:
		_select_mod(identifier, true)
	else:
		_release_mod(identifier, {})
	_update_mod_selection()


func _release_mod(identifier: String, releasing: Dictionary) -> void:
	if releasing.has(identifier):
		return
	releasing[identifier] = true

	_selected_mods.erase(identifier)
	for dependent: String in _selected_mods.keys():
		if identifier in GameSingleton.get_mod_dependency_list(dependent):
			_release_mod(dependent, releasing)
	for dependency: String in GameSingleton.get_mod_dependency_list(identifier):
		if (not _selected_mods.get(dependency, false)
				and not _is_dependency_of_selected_mod(dependency)):
			_release_mod(dependency, releasing)


func _is_dependency_of_selected_mod(identifier: String) -> bool:
	for selected_mod: String in _selected_mods:
		if (_selected_mods[selected_mod]
				and selected_mod != identifier
				and identifier in GameSingleton.get_mod_dependency_list(selected_mod)):
			return true
	return false


func _update_mod_selection() -> void:
	for identifier: String in _checkboxes:
		var checkbox: CheckBox = _checkboxes[identifier]
		checkbox.disabled = _blocks_removal(identifier)
		checkbox.set_pressed_no_signal(_selected_mods.has(identifier))


func _blocks_removal(identifier: String) -> bool:
	var dependencies: PackedStringArray = GameSingleton.get_mod_dependency_list(identifier)

	for selected_mod: String in _selected_mods:
		if (selected_mod != identifier
				and identifier in GameSingleton.get_mod_dependency_list(selected_mod)
				and selected_mod not in dependencies):
			return true

	return false


func _on_mod_settings_changed(_key: StringName) -> void:
	_resync_mod_selection()


func _on_mod_menu_visibility_changed() -> void:
	if not visible:
		return

	for identifier: String in _checkboxes:
		var checkbox: CheckBox = _checkboxes[identifier]
		if not checkbox.disabled:
			checkbox.grab_focus.call_deferred()
			return


func _get_restart_arguments() -> PackedStringArray:
	var result: PackedStringArray = _filter_mod_arguments(OS.get_cmdline_args())

	var user_arguments: PackedStringArray = _filter_mod_arguments(OS.get_cmdline_user_args())
	if not user_arguments.is_empty():
		result.push_back("--")
		result.append_array(user_arguments)

	return result


func _filter_mod_arguments(arguments: PackedStringArray) -> PackedStringArray:
	var result: PackedStringArray = []
	var skip_value := false

	for argument: String in arguments:
		if skip_value and not argument.begins_with("-"):
			skip_value = false
			continue

		skip_value = false

		if argument.begins_with("-"):
			var key := argument.lstrip("-")
			var equals_index := key.find("=")
			if equals_index != -1:
				key = key.left(equals_index)

			if key == "mod" or key == "m":
				skip_value = equals_index == -1
				continue

		result.push_back(argument)

	return result


func _get_load_list() -> PackedStringArray:
	var load_list: PackedStringArray = []
	for identifier: String in _selected_mods:
		if _selected_mods[identifier]:
			load_list.push_back(identifier)

	return load_list


func _on_save_button_pressed() -> void:
	var load_list_setting: ModSettings.Setting = ModSettings.get_setting(ModSettings.MODS_LOAD_LIST)
	var previous_load_list: PackedStringArray = load_list_setting.value()
	load_list_setting.set_value(_get_load_list())

	var save_error: Error = ModSettings.save()
	if save_error != Error.OK:
		push_error("Failed to save mod selection: " + error_string(save_error))
		load_list_setting.set_value(previous_load_list)
		return

	OS.set_restart_on_exit(true, _get_restart_arguments())
	get_tree().root.propagate_notification(NOTIFICATION_WM_CLOSE_REQUEST)
	get_tree().quit()


func _on_back_button_pressed() -> void:
	back_button_pressed.emit()
