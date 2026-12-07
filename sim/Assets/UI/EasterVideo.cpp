#include "UI/EasterVideo.hpp"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>
#include <cstring>
#endif
namespace gf::video {
#ifdef _WIN32
namespace {
template<class T> void release(T*& p){if(p){p->Release();p=nullptr;}}
class MediaFoundationClip final:public Clip {
 public:
  ~MediaFoundationClip()override{release(reader_);if(started_)MFShutdown();}
  bool load(const std::filesystem::path& file,std::string* error){
   auto fail=[&](const char* why){if(error)*error=why;return false;};
   // Media Foundation is loaded only here (delay-loaded): Windows N editions lack it until the Media Feature Pack is installed,
   // and the rest of the game must still start there.
   if(!LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)||!LoadLibraryExW(L"mfreadwrite.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32))
    return fail("Media Foundation is not installed (on Windows N, install the Media Feature Pack).");
   CoInitializeEx(nullptr,COINIT_MULTITHREADED);   // SDL may already have set the apartment; that is fine
   if(FAILED(MFStartup(MF_VERSION)))return fail("Media Foundation could not start.");started_=true;
   IMFAttributes* attributes=nullptr;MFCreateAttributes(&attributes,1);if(attributes)attributes->SetUINT32(MF_SOURCE_READER_ENABLE_VIDEO_PROCESSING,TRUE);
   const HRESULT made=MFCreateSourceReaderFromURL(file.c_str(),attributes,&reader_);release(attributes);
   if(FAILED(made)||!reader_)return fail("The video could not be opened.");
   IMFMediaType* want=nullptr;MFCreateMediaType(&want);want->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Video);want->SetGUID(MF_MT_SUBTYPE,MFVideoFormat_RGB32);
   const HRESULT set=reader_->SetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,nullptr,want);release(want);if(FAILED(set))return fail("The video format is not supported.");
   IMFMediaType* got=nullptr;if(FAILED(reader_->GetCurrentMediaType(MF_SOURCE_READER_FIRST_VIDEO_STREAM,&got))||!got)return fail("The video has no picture.");
   UINT32 w=0,h=0;MFGetAttributeSize(got,MF_MT_FRAME_SIZE,&w,&h);UINT32 stride=0;const bool hasStride=SUCCEEDED(got->GetUINT32(MF_MT_DEFAULT_STRIDE,&stride));release(got);
   if(w==0||h==0||w>4096||h>4096)return fail("The video size is not supported.");w_=int(w);h_=int(h);bottomUp_=hasStride&&int(stride)<0;
   frame_.assign(std::size_t(w_)*std::size_t(h_)*4,0);pending_.assign(frame_.size(),0);
   // The sound track, decoded up front: it is short.
   IMFMediaType* sound=nullptr;MFCreateMediaType(&sound);sound->SetGUID(MF_MT_MAJOR_TYPE,MFMediaType_Audio);sound->SetGUID(MF_MT_SUBTYPE,MFAudioFormat_PCM);sound->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2);sound->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,44100);sound->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16);sound->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4);sound->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,44100*4);
   const bool hasSound=SUCCEEDED(reader_->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM,nullptr,sound));release(sound);
   if(hasSound){reader_->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM,TRUE);
    for(int guard=0;guard<100000;++guard){DWORD actual=0,flags=0;LONGLONG stamp=0;IMFSample* sample=nullptr;if(FAILED(reader_->ReadSample(MF_SOURCE_READER_FIRST_AUDIO_STREAM,0,&actual,&flags,&stamp,&sample)))break;
     if(sample){IMFMediaBuffer* buffer=nullptr;if(SUCCEEDED(sample->ConvertToContiguousBuffer(&buffer))&&buffer){BYTE* data=nullptr;DWORD length=0;if(SUCCEEDED(buffer->Lock(&data,nullptr,&length))){const auto* samples=reinterpret_cast<const std::int16_t*>(data);pcm_.insert(pcm_.end(),samples,samples+length/2);buffer->Unlock();}release(buffer);}release(sample);}
     if(flags&MF_SOURCE_READERF_ENDOFSTREAM)break;if(pcm_.size()>44100u*2u*120u)break;}   // at most two minutes
   }
   reader_->SetStreamSelection(MF_SOURCE_READER_FIRST_VIDEO_STREAM,TRUE);
   return true;}
  int width()const override{return w_;}
  int height()const override{return h_;}
  const std::vector<std::int16_t>& audio()const override{return pcm_;}
  bool advance(double seconds,const std::uint8_t*& bgra)override{
   for(int guard=0;guard<64;++guard){
    if(havePending_){if(pendingTime_>seconds)break;frame_.swap(pending_);haveFrame_=true;havePending_=false;continue;}
    if(ended_)break;
    DWORD actual=0,flags=0;LONGLONG stamp=0;IMFSample* sample=nullptr;
    if(FAILED(reader_->ReadSample(MF_SOURCE_READER_FIRST_VIDEO_STREAM,0,&actual,&flags,&stamp,&sample))){ended_=true;break;}
    if(flags&(MF_SOURCE_READERF_ENDOFSTREAM|MF_SOURCE_READERF_ERROR))ended_=true;
    if(sample){   // Session 084: copy row by row with the pitch the buffer really has (the rows are padded), so the picture is not sheared
     IMFMediaBuffer* buffer=nullptr;DWORD count=0;sample->GetBufferCount(&count);if(count==1)sample->GetBufferByIndex(0,&buffer);else sample->ConvertToContiguousBuffer(&buffer);
     if(buffer){const std::size_t row=std::size_t(w_)*4;bool copied=false;IMF2DBuffer* flat=nullptr;
      if(SUCCEEDED(buffer->QueryInterface(__uuidof(IMF2DBuffer),reinterpret_cast<void**>(&flat)))&&flat){BYTE* scan=nullptr;LONG pitch=0;if(SUCCEEDED(flat->Lock2D(&scan,&pitch))){for(int y=0;y<h_;++y)std::memcpy(pending_.data()+row*std::size_t(y),scan+std::ptrdiff_t(pitch)*y,row);flat->Unlock2D();copied=true;}release(flat);}
      if(!copied){BYTE* data=nullptr;DWORD length=0;if(SUCCEEDED(buffer->Lock(&data,nullptr,&length))){const std::size_t pitch=length>=row*std::size_t(h_)?std::size_t(length)/std::size_t(h_):row;const bool up=bottomUp_;
       if(length>=pitch*std::size_t(h_)){for(int y=0;y<h_;++y)std::memcpy(pending_.data()+row*std::size_t(y),data+pitch*std::size_t(up?h_-1-y:y),row);copied=true;}buffer->Unlock();}}
      if(copied){pendingTime_=double(stamp)/1e7;havePending_=true;}release(buffer);}
     release(sample);}}
   bgra=haveFrame_?frame_.data():nullptr;return !(ended_&&!havePending_);}
 private:
  IMFSourceReader* reader_{};bool started_{},bottomUp_{},ended_{},haveFrame_{},havePending_{};int w_{},h_{};double pendingTime_{};std::vector<std::uint8_t> frame_,pending_;std::vector<std::int16_t> pcm_;
};
}
std::unique_ptr<Clip> Clip::open(const std::filesystem::path& file,std::string* error){
 auto clip=std::make_unique<MediaFoundationClip>();if(!clip->load(file,error))return nullptr;return clip;}
#else
std::unique_ptr<Clip> Clip::open(const std::filesystem::path&,std::string* error){if(error)*error="Video playback is not available on this platform yet.";return nullptr;}
#endif
}
