// Strings and paths between Godot and the simulation.
#pragma once
#include <godot_cpp/variant/string.hpp>
#include <filesystem>
#include <string>
namespace gfbridge {
inline std::string text(const godot::String& s){const godot::CharString c=s.utf8();return std::string(c.get_data(),std::size_t(c.length()));}
inline godot::String text(std::string_view s){return godot::String::utf8(s.data(),int(s.size()));}
inline godot::String text(const char* s){return godot::String::utf8(s);}
inline std::filesystem::path path(const godot::String& s){return std::filesystem::u8path(text(s));}
}
