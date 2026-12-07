#pragma once
#include <filesystem>
#include <string>
// Video import turns MP4 and WebM files into audio with ffmpeg. The game does not download it: it uses a copy the player put in
// ffmpeg/ beside the game or in the data folder (an older version could download one there), else the one on the PATH.
namespace gf::ffmpeg {
struct Result {bool ok{};std::string message;};
inline std::filesystem::path folder(const std::filesystem::path& dir){return dir/"ffmpeg";}
inline std::filesystem::path exe(const std::filesystem::path& dir){
#ifdef _WIN32
 return folder(dir)/"ffmpeg.exe";
#else
 return folder(dir)/"ffmpeg";
#endif
}
// Which ffmpeg to start: the copy in the data folder, else one beside the game, else the bare name (found on the PATH, if there).
std::string locate(const std::filesystem::path& dataDir,const std::filesystem::path& gameDir,bool* found=nullptr);
// Deletes the copy in the data folder.
Result remove(const std::filesystem::path& dataDir);
}
