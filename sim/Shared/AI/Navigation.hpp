#pragma once
#include "Areas/Terrain.hpp"
#include <cstdint>
#include <memory>
#include <vector>
// What a Computer Guy learns about an Area before the fight: where a body of its size can stand, which cells hurt, slow or help, how wide the
// passages are, and how to get from here to there. Built from the zones alone (a layout is just walls and zones by then), deterministic, cached by key.
namespace gf::nav {
struct Box {double left,top,right,bottom;};
class Map {
 public:
  static constexpr double cellSize=24;
  int cols{},rows{};Bounds area{};std::uint64_t key{};
  std::vector<std::uint8_t> blocked,clearance,choke,help;   // help: 1 healing, 2 shield, 3 boost
  std::vector<float> harm,slow;                              // harm: damage per second; slow: cost multiplier of moving through
  std::vector<Box> walls,bodyWalls;                          // wall rectangles, and the same grown by half a body (where the body centre cannot go)
  Map(const std::vector<terrain::Zone>& zones,Bounds area,double halfWidth,double halfHeight);
  static std::uint64_t keyFor(const std::vector<terrain::Zone>& zones,Bounds area,double halfWidth,double halfHeight);
  int cellAt(Vec2 point)const;Vec2 center(int cell)const;bool walkable(int cell)const{return cell>=0&&cell<cols*rows&&!blocked[std::size_t(cell)];}
  int nearestWalkable(int cell)const;
  bool bodyClear(Vec2 from,Vec2 to)const;                    // the body centre can go straight there
  bool shotClear(Vec2 from,Vec2 to,double radius)const;     // a shot of this radius gets through
  struct Field {int from{-1};std::vector<float> cost;std::vector<int> parent;};
  // Cheapest routes from one cell to every other. `zones` 0 ignores zones, 1 avoids harm and slow zones, 2 also prefers helpful ones.
  Field search(int from,int zones)const;
  std::vector<Vec2> path(const Field&,int to)const;         // centres from the start to `to`
};
}
