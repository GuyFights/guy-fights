#include "Audio/Ffmpeg.hpp"
namespace gf::ffmpeg {
namespace {
std::string u8(const std::filesystem::path& p){const auto s=p.u8string();return std::string(reinterpret_cast<const char*>(s.data()),s.size());}
}
std::string locate(const std::filesystem::path& dataDir,const std::filesystem::path& gameDir,bool* found){
 std::error_code ec;if(found)*found=true;
 if(!dataDir.empty()&&std::filesystem::is_regular_file(exe(dataDir),ec))return u8(exe(dataDir));
 if(!gameDir.empty()&&std::filesystem::is_regular_file(exe(gameDir),ec))return u8(exe(gameDir));
 if(found)*found=false;return "ffmpeg";}
Result remove(const std::filesystem::path& dataDir){std::error_code ec;std::filesystem::remove_all(folder(dataDir),ec);return ec?Result{false,"Could not remove ffmpeg."}:Result{true,"ffmpeg was removed."};}
}
