#include "Audio/Ffmpeg.hpp"
#include <fstream>
#include <iostream>
#include <stdexcept>
// Which ffmpeg video import uses. The game never downloads it (1.0.0 has no online features).
using namespace gf;
namespace {int checks{};void check(bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);}}
int main(){try{
 const auto temp=std::filesystem::temp_directory_path()/"guy-ffmpeg-test";std::filesystem::remove_all(temp);std::filesystem::create_directories(temp);
 auto put=[](const std::filesystem::path& dir){std::filesystem::create_directories(ffmpeg::folder(dir));std::ofstream f(ffmpeg::exe(dir),std::ios::binary);f<<"x";};
 {bool found=true;check(ffmpeg::locate(temp/"data",temp/"game",&found)=="ffmpeg"&&!found,"without a copy the PATH name is used");}
 put(temp/"game");
 {bool found=false;const auto p=ffmpeg::locate(temp/"data",temp/"game",&found);check(found&&std::filesystem::u8path(p)==ffmpeg::exe(temp/"game"),"a copy beside the game is used");}
 put(temp/"data");
 {bool found=false;const auto p=ffmpeg::locate(temp/"data",temp/"game",&found);check(found&&std::filesystem::u8path(p)==ffmpeg::exe(temp/"data"),"a copy in the data folder comes first");}
 check(ffmpeg::remove(temp/"data").ok&&!std::filesystem::exists(ffmpeg::exe(temp/"data")),"Remove deletes the data folder's copy");
 {bool found=false;ffmpeg::locate(temp/"data",temp/"game",&found);check(found,"and the one beside the game is used again");}
 std::filesystem::remove_all(temp);
 std::cout<<checks<<" ffmpeg checks passed"<<std::endl;return 0;
}catch(const std::exception& e){std::cerr<<"After "<<checks<<" checks: "<<e.what()<<std::endl;return 1;}}
