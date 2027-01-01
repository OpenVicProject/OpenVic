#pragma once

#include <cstdint>

#include <godot_cpp/classes/resource_format_loader.hpp>
#include <godot_cpp/classes/wrapped.hpp>

namespace OpenVic {
	class ResourceFormatLoaderXAC : public godot::ResourceFormatLoader {
		GDCLASS(ResourceFormatLoaderXAC, godot::ResourceFormatLoader)

	protected:
		inline static void _bind_methods() {}

	public:
		virtual godot::Variant _load(
			godot::String const& path, godot::String const& original_path, bool use_sub_threads, int32_t cache_mode
		) const override;
		virtual godot::PackedStringArray _get_recognized_extensions() const override;
		virtual bool _handles_type(godot::StringName const& type) const override;
		virtual godot::String _get_resource_type(godot::String const& path) const override;
	};
}
