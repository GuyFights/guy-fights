#include "Layouts.hpp"
#include <godot_cpp/variant/packed_color_array.hpp>
using gfbridge::text;
using gfbridge::path;
namespace {
std::optional<gf::layout::Store> storeOf(const Ref<GuyProfile>& profile){
 if(profile.is_null()||profile->folder.is_empty())return std::nullopt;return gf::layout::Store(path(profile->folder)/"layouts");}
// A built-in layout or one of the player's own.
std::optional<gf::layout::Layout> findLayout(const Ref<GuyProfile>& profile,const std::string& id){
 if(const auto* l=gf::layout::builtIn(id))return *l;
 if(const auto store=storeOf(profile))try{for(auto& e:store->loadAll())if(e.layout.id==id)return e.layout;}catch(const std::exception&){}
 return std::nullopt;}
Dictionary answer(bool ok,const std::string& message,const std::string& id=std::string()){Dictionary d;d["ok"]=ok;d["message"]=text(message);d["id"]=text(id);return d;}
}
void GuyCreator::_bind_methods(){
 ClassDB::bind_method(D_METHOD("open","profile","id","how"),&GuyCreator::open);ClassDB::bind_method(D_METHOD("info"),&GuyCreator::info);
 ClassDB::bind_method(D_METHOD("begin_stroke"),&GuyCreator::begin_stroke);ClassDB::bind_method(D_METHOD("end_stroke"),&GuyCreator::end_stroke);
 ClassDB::bind_method(D_METHOD("paint","x","y","tool","zone","team","slot"),&GuyCreator::paint);
 ClassDB::bind_method(D_METHOD("undo"),&GuyCreator::undo);ClassDB::bind_method(D_METHOD("redo"),&GuyCreator::redo);ClassDB::bind_method(D_METHOD("clear_tiles"),&GuyCreator::clear_tiles);ClassDB::bind_method(D_METHOD("mirror","horizontal"),&GuyCreator::mirror);
 ClassDB::bind_method(D_METHOD("resize","width","height"),&GuyCreator::resize);ClassDB::bind_method(D_METHOD("rename","name"),&GuyCreator::rename);ClassDB::bind_method(D_METHOD("turn_wind"),&GuyCreator::turn_wind);
 ClassDB::bind_method(D_METHOD("save"),&GuyCreator::save);ClassDB::bind_method(D_METHOD("duplicate"),&GuyCreator::duplicate);ClassDB::bind_method(D_METHOD("remove"),&GuyCreator::remove);ClassDB::bind_method(D_METHOD("export_to","file"),&GuyCreator::export_to);
 ClassDB::bind_static_method("GuyCreator",D_METHOD("import_file","profile","file"),&GuyCreator::import_file);
 ClassDB::bind_static_method("GuyCreator",D_METHOD("export_layout","profile","id","file"),&GuyCreator::export_layout);
 ClassDB::bind_static_method("GuyCreator",D_METHOD("duplicate_layout","profile","id"),&GuyCreator::duplicate_layout);
 ClassDB::bind_static_method("GuyCreator",D_METHOD("remove_layout","profile","id"),&GuyCreator::remove_layout);
}
// Frontend::openCreator and the ways into it (FightFlow.cpp, AreaSettings.cpp).
bool GuyCreator::open(const Ref<GuyProfile>& given,const String& id,int how){
 profile=given;editor.reset();if(profile.is_null())return false;
 gf::layout::Layout start(16,12);
 if(how==0){start.name="New layout";start.spawns={{1,3,0,0},{1,8,0,1},{14,3,1,0},{14,8,1,1}};}
 else{const auto found=findLayout(profile,text(id));if(!found||(how==1&&found->source!=gf::layout::Source::Player))return false;start=*found;
  if(how==2)start.name=gf::layout::sanitizeName(start.name+" copy");}
 if(how!=1)start.id.clear();start.classic=false;start.source=gf::layout::Source::Player;editor.emplace(start);return true;}
Dictionary GuyCreator::info()const{
 Dictionary d;if(!editor)return d;const auto& l=editor->layout();d=layoutDictionary(l,true,false);
 const auto found=editor->issues();PackedStringArray problems;for(const auto& i:found)problems.push_back(text(i.text));d["problems"]=problems;d["valid"]=gf::layout::valid(l);
 d["wind"]=l.windDegrees;d["dirty"]=editor->dirty();d["can_undo"]=editor->canUndo();d["can_redo"]=editor->canRedo();d["min_side"]=gf::layout::minSide;d["max_side"]=gf::layout::maxSide;
 PackedColorArray colors;for(int i=1;i<=gf::layout::zoneKinds;++i){const std::uint32_t c=gf::terrain::defaultColor(gf::layout::zoneType(i));colors.push_back(Color(float(c>>16&255)/255.f,float(c>>8&255)/255.f,float(c&255)/255.f));}d["zone_colors"]=colors;
 return d;}
