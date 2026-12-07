#include "Ffmpeg.hpp"
#include "Common.hpp"
#include <godot_cpp/classes/os.hpp>
using gfbridge::text;
using gfbridge::path;
namespace {
std::filesystem::path dataOf(const Ref<GuyProfile>& profile){return profile.is_null()||profile->folder.is_empty()?std::filesystem::path():path(profile->folder);}
}
void GuyFfmpeg::_bind_methods(){
 ClassDB::bind_method(D_METHOD("status","profile"),&GuyFfmpeg::status);ClassDB::bind_method(D_METHOD("remove","profile"),&GuyFfmpeg::remove);}
Dictionary GuyFfmpeg::status(const Ref<GuyProfile>& profile)const{
 Dictionary d;bool found=false;const auto data=dataOf(profile);const auto game=path(OS::get_singleton()->get_executable_path()).parent_path();
 const std::string tool=gf::ffmpeg::locate(data,game,&found);std::error_code ec;
 d["tool"]=text(tool);d["found"]=found;d["mine"]=!data.empty()&&std::filesystem::is_regular_file(gf::ffmpeg::exe(data),ec);return d;}
String GuyFfmpeg::remove(const Ref<GuyProfile>& profile){const auto data=dataOf(profile);return data.empty()?String():text(gf::ffmpeg::remove(data).message);}
