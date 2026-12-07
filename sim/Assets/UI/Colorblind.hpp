#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <string_view>
// 0.7.1 COLORBLIND_PRESETS and colorblindMatrix(): a 4x5 color matrix (rows R, G, B, A; columns R, G, B, A, offset).
namespace gf {
struct ColorblindPreset {std::string_view id;bool gray;std::array<double,9> rgb;std::array<double,3> grayWeights;double contrast,amount;};
inline constexpr std::array<ColorblindPreset,10> colorblindPresets{{
 {"protanopia",false,{.65,.35,0,.45,.55,0,.8,-.8,1},{},1,1},{"protanomaly",false,{.65,.35,0,.45,.55,0,.8,-.8,1},{},1,.6},
 {"deuteranopia",false,{.5,.5,0,.4,.6,0,.9,-.9,1},{},1,1},{"deuteranomaly",false,{.5,.5,0,.4,.6,0,.9,-.9,1},{},1,.6},
 {"tritanopia",false,{1,.65,-.65,0,.8,.2,0,.25,.75},{},1,1},{"tritanomaly",false,{1,.65,-.65,0,.8,.2,0,.25,.75},{},1,.6},
 {"achromatopsia",true,{},{.5,.35,.15},1.3,1},{"achromatomaly",true,{},{.5,.35,.15},1.2,.7},
 {"blue-cone-monochromacy",true,{},{.25,.4,.35},1.3,1},{"other-monochromacy",true,{},{.5,.35,.15},1.2,1}}};
inline std::array<double,20> colorblindMatrix(std::string_view type,double strength){
 const ColorblindPreset* preset=nullptr;for(const auto& p:colorblindPresets)if(p.id==type)preset=&p;
 const double amount=preset?std::clamp(std::isfinite(strength)?strength:0.0,0.0,100.0)/100*preset->amount:0;const std::array<double,9> identity{1,0,0,0,1,0,0,0,1};std::array<double,9> rgb=identity;
 if(preset){if(preset->gray)for(int i=0;i<9;++i)rgb[std::size_t(i)]=preset->grayWeights[std::size_t(i%3)]*preset->contrast;else rgb=preset->rgb;}
 const double bias=preset&&preset->gray?(1-preset->contrast)/2:0;std::array<double,20> m{};
 for(int row=0;row<3;++row){for(int col=0;col<3;++col)m[std::size_t(row*5+col)]=identity[std::size_t(row*3+col)]*(1-amount)+rgb[std::size_t(row*3+col)]*amount;m[std::size_t(row*5+4)]=bias*amount;}
 m[18]=1;return m;}
inline bool colorblindActive(std::string_view type,double strength){for(const auto& p:colorblindPresets)if(p.id==type)return strength>0;return false;}
}
