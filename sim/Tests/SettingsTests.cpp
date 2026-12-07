#include <cmath>
#include "Settings/Settings.hpp"
#include "UI/TimerFormat.hpp"
#include "UI/Colorblind.hpp"
#include "UI/Theme.hpp"
#include <iostream>
#include <set>
#include <sstream>
#include <stdexcept>
// General Settings model against the 0.7.1 markup: structure, defaults, ranges and strict persistence.
using namespace gf::settings;
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 check(tabNames.size()==8&&tabs.size()==8&&tabNames[0]=="UI and Visual"&&tabNames[7]=="Advanced","eight Settings tabs (Session 077: the Music Player, Changelog and Achievements are no longer Settings tabs, they have their own buttons)");
 int controls=0;std::set<std::string_view> ids;for(const auto* tab:tabs)for(const auto& item:*tab)if(numeric(item.kind)||item.kind==Kind::Text){++controls;check(ids.insert(item.id).second,"unique control id "+std::string(item.id));check(!item.id.empty(),"control has an id");}
 check(controls==116,"116 controls (Session 120: Light or Dark beside the Theme; Session 113: two Challenge options; Session 111: Guitar Guy song timing; Session 110: Window icon outline; Session 106: Aim arrow and its opacity; Session 101: Audio output; Session 083: Ask before quitting): 103 plus Background Guys and Idle fights, the Guy list order that moved here from Guypedia, and the music-after-countdown switch (Session 076) ("+std::to_string(controls)+")");
 Store s;
 // 0.7.1 defaults.
 check(s.option("balanceModeInput")=="classic"&&s.option("gameLanguage")=="auto"&&s.option("themeStyleInput")=="classic"&&s.option("themeModeInput")=="system"&&s.option("cameraModeInput")=="dynamic"&&s.option("colorblindModeInput")=="off","default selections");
 check(s.get("areaOutlineThickness")==21&&s.get("dynamicZoomInput")==140&&s.get("winnerFocusDuration")==4&&s.flag("winnerFocusEnabled")&&s.flag("autosaveEnabledInput"),"default numbers and toggles");
 check(s.get("fpsInput")==60&&s.get("gameSizeInput")==100,"default FPS and game size");
 // Controls and their ranges.
 check(find("masterVolumeInput")&&find("masterVolumeInput")->kind==Kind::Range,"volume is a range");
 check(s.set("masterVolumeInput",30)&&s.get("masterVolumeInput")==30,"volume set");check(s.set("masterVolumeInput",1e6)&&s.get("masterVolumeInput")==find("masterVolumeInput")->high,"range clamps high");check(s.set("masterVolumeInput",-5)&&s.get("masterVolumeInput")==find("masterVolumeInput")->low,"range clamps low");
 check(!s.set("masterVolumeInput",std::nan("")),"NaN rejected");check(!s.set("unknown",1),"unknown id rejected");check(!s.set("themeStyleInput",99),"select index beyond the options rejected");check(!s.set("themeStyleInput",1.5),"fractional select rejected");check(!s.set("autoHideUiInput",2),"toggle must be 0 or 1");
 check(s.setOption("themeStyleInput","sunrise")&&s.option("themeStyleInput")=="sunrise"&&!s.setOption("themeStyleInput","neon"),"theme by name");
 check(s.setOption("gameLanguage","ja")&&s.option("gameLanguage")=="ja","language by name");
 check(s.set("backgroundColor",0xff8800)&&s.get("backgroundColor")==0xff8800&&!s.set("backgroundColor",0x1000000),"colors are 24-bit");
 check(s.setText("shortcut-start","KeyG")&&s.text("shortcut-start")=="KeyG"&&!s.setText("shortcut-start",std::string(100,'x'))&&!s.setText("themeStyleInput","x"),"text controls");
 // Only changes are stored; resetting a value restores the default.
 check(s.changed()>=5,"changed values tracked");s.reset("themeStyleInput");check(s.isDefault("themeStyleInput")&&s.option("themeStyleInput")=="classic","reset restores the default");s.set("fpsInput",60);check(s.isDefault("fpsInput"),"setting the default value stores nothing");
 // Strict round trip.
 {std::stringstream out;s.write(out);Store back;std::stringstream in(out.str());check(back.read(in)&&back.get("masterVolumeInput")==s.get("masterVolumeInput")&&back.option("gameLanguage")=="ja"&&back.get("backgroundColor")==0xff8800&&back.text("shortcut-start")=="KeyG","settings round trip");
  Store bad;bad.set("fpsInput",30);std::string broken=out.str();broken.replace(broken.find("ja")==std::string::npos?0:0,0,"");std::stringstream wrong("Settings1 1 nonsense 3 0");check(!bad.read(wrong)&&bad.get("fpsInput")==30,"an unknown id rejects the record and keeps the store");
  std::stringstream outOfRange("Settings1 1 themeInput 99 0");check(!bad.read(outOfRange),"out-of-range value rejects the record");std::stringstream wrongMarker("Settings2 0 0");check(!bad.read(wrongMarker),"wrong marker rejected");}
 // Timer text (0.7.1 formatTime).
 {gf::TimerAppearance a;check(gf::formatTimer(90,a)=="90","a minute and a half shows seconds only by default");check(gf::formatTimer(45.234,a)=="45.24","fractions below a minute round up to hundredths");check(gf::formatTimer(59.999,a)=="60.00","rounding carries into seconds");check(gf::formatTimer(0,a)=="00.00"&&gf::formatTimer(5,a)=="05.00","two-digit seconds");check(gf::formatTimer(-3,a)=="00.00"&&gf::formatTimer(std::nan(""),a)=="00.00","invalid times show zero");
  a.showMinutes=true;check(gf::formatTimer(125,a)=="2:05"&&gf::formatTimer(59,a)=="59.00","minutes at 60 s and above");a.alwaysMilliseconds=true;check(gf::formatTimer(125,a)=="2:05.00","always show fractions");a.millisecondsDot=false;check(gf::formatTimer(45.234,a)=="45:24","a colon separator");a={};a.showMilliseconds=false;check(gf::formatTimer(45.234,a)=="46","no fractions rounds up to whole seconds");}
 // Colorblind matrices (0.7.1 colorblindMatrix).
 {check(!gf::colorblindActive("off",100)&&!gf::colorblindActive("protanopia",0)&&gf::colorblindActive("tritanomaly",1),"filter activity");
  auto m=gf::colorblindMatrix("protanopia",100);check(m[0]==.65&&m[1]==.35&&m[5]==.45&&m[6]==.55&&m[10]==.8&&m[11]==-.8&&m[12]==1&&m[18]==1,"Protanopia at full strength");
  m=gf::colorblindMatrix("protanopia",50);check(std::abs(m[0]-(.5+.325))<1e-12&&std::abs(m[1]-.175)<1e-12,"strength blends with the identity");
  m=gf::colorblindMatrix("protanomaly",100);check(std::abs(m[0]-(.4+.65*.6))<1e-12,"Protanomaly is 60% of Protanopia");
  m=gf::colorblindMatrix("achromatopsia",100);check(std::abs(m[0]-.65)<1e-12&&std::abs(m[1]-.455)<1e-12&&std::abs(m[2]-.195)<1e-12&&std::abs(m[4]+.15)<1e-12,"Achromatopsia gray weights, contrast and bias");
  m=gf::colorblindMatrix("off",100);check(m[0]==1&&m[1]==0&&m[6]==1&&m[12]==1&&m[18]==1,"Off is the identity");}
 // Themes.
 // Session 120: the preferences of an earlier version, where one list held the themes, still load.
 {const struct {int old;const char* style;const char* mode;} saved[]={{0,"classic","system"},{1,"classic","light"},{2,"classic","light"},{3,"classic","dark"},{4,"night","dark"},{5,"cyber","dark"}};
  for(const auto& e:saved){Store old;std::stringstream in("Settings1 2 fpsInput 90 themeInput "+std::to_string(e.old)+" 0");check(old.read(in)&&old.option("themeStyleInput")==e.style&&old.option("themeModeInput")==e.mode&&old.get("fpsInput")==90,"old theme "+std::to_string(e.old)+" becomes "+e.style+" "+e.mode);}
  Store web;check(web.setLegacyTheme("darker")&&web.option("themeStyleInput")=="night"&&web.option("themeModeInput")=="dark"&&!web.setLegacyTheme("neon"),"a web save's theme name is translated");}
 {check(gf::palettes.size()==16,"eight themes in Light and Dark");const auto* themes=find("themeStyleInput");check(themes&&themes->options.size()==8,"eight themes are offered");
  for(const auto& option:themes->options){const auto& light=gf::resolvePalette(option.value,"light",true);const auto& dark=gf::resolvePalette(option.value,"dark",false);const std::string name(option.value);
   check(light.id==name+"-light"&&dark.id==name+"-dark"&&!light.dark&&dark.dark,name+" has a Light and a Dark variation");
   for(const auto* p:{&light,&dark}){check(p->inside==0x159bd0&&p->outline==0x000000&&(std::string_view(p->id).rfind("classic",0)!=0||p->background==0x159bd0),std::string(p->id)+" keeps the classic Area, and Classic the classic background");
    auto luminance=[](std::uint32_t c){auto part=[](double v){v/=255;return v<=.03928?v/12.92:std::pow((v+.055)/1.055,2.4);};return .2126*part(double(c>>16&255))+.7152*part(double(c>>8&255))+.0722*part(double(c&255));};
    auto contrast=[&](std::uint32_t a,std::uint32_t b){const double x=luminance(a),y=luminance(b);return (std::max(x,y)+.05)/(std::min(x,y)+.05);};
    check(contrast(p->text,p->button)>=4.5&&contrast(p->text,p->surface)>=4.5&&contrast(p->muted,p->surface)>=4.5&&contrast(p->selectedText,p->selected)>=4.5&&contrast(0xffffff,p->selected)>=4.5,std::string(p->id)+" text can be read");}}
  check(gf::resolvePalette("classic","system",false).id=="classic-light"&&gf::resolvePalette("candy","system",true).id=="candy-dark"&&gf::resolvePalette("nonsense","light",false).id=="classic-light","System follows the device, an unknown theme is Classic");
  check(gf::resolvePalette("classic","light",false).surface==0xf5fbff&&gf::resolvePalette("cyber","dark",false).accent==0x70cdf7,"palette colors");
  check(gf::findPalette("simple-dark")->id=="classic-dark"&&gf::findPalette("lighter")->id=="classic-light"&&gf::findPalette("night")->id=="night-light"&&!gf::findPalette("neon")&&!gf::findPalette("pack-theme"),"custom theme files may name old and new themes");
  gf::packPaletteText={"pack-theme","Pack"};gf::Palette own=gf::palettes[0];own.id=gf::packPaletteText[0];own.label=gf::packPaletteText[1];gf::packPalette=own;check(gf::findPalette("pack-theme")==&*gf::packPalette,"a Guy pack's theme can be named once the pack is in");gf::packPalette.reset();} std::cout<<checks<<" settings checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
