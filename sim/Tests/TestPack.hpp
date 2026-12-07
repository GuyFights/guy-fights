#pragma once
#include "Guys/PackSlots.hpp"
#include "Mods/Json.hpp"
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
// The tests' Guy pack: tests/reference/pack/mod.json (the numbers of the optional pack's three Guys, no names or art of its
// own) with the plain pictures of Tests/Fixtures/pack, so that the fights of slots 41-43 are checked without the pack itself.
namespace gf::test {
inline void loadPack(){
 static bool loaded=false;if(loaded)return;loaded=true;
 const auto dir=std::filesystem::path(GUY_SOURCE_DIR)/"Tests/Fixtures/pack";
 std::ifstream in(std::filesystem::path(GUY_SOURCE_DIR)/"../tests/reference/pack/mod.json",std::ios::binary);if(!in)throw std::runtime_error("the test pack is missing");const std::string text((std::istreambuf_iterator<char>(in)),{});
 const auto manifest=json::parse(text);const auto* guys=manifest.find("guys");if(!guys||!guys->isArray())throw std::runtime_error("the test pack has no Guys");
 for(const auto& g:guys->array)if(const auto problem=pack::fill(g,dir);!problem.empty())throw std::runtime_error("the test pack: "+problem);}
}