void GuyCreator::begin_stroke(){if(editor)editor->beginStroke();}
void GuyCreator::end_stroke(){if(editor)editor->endStroke();}
void GuyCreator::paint(int x,int y,int tool,int zone,int team,int slot){
 if(!editor)return;auto& e=*editor;
 switch(tool){
  case 0:e.paintSolid(x,y,true);break;case 1:e.paintSolid(x,y,false);break;case 2:e.paintZone(x,y,zone);break;case 3:e.paintZone(x,y,0);break;
  case 4:e.placeSpawn(x,y,team,slot);break;case 5:e.removeSpawnAt(x,y);break;case 6:e.placeHenchSpawn(x,y);break;case 7:e.removeHenchSpawnAt(x,y);break;default:break;}}
void GuyCreator::undo(){if(editor)editor->undo();}
void GuyCreator::redo(){if(editor)editor->redo();}
void GuyCreator::clear_tiles(){if(editor)editor->clearTiles();}
void GuyCreator::mirror(bool horizontal){if(!editor)return;if(horizontal)editor->mirrorHorizontal();else editor->mirrorVertical();}
void GuyCreator::resize(int width,int height){if(editor)editor->resize(width,height);}
void GuyCreator::rename(const String& name){if(editor)editor->rename(text(name));}
void GuyCreator::turn_wind(){if(editor)editor->setWind(editor->layout().windDegrees+90);}
Dictionary GuyCreator::save(){
 const auto store=storeOf(profile);if(!editor||!store)return answer(false,"Could not save: unknown problem.");
 try{gf::layout::Layout current=editor->layout();std::string error;if(!store->save(current,&error))return answer(false,"Could not save: "+(error.empty()?std::string("unknown problem."):error));
  editor->setId(current.id);editor->markSaved();return answer(true,editor->issues().empty()?"Saved.":"Saved. It has problems to fix before it can be played.",current.id);}
 catch(const std::exception& e){return answer(false,std::string("Could not save: ")+e.what());}}
Dictionary GuyCreator::duplicate(){
 const auto store=storeOf(profile);if(!editor||!store)return answer(false,"Could not duplicate: unknown problem.");
 try{gf::layout::Layout copy=editor->layout();copy.id.clear();copy.name=gf::layout::sanitizeName(copy.name+" copy");std::string error;
  if(!store->save(copy,&error))return answer(false,"Could not duplicate: "+error);editor.emplace(copy);return answer(true,"Duplicated. You are editing the copy.",copy.id);}
 catch(const std::exception& e){return answer(false,std::string("Could not duplicate: ")+e.what());}}
bool GuyCreator::remove(){return editor&&remove_layout(profile,text(editor->layout().id));}
Dictionary GuyCreator::export_to(const String& file){
 if(!editor)return answer(false,"Nothing to export.");std::string error;
 if(!gf::layout::Store::exportFile(editor->layout(),path(file),&error))return answer(false,"Could not export: "+error);return answer(true,"Layout exported.");}
// Frontend::importLayoutFile (FightFlow.cpp).
Dictionary GuyCreator::import_file(const Ref<GuyProfile>& profile,const String& file){
 const auto store=storeOf(profile);if(!store)return answer(false,"Could not import: no profile.");
 try{std::string error;auto loaded=store->importFile(path(file),&error);
  if(!loaded.layout)return answer(false,"Could not import: "+(error.empty()?std::string("the file is not a layout."):error));
  auto layout=*loaded.layout;if(layout.name.empty())layout.name="Imported layout";
  if(!store->save(layout,&error))return answer(false,"Could not import: "+error);
  return answer(true,loaded.issues.empty()?"Imported \""+layout.name+"\".":"Imported \""+layout.name+"\". It has problems to fix before it can be played.",layout.id);}
 catch(const std::exception& e){return answer(false,std::string("Could not import: ")+e.what());}}
Dictionary GuyCreator::export_layout(const Ref<GuyProfile>& profile,const String& id,const String& file){
 const auto found=findLayout(profile,text(id));if(!found)return answer(false,"Nothing to export.");std::string error;
 if(!gf::layout::Store::exportFile(*found,path(file),&error))return answer(false,"Could not export: "+error);return answer(true,"Layout exported.");}
Dictionary GuyCreator::duplicate_layout(const Ref<GuyProfile>& profile,const String& id){
 const auto store=storeOf(profile);if(!store)return answer(false,"Could not duplicate: no profile.");
 try{std::string error;const auto copy=store->duplicate(text(id),&error);if(!copy)return answer(false,"Could not duplicate: "+error);return answer(true,"Layout duplicated.",copy->id);}
 catch(const std::exception& e){return answer(false,std::string("Could not duplicate: ")+e.what());}}
bool GuyCreator::remove_layout(const Ref<GuyProfile>& profile,const String& id){const auto store=storeOf(profile);return store&&store->remove(text(id));}
