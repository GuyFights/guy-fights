#include "Audio/Decode.hpp"
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <vector>
// OGG, MP3, FLAC and WAV decoding for the Music Player against generated fixtures.
using namespace gf::audio;
int main(){int checks=0;auto check=[&](bool ok,const std::string& message){++checks;if(!ok)throw std::runtime_error(message);};
 try{
 const std::filesystem::path dir=std::filesystem::path(GUY_SOURCE_DIR)/"Tests/Fixtures/audio";
 auto decodeAll=[&](Source& s){std::vector<std::int16_t> all;std::vector<std::int16_t> chunk(4096*std::size_t(s.info().channels));while(true){const auto n=s.read(chunk.data(),4096);if(!n)break;all.insert(all.end(),chunk.begin(),chunk.begin()+std::ptrdiff_t(n*std::size_t(s.info().channels)));}return all;};
 // WAV and FLAC carry the same 440 Hz tone.
 std::vector<std::int16_t> wavSamples,flacSamples;
 {std::string error;auto s=open(dir/"tone.wav",&error);check(s&&s->info().sampleRate==22050&&s->info().channels==1&&s->info().frames==11520,"WAV info");wavSamples=decodeAll(*s);check(wavSamples.size()==11520,"WAV decodes every frame");check(std::abs(wavSamples[100]-int(12000*std::sin(2*3.141592653589793*440*100/22050)))<=1,"WAV sample values");
  check(s->seek(5000)&&s->read(wavSamples.data(),1)==1&&wavSamples[0]==int(12000*std::sin(2*3.141592653589793*440*5000/22050)),"WAV seek is exact");}
 {auto s=open(dir/"tone.flac");check(s&&s->info().sampleRate==22050&&s->info().channels==1&&s->info().frames==11520,"FLAC info");flacSamples=decodeAll(*s);check(flacSamples.size()==11520,"FLAC decodes every frame");check(s->seek(5000),"FLAC seek");}
 {auto wav=open(dir/"tone.wav");const auto expected=decodeAll(*wav);int diff=0;for(std::size_t i=0;i<expected.size();++i)diff+=expected[i]!=flacSamples[i];check(diff==0,"FLAC is lossless: identical to the WAV");}
 {auto s=open(dir/"silence.mp3");check(s&&s->info().sampleRate==44100&&s->info().channels==2,"MP3 info");const auto all=decodeAll(*s);check(!all.empty()&&all.size()/2==s->info().frames||all.size()/2>=1152*10,"MP3 decodes frames");check(std::all_of(all.begin(),all.end(),[](std::int16_t v){return std::abs(v)<8;}),"the silent MP3 decodes to silence");check(s->seek(2000),"MP3 seek");}
 {auto s=open(dir/"tone.ogg");check(s&&s->info().sampleRate>=22050&&s->info().channels>=1&&s->info().frames>10000,"OGG info");std::vector<std::int16_t> buffer(8192*std::size_t(s->info().channels));const auto n=s->read(buffer.data(),8192);check(n==8192,"OGG reads a full block");check(s->seek(s->info().frames/2)&&s->read(buffer.data(),8192)==8192,"OGG seeks to the middle");bool loud=false;for(std::size_t i=0;i<8192*std::size_t(s->info().channels);++i)loud=loud||std::abs(buffer[i])>100;check(loud,"OGG has audible audio");}
 // Metadata.
 {std::ifstream in(dir/"tagged.mp3",std::ios::binary);std::string head((std::istreambuf_iterator<char>(in)),{});const auto tags=readTags(head);check(tags.title=="Fixture Song"&&tags.artist=="Test Artist"&&tags.album=="Test Album","ID3v2 title, artist and album");check(open(dir/"tagged.mp3")!=nullptr,"a tagged MP3 still decodes");check(readTags("not a tag").title.empty(),"no tag, no metadata");}
 // Bad input never crashes.
 {std::string error;check(!open(dir/"does-not-exist.ogg",&error)&&!error.empty(),"a missing file reports an error");check(!openMemory("this is not audio at all, just text",&error)&&!error.empty(),"text is not audio");check(!openMemory(std::string("OggS")+std::string(100,'\0'),&error),"a damaged OGG is rejected");check(!openMemory(std::string("fLaC")+std::string(100,'\x7f'),&error),"a damaged FLAC is rejected");check(!openMemory(std::string("RIFF\0\0\0\0WAVE",12)+std::string(100,'\0'),&error),"a damaged WAV is rejected");
  std::string truncated;{std::ifstream in(dir/"tone.ogg",std::ios::binary);truncated.assign((std::istreambuf_iterator<char>(in)),{});}truncated.resize(truncated.size()/3);auto cut=openMemory(truncated);if(cut){std::vector<std::int16_t> b(4096*std::size_t(cut->info().channels));cut->read(b.data(),4096);}check(true,"a truncated OGG does not crash");}
 std::cout<<checks<<" audio decode checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<"FAILED: "<<e.what()<<'\n';return 1;}}
