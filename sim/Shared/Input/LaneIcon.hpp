#pragma once
#include <string>
namespace gf {
// What presses one of Guitar Guy's lanes, for the icon on its receptor (Session 111). kind: 0 a key, 1 a mouse button, 2 a controller button (family: PadLayout 0 Xbox, 1 Nintendo, 2 PlayStation; button 0 to 7 is a face button, bumper or trigger with a glyph).
struct GuitarLaneIcon {std::string text;int kind{};int family{};int button{-1};};
}
