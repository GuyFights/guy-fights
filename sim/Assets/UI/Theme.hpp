#pragma once
#include <array>
#include <optional>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
// Built-in themes (Session 120). A theme colors the menus and buttons only and comes in a Light and a Dark variation;
// the inside of the Area and its outline stay the classic ones in every theme; the background is each theme's own (Session 132).
namespace gf {
struct Palette {std::string_view id,label;bool dark;std::uint32_t background,inside,outline,surface,panel,input,button,hover,text,border,divider,muted,accent,selected,selectedText;};
inline constexpr std::uint32_t AreaBlue=0x159bd0,AreaBlack=0x000000;
// Two rows per theme (Light, then Dark). An optional Guy pack may add one more (packPalette).
inline constexpr std::array<Palette,16> palettes{{
 {"classic-light","Classic Light",false,AreaBlue,AreaBlue,AreaBlack,0xf5fbff,0xeef7fc,0xffffff,0xffffff,0xe8e8e8,0x111111,0x222222,0xbfd1dc,0x405360,0x057899,0x057899,0xffffff},
 {"classic-dark","Classic Dark",true,AreaBlue,AreaBlue,AreaBlack,0x252525,0x333333,0x292929,0x3a3a3a,0x484848,0xf2f2f2,0xb3b3b3,0x666666,0xcccccc,0xd6d6d6,0x057899,0xffffff},
 {"night-light","Night Light",false,0x6f7fd8,AreaBlue,AreaBlack,0xeef0fb,0xe2e6f8,0xffffff,0xffffff,0xdde1f6,0x161a33,0x2b3260,0xb9c0e4,0x454d7a,0x4a55b5,0x3f4aa8,0xffffff},
 {"night-dark","Night Dark",true,0x1a2250,AreaBlue,AreaBlack,0x141a33,0x1d2547,0x161d3a,0x252f59,0x33407a,0xeef0ff,0x8b97d6,0x45528f,0xb4bce8,0xffd96b,0x5b4fd1,0xffffff},
 {"sunrise-light","Sunrise Light",false,0xff9a5c,AreaBlue,AreaBlack,0xfff4e8,0xffe9d6,0xffffff,0xffffff,0xffe2c8,0x2b1408,0x5a2a14,0xf0c3a0,0x7a4a33,0xc2491a,0xb0401a,0xffffff},
 {"sunrise-dark","Sunrise Dark",true,0x5a2438,AreaBlue,AreaBlack,0x2a1520,0x3a1d2a,0x301823,0x4a2434,0x66303f,0xfff1e6,0xf4a67a,0x804458,0xf0c0aa,0xffa04d,0xb0481a,0xffffff},
 {"candy-light","Candy Light",false,0xff7fc4,AreaBlue,AreaBlack,0xfff0f8,0xffe1f1,0xffffff,0xffffff,0xffd3ea,0x3a0f2a,0x6b1f52,0xf2b6da,0x7d3f66,0xc2227d,0xb51f75,0xffffff},
 {"candy-dark","Candy Dark",true,0x5a2166,AreaBlue,AreaBlack,0x2b1130,0x3b1842,0x321338,0x4a1f53,0x652a70,0xffeefa,0xff9bd6,0x7d3d88,0xe9bbe0,0x6ff0dc,0xc2227d,0xffffff},
 {"forest-light","Forest Light",false,0x5fb04a,AreaBlue,AreaBlack,0xf1f7ec,0xe4efda,0xffffff,0xffffff,0xd9e9cb,0x14240f,0x2c4a22,0xbcd5ab,0x45603b,0x397a2a,0x2f6b22,0xffffff},
 {"forest-dark","Forest Dark",true,0x1f4a2a,AreaBlue,AreaBlack,0x13200f,0x1c2e17,0x162512,0x253c1e,0x32502a,0xeef8e8,0x93c47d,0x48693b,0xb9d6aa,0xa8e063,0x3a7528,0xffffff},
 {"lava-light","Lava Light",false,0xe8573c,AreaBlue,AreaBlack,0xfff1ee,0xfce2dd,0xffffff,0xffffff,0xf8d5ce,0x2a0c08,0x571a12,0xeab5ac,0x6f3a32,0xc0291a,0xa82215,0xffffff},
 {"lava-dark","Lava Dark",true,0x4a1610,AreaBlue,AreaBlack,0x1c0b09,0x2b110d,0x200d0a,0x3a1712,0x52211a,0xfff0ec,0xf07a5c,0x703026,0xe3b0a4,0xff7a3d,0xb83a16,0xffffff},
 {"grape-light","Grape Light",false,0x9b6be0,AreaBlue,AreaBlack,0xf5f0fc,0xebe2f9,0xffffff,0xffffff,0xe0d3f6,0x1e0f33,0x3c2066,0xcab7ea,0x544075,0x6a35b8,0x5d2ca6,0xffffff},
 {"grape-dark","Grape Dark",true,0x3a2266,AreaBlue,AreaBlack,0x1a1029,0x25183a,0x1e132f,0x31204c,0x432c66,0xf4eeff,0xb79cf0,0x5a4285,0xcdbcec,0xc9a6ff,0x7443c4,0xffffff},
 {"cyber-light","Cyber Light",false,0x3fb8e0,AreaBlue,AreaBlack,0xe8f6fb,0xd6eef7,0xffffff,0xffffff,0xc9e8f4,0x0b1d2a,0x16405c,0x9ecbe0,0x33586d,0x007fb8,0x006690,0xffffff},
 {"cyber-dark","Cyber Dark",true,0x15324a,AreaBlue,AreaBlack,0x101923,0x162735,0x162735,0x263b4b,0x365266,0xf3f8fc,0x85a7bb,0x526c7d,0xbed0dd,0x70cdf7,0x126689,0xffffff}}};
inline constexpr std::size_t classicDark=1;
// The theme of an installed Guy pack, if it has one (set by the mod loader; its id and label point into packPaletteText).
inline std::optional<Palette> packPalette;inline std::array<std::string,2> packPaletteText;
// The palette of an id such as "night-dark". A theme name alone is its Light variation, and the ids used before Session 120 still work (custom theme files name them).
inline const Palette* findPalette(std::string_view id){
 constexpr std::pair<std::string_view,std::string_view> older[]={{"light","classic-light"},{"lighter","classic-light"},{"simple-dark","classic-dark"},{"darker","night-dark"},{"cyber","cyber-dark"}};
 for(const auto& [from,to]:older)if(id==from){id=to;break;}
 for(const auto& p:palettes)if(p.id==id)return &p;
 if(packPalette&&packPalette->id==id)return &*packPalette;
 const std::string light=std::string(id)+"-light";for(const auto& p:palettes)if(p.id==light)return &p;
 return nullptr;}
// mode: "light", "dark", or "system", which follows the device. An unknown theme is Classic.
inline const Palette& resolvePalette(std::string_view style,std::string_view mode,bool systemDark){
 const bool dark=mode=="dark"||(mode!="light"&&systemDark);const std::string wanted=std::string(style)+(dark?"-dark":"-light");
 for(const auto& p:palettes)if(p.id==wanted)return p;
 return palettes[dark?classicDark:0];}
}
