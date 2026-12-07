// The pictures the chosen skins put in place of a Guy's own poses (Renderer::setSkin of the C++ game). Drawing only:
// the fight never sees them.
#pragma once
#include "Guys/Roster.hpp"
#include <map>
#include <string>
#include <vector>
namespace gfskins {
// Guy -> the skin's PNG files, in the order of the Guy's poses. A Guy without an entry wears its own pictures.
inline std::map<int,std::vector<std::string>>& table(){static std::map<int,std::vector<std::string>> t;return t;}
inline bool worn(gf::Guy guy){return table().count(int(guy))>0;}
// The picture of one pose: the skin's, or `own`. Extra files of a skin are ignored; missing ones keep the Guy's own.
inline const char* file(gf::Guy guy,std::size_t pose,const char* own){
 const auto it=table().find(int(guy));return it!=table().end()&&pose<it->second.size()?it->second[pose].c_str():own;}
}
