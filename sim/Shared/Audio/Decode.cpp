#include "Audio/Decode.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>
#define DR_MP3_IMPLEMENTATION
#include "../../ThirdParty/audio/dr_mp3.h"
#define DR_FLAC_IMPLEMENTATION
#include "../../ThirdParty/audio/dr_flac.h"
#define DR_WAV_IMPLEMENTATION
#include "../../ThirdParty/audio/dr_wav.h"
#define STB_VORBIS_NO_PUSHDATA_API
#include "../../ThirdParty/audio/stb_vorbis.c"
namespace gf::audio {
namespace {
class VorbisSource final:public Source {
 std::string bytes_;stb_vorbis* v_{};Info info_;
 public:explicit VorbisSource(std::string bytes):bytes_(std::move(bytes)){int error=0;v_=stb_vorbis_open_memory(reinterpret_cast<const unsigned char*>(bytes_.data()),int(bytes_.size()),&error,nullptr);if(v_){const auto i=stb_vorbis_get_info(v_);info_={int(i.sample_rate),i.channels,stb_vorbis_stream_length_in_samples(v_)};}}
 // Session 119: from an open file, read piece by piece while it plays (a long track is never held in memory). The file is closed by stb_vorbis.
 explicit VorbisSource(std::FILE* file){int error=0;v_=stb_vorbis_open_file(file,1,&error,nullptr);if(v_){const auto i=stb_vorbis_get_info(v_);info_={int(i.sample_rate),i.channels,stb_vorbis_stream_length_in_samples(v_)};}}   // stb_vorbis closes the file itself, also when it fails
 ~VorbisSource()override{if(v_)stb_vorbis_close(v_);}bool ok()const{return v_&&info_.channels>0&&info_.sampleRate>0;}
 const Info& info()const override{return info_;}
 std::size_t read(std::int16_t* out,std::size_t frames)override{const int channels=info_.channels;std::size_t done=0;while(done<frames){const int n=stb_vorbis_get_samples_short_interleaved(v_,channels,out+done*std::size_t(channels),int((frames-done)*std::size_t(channels)));if(n<=0)break;done+=std::size_t(n);}return done;}
 bool seek(std::uint64_t frame)override{return stb_vorbis_seek(v_,static_cast<unsigned int>(frame))!=0;}};
class Mp3Source final:public Source {
 std::string bytes_;drmp3 mp3_{};bool open_{};Info info_;
 public:explicit Mp3Source(std::string bytes):bytes_(std::move(bytes)){open_=drmp3_init_memory(&mp3_,bytes_.data(),bytes_.size(),nullptr)!=0;if(open_)info_={int(mp3_.sampleRate),int(mp3_.channels),drmp3_get_pcm_frame_count(&mp3_)};}
 ~Mp3Source()override{if(open_)drmp3_uninit(&mp3_);}bool ok()const{return open_&&info_.channels>0&&info_.sampleRate>0&&info_.frames>0;}
 const Info& info()const override{return info_;}
 std::size_t read(std::int16_t* out,std::size_t frames)override{return std::size_t(drmp3_read_pcm_frames_s16(&mp3_,frames,out));}
 bool seek(std::uint64_t frame)override{return drmp3_seek_to_pcm_frame(&mp3_,frame)!=0;}};
class FlacSource final:public Source {
 std::string bytes_;drflac* f_{};Info info_;
 public:explicit FlacSource(std::string bytes):bytes_(std::move(bytes)){f_=drflac_open_memory(bytes_.data(),bytes_.size(),nullptr);if(f_)info_={int(f_->sampleRate),int(f_->channels),f_->totalPCMFrameCount};}
 ~FlacSource()override{if(f_)drflac_close(f_);}bool ok()const{return f_&&info_.channels>0&&info_.sampleRate>0&&info_.frames>0;}
 const Info& info()const override{return info_;}
 std::size_t read(std::int16_t* out,std::size_t frames)override{return std::size_t(drflac_read_pcm_frames_s16(f_,frames,out));}
 bool seek(std::uint64_t frame)override{return drflac_seek_to_pcm_frame(f_,frame)!=0;}};
class WavSource final:public Source {
 std::string bytes_;drwav wav_{};bool open_{};Info info_;
 public:explicit WavSource(std::string bytes):bytes_(std::move(bytes)){open_=drwav_init_memory(&wav_,bytes_.data(),bytes_.size(),nullptr)!=0;if(open_)info_={int(wav_.sampleRate),int(wav_.channels),wav_.totalPCMFrameCount};}
 ~WavSource()override{if(open_)drwav_uninit(&wav_);}bool ok()const{return open_&&info_.channels>0&&info_.sampleRate>0&&info_.frames>0;}
 const Info& info()const override{return info_;}
 std::size_t read(std::int16_t* out,std::size_t frames)override{return std::size_t(drwav_read_pcm_frames_s16(&wav_,frames,out));}
 bool seek(std::uint64_t frame)override{return drwav_seek_to_pcm_frame(&wav_,frame)!=0;}};
bool starts(const std::string& b,const char* magic,std::size_t at=0){const auto n=std::strlen(magic);return b.size()>=at+n&&std::memcmp(b.data()+at,magic,n)==0;}
template<class T> std::unique_ptr<Source> make(std::string bytes){auto s=std::make_unique<T>(std::move(bytes));return s->ok()?std::unique_ptr<Source>(std::move(s)):nullptr;}
}
std::unique_ptr<Source> openMemory(std::string bytes,std::string* error){
 auto fail=[&](const char* message)->std::unique_ptr<Source>{if(error)*error=message;return nullptr;};
 if(bytes.size()<16)return fail("Unsupported or damaged audio file.");
 std::unique_ptr<Source> source;
 if(starts(bytes,"OggS"))source=make<VorbisSource>(std::move(bytes));
 else if(starts(bytes,"fLaC"))source=make<FlacSource>(std::move(bytes));
 else if(starts(bytes,"RIFF")&&starts(bytes,"WAVE",8))source=make<WavSource>(std::move(bytes));
 else{const bool id3=starts(bytes,"ID3");const bool frame=(static_cast<unsigned char>(bytes[0])==0xFF&&(static_cast<unsigned char>(bytes[1])&0xE0)==0xE0);if(id3||frame)source=make<Mp3Source>(std::move(bytes));else return fail("Unsupported or damaged audio file.");}
 if(!source)return fail("This file has no supported audio.");return source;}
std::unique_ptr<Source> open(const std::filesystem::path& file,std::string* error){
 std::ifstream in(file,std::ios::binary);if(!in){if(error)*error="Could not open the file.";return nullptr;}
 std::error_code ec;const auto size=std::filesystem::file_size(file,ec);if(ec||size>500ull*1024*1024){if(error)*error="Track exceeds the 500 MB import limit.";return nullptr;}
 char head[4]{};in.read(head,4);
 if(in.gcount()==4&&std::memcmp(head,"OggS",4)==0){
#ifdef _WIN32
  std::FILE* stream=nullptr;if(_wfopen_s(&stream,file.c_str(),L"rb"))stream=nullptr;
#else
  std::FILE* stream=std::fopen(file.c_str(),"rb");
#endif
  if(stream){auto source=std::make_unique<VorbisSource>(stream);if(source->ok())return source;if(error)*error="This file has no supported audio.";return nullptr;}}
 in.clear();in.seekg(0);std::string bytes((std::istreambuf_iterator<char>(in)),{});return openMemory(std::move(bytes),error);}
Tags readTags(const std::string& b){
 Tags out;if(b.size()<10||!starts(b,"ID3")||(b[3]!=3&&b[3]!=4))return out;const bool v4=b[3]==4;std::size_t p=10;
 auto u=[&](std::size_t i){return static_cast<unsigned char>(b[i]);};
 while(p+10<b.size()){const std::string id=b.substr(p,4);if(!std::all_of(id.begin(),id.end(),[](char c){return (c>='A'&&c<='Z')||(c>='0'&&c<='9');}))break;
  const std::size_t size=v4?std::size_t((u(p+4)&127)*2097152u+(u(p+5)&127)*16384u+(u(p+6)&127)*128u+(u(p+7)&127)):std::size_t(u(p+4))*16777216u+u(p+5)*65536u+u(p+6)*256u+u(p+7);
  if(size<1||p+10+size>b.size())break;
  if(id=="TIT2"||id=="TPE1"||id=="TALB"){const int encoding=u(p+10);std::string text=b.substr(p+11,size-1);
   if(encoding==0){std::string utf8;for(unsigned char c:text){if(c<128)utf8+=char(c);else{utf8+=char(0xC0|(c>>6));utf8+=char(0x80|(c&63));}}text=utf8;}
   else if(encoding==1||encoding==2){std::string utf8;std::size_t i=0;bool little=encoding==1;if(text.size()>=2&&((u(p+11)==0xFF&&u(p+12)==0xFE)||(u(p+11)==0xFE&&u(p+12)==0xFF))){little=u(p+11)==0xFF;i=2;}
    for(;i+1<text.size();i+=2){const unsigned code=little?(unsigned char)text[i]|((unsigned char)text[i+1]<<8):((unsigned char)text[i]<<8)|(unsigned char)text[i+1];if(code==0)continue;if(code<128)utf8+=char(code);else if(code<2048){utf8+=char(0xC0|(code>>6));utf8+=char(0x80|(code&63));}else{utf8+=char(0xE0|(code>>12));utf8+=char(0x80|((code>>6)&63));utf8+=char(0x80|(code&63));}}text=utf8;}
   text.erase(std::remove(text.begin(),text.end(),'\0'),text.end());while(!text.empty()&&std::isspace(static_cast<unsigned char>(text.back())))text.pop_back();while(!text.empty()&&std::isspace(static_cast<unsigned char>(text.front())))text.erase(text.begin());if(text.size()>160)text.resize(160);
   (id=="TIT2"?out.title:id=="TPE1"?out.artist:out.album)=text;}
  p+=10+size;}
 return out;}
}
