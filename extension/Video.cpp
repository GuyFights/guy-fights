#include "Video.hpp"
#include "Common.hpp"
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <cstring>
void GuyVideo::_bind_methods(){ClassDB::bind_method(D_METHOD("open","file"),&GuyVideo::open);ClassDB::bind_method(D_METHOD("advance","seconds"),&GuyVideo::advance);ClassDB::bind_method(D_METHOD("audio"),&GuyVideo::audio);}
bool GuyVideo::open(const String& file){shown=nullptr;try{std::string error;clip=gf::video::Clip::open(gfbridge::path(file),&error);}catch(const std::exception&){clip.reset();}return clip!=nullptr;}
Dictionary GuyVideo::advance(double seconds){
 Dictionary out;if(!clip){out["playing"]=false;return out;}
 const std::uint8_t* pixels=nullptr;const bool playing=clip->advance(seconds,pixels);out["playing"]=playing;
 if(pixels){const int w=clip->width(),h=clip->height();PackedByteArray data;data.resize(int64_t(w)*h*4);auto* to=data.ptrw();
  // B G R X to R G B A.
  for(std::size_t i=0,n=std::size_t(w)*std::size_t(h);i<n;++i){to[i*4]=pixels[i*4+2];to[i*4+1]=pixels[i*4+1];to[i*4+2]=pixels[i*4];to[i*4+3]=255;}
  out["frame"]=Image::create_from_data(w,h,false,Image::FORMAT_RGBA8,data);}
 return out;}
Ref<AudioStreamWAV> GuyVideo::audio()const{
 if(!clip||clip->audio().empty())return {};const auto& samples=clip->audio();PackedByteArray data;data.resize(int64_t(samples.size()*2));std::memcpy(data.ptrw(),samples.data(),samples.size()*2);
 Ref<AudioStreamWAV> wav;wav.instantiate();wav->set_format(AudioStreamWAV::FORMAT_16_BITS);wav->set_mix_rate(44100);wav->set_stereo(true);wav->set_data(data);return wav;}
