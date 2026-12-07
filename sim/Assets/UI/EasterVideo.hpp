#pragma once
#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>
// A short video clip for the achievements easter egg (Session 084). Windows decodes it with Media Foundation, which is part of the system, so no codec
// ships with the game. Other platforms have no decoder yet: open() returns null there and the easter egg does nothing.
namespace gf::video {
// Where the picture goes in a window: centred, as large as fits without changing its shape, so it grows and shrinks with the window.
struct Placement {float x{},y{},w{},h{};};
inline Placement fit(int windowWidth,int windowHeight,int videoWidth,int videoHeight){
 if(windowWidth<=0||windowHeight<=0||videoWidth<=0||videoHeight<=0)return {};
 const float scale=std::min(float(windowWidth)/float(videoWidth),float(windowHeight)/float(videoHeight));
 const float w=float(videoWidth)*scale,h=float(videoHeight)*scale;return {(float(windowWidth)-w)/2,(float(windowHeight)-h)/2,w,h};}
class Clip {
 public:
  virtual ~Clip()=default;
  virtual int width()const=0;
  virtual int height()const=0;
  // Decodes up to `seconds` into the clip. bgra points at the newest frame (width*height*4 bytes, B G R X, top row first), or is null before the first frame.
  // Returns false once the clip has ended.
  virtual bool advance(double seconds,const std::uint8_t*& bgra)=0;
  // The whole sound track, interleaved signed 16-bit stereo at 44100 Hz (empty without sound).
  virtual const std::vector<std::int16_t>& audio()const=0;
  static std::unique_ptr<Clip> open(const std::filesystem::path& file,std::string* error=nullptr);
};
}
