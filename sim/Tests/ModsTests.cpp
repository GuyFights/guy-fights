#include "Mods/Pak.hpp"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
// JSON, ZIP and .pak conversion (Decision D1: JavaScript is never executed; known patterns become data).
using namespace gf;
namespace {
std::string file(const std::string& name){std::ifstream in(std::filesystem::path(GUY_SOURCE_DIR)/"Tests/Fixtures/pak"/name,std::ios::binary);return std::string((std::istreambuf_iterator<char>(in)),{});}
const std::string tinyPng="\x89PNG\r\n\x1a\n_______________";
std::string pakWith(const std::string& manifest,std::vector<zip::Entry> extra={}){extra.insert(extra.begin(),zip::Entry{"manifest.json",manifest});return zip::write(extra);}
}
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 auto rejects=[&](const std::string& bytes,const std::string& needle,const std::string& message){try{mods::convertPak(bytes);}catch(const std::exception& e){check(std::string(e.what()).find(needle)!=std::string::npos,message+" (got: "+e.what()+")");return;}check(false,message+" (accepted)");};
 try{
 // JSON
 {auto v=json::parse(R"({"a":[1,2.5,-3e2,true,null,"x\u00e9\ud83d\ude00"],"b":{"c":"d"}})");check(v.find("a")&&v.find("a")->array.size()==6&&v.find("a")->array[2].number==-300&&v.find("a")->array[5].string=="x\xC3\xA9\xF0\x9F\x98\x80","JSON values");
  check(json::parse(json::dump(v,2)).find("b")->find("c")->string=="d","JSON round trip");
  for(const char* bad:{"{","[1,]","{\"a\":1,}","01","\"\\x\"","{\"a\":1,\"a\":2}","nul","[1] 2","\"\\ud800\"","1e999"}){bool threw=false;try{json::parse(bad);}catch(const json::ParseError&){threw=true;}check(threw,std::string("JSON rejects ")+bad);}
  std::string deep(100,'[');deep+=std::string(100,']');bool threw=false;try{json::parse(deep);}catch(const json::ParseError&){threw=true;}check(threw,"JSON depth is limited");
  check(json::hasUnsafeKey(json::parse(R"({"a":{"__proto__":1}})"))&&json::hasUnsafeKey(json::parse(R"([{"constructor":1}])"))&&!json::hasUnsafeKey(json::parse(R"({"a":1})")),"unsafe keys are found at any depth");}
 // ZIP
 {std::vector<zip::Entry> in={{"a.txt","hello"},{"dir/b.bin",std::string(1000,'\0')}};const auto bytes=zip::write(in);const auto back=zip::read(bytes);check(back.size()==2&&back[0].bytes=="hello"&&back[1].bytes.size()==1000,"stored ZIP round trip");
  check(zip::crc32("123456789")==0xCBF43926u,"CRC-32");
  const auto real=zip::read(file("plain.pak"));check(real.size()==3,"deflate archive from Python is read");bool manifest=false;for(const auto& e:real)manifest=manifest||e.path=="manifest.json";check(manifest,"it holds the manifest");
  for(const char* path:{"../evil.txt","/abs.txt","a\\b.txt","C:/x.txt","a//b","./x"}){bool threw=false;try{zip::read(zip::write({{path,"x"}}));}catch(const std::runtime_error&){threw=true;}check(threw,std::string("unsafe path rejected: ")+path);}
  auto damaged=bytes;damaged[40]^=0x55;bool threw=false;try{zip::read(damaged);}catch(const std::runtime_error&){threw=true;}check(threw,"a damaged archive is rejected");
  threw=false;try{zip::read("not a zip file at all, just text");}catch(const std::runtime_error&){threw=true;}check(threw,"text is not a ZIP");
  zip::Limits small;small.file=10;threw=false;try{zip::read(bytes,small);}catch(const std::runtime_error&){threw=true;}check(threw,"file size limit");
  zip::Limits few;few.entries=1;threw=false;try{zip::read(bytes,few);}catch(const std::runtime_error&){threw=true;}check(threw,"entry count limit");
  threw=false;try{zip::read(bytes.substr(0,bytes.size()/2));}catch(const std::runtime_error&){threw=true;}check(threw,"a truncated archive is rejected");}
 // Conversion
 {const auto plain=mods::convertPak(file("plain.pak"));const auto& g=plain.manifest.find("guys")->array[0];check(plain.id=="plain-pal"&&g.find("hp")->number==1500&&g.find("damage")->number==25&&g.find("ability")->string=="alignment"&&g.find("movement")->string=="Drunk"&&g.find("sprites")->array.size()==2&&plain.warnings.empty(),"a plain .pak converts to data");
  check(plain.manifest.find("format")->string=="guy-fights-mod/2"&&plain.files.size()==2&&plain.files[0].path.rfind("Sprites/",0)==0,"sprites are kept under Sprites/");
  const auto shooter=mods::convertPak(file("shooter.pak"));const auto& s=shooter.manifest.find("guys")->array[0];const auto* w=s.find("weapon");check(s.find("ability")->string=="throw"&&w&&w->find("interval")->number==1.5&&w->find("speed")->number==520&&w->find("size")->number==30&&w->find("origin")->find("x")->number==.4&&shooter.warnings.empty(),"a known projectile script becomes a weapon");
  check(s.find("projectile")->string=="Projectiles/pebble.png","its projectile image is kept");for(const auto& f:shooter.files)check(f.path.find(".js")==std::string::npos,"no script is copied");
  const auto dasher=mods::convertPak(file("dasher.pak"));const auto& d=dasher.manifest.find("guys")->array[0];check(d.find("ability")->string=="alignment"&&dasher.warnings.size()==1&&dasher.warnings[0].find("dash")!=std::string::npos&&dasher.warnings[0].find("teleport")!=std::string::npos,"unsupported commands are reported by name and the Guy keeps its plain attack");
  const auto exported=mods::exportPak(plain.manifest,plain.files);const auto again=mods::convertPak(exported);check(again.name=="Plain Pal"&&again.manifest.find("guys")->array[0].find("hp")->number==1500,"an exported .pak imports again");
  const auto shot=mods::convertPak(mods::exportPak(shooter.manifest,shooter.files));check(shot.manifest.find("guys")->array[0].find("ability")->string=="throw","an exported throwing Guy imports again as a throwing Guy");}
 {const auto wrapped=mods::wrapPakAsModZip(file("plain.pak"));bool mod=false,guy=false;for(const auto& e:zip::read(wrapped)){mod=mod||e.path=="mod.json";guy=guy||e.path=="guys/plain-pal/manifest.json";}check(mod&&guy,"a .pak is wrapped into a mod .zip");const auto converted=mods::convertArchive(wrapped);check(converted.id=="plain-pal"&&converted.manifest.find("guys")->array[0].find("hp")->number==1500,"and the wrapped .zip converts to the same Guy");
  const auto fromTemplate=mods::convertArchive(mods::templateZip());check(fromTemplate.manifest.find("guys")->array[0].find("name")->string=="Template Guy","the template is a mod .zip");}
 {const auto tpl=mods::convertPak(mods::templatePak());const auto& g=tpl.manifest.find("guys")->array[0];check(tpl.name=="Template Guy"&&g.find("ability")->string=="throw"&&tpl.warnings.empty(),"the downloadable template is a valid .pak");check(std::string(mods::manualText()).find("No JavaScript is ever run")!=std::string::npos,"the manual explains the conversion");}
 // Rejections
 const auto manifest=[](const std::string& body){return std::string("{\"format\":\"guy-fights.guy\",\"version\":4,")+body+"}";};
 const zip::Entry sprite{"s.png",tinyPng};
 rejects(zip::write({{"other.json","{}"}}),"manifest.json is missing","no manifest");
 rejects(pakWith("{not json",{sprite}),"not valid JSON","bad JSON");
 rejects(pakWith("{\"format\":\"nope\",\"version\":4,\"name\":\"A\"}",{sprite}),"format guy-fights.guy","wrong format");
 rejects(pakWith("{\"format\":\"guy-fights.guy\",\"version\":9,\"name\":\"A\"}",{sprite}),"version 4","wrong version");
 rejects(pakWith(manifest("\"name\":\"\",\"sprite\":\"s.png\""),{sprite}),"1-80","empty name");
 rejects(pakWith(manifest("\"name\":\"None\",\"sprite\":\"s.png\""),{sprite}),"1-80","reserved name");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\",\"extensions\":{\"__proto__\":{}}"),{sprite}),"reserved key","unsafe key");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\",\"hp\":0"),{sprite}),"HP must be","hp range");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\",\"speed\":{\"min\":300,\"max\":100}"),{sprite}),"Minimum speed","speed order");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\",\"movement\":\"Flying\""),{sprite}),"Movement must","movement");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"missing.png\""),{sprite}),"Missing sprite","missing sprite");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\",\"behaviors\":{\"attack\":{\"kind\":\"builtin\",\"id\":\"teleport-everything\"}}"),{sprite}),"Unknown built-in","unknown built-in");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\",\"behaviors\":{\"attack\":{\"kind\":\"module\",\"module\":\"code/none.js\"}}"),{sprite}),"missing module","missing module");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.gif\""),{{"s.gif","GIF89a"}}),"None of the sprites","a GIF-only Guy cannot be drawn");
 rejects(pakWith(manifest("\"name\":\"A\",\"sprite\":\"s.png\""),{{"s.png","not a png"}}),"not a valid PNG","fake PNG");
 std::cout<<checks<<" mod checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
