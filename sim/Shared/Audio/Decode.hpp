#pragma once
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
// Local audio decoding for the Music Player: OGG Vorbis, MP3, FLAC and WAV (public-domain decoders in ThirdParty/audio).
// Sources are read whole into memory and decoded on demand, so seeking is exact and paths may be any Unicode name.
namespace gf::audio {
struct Info {int sampleRate{},channels{};std::uint64_t frames{};double seconds()const{return sampleRate>0?double(frames)/sampleRate:0;}};
class Source {
 public:virtual ~Source()=default;virtual const Info& info()const=0;
 // Interleaved signed 16-bit frames; returns how many frames were produced (0 at the end).
 virtual std::size_t read(std::int16_t* out,std::size_t frames)=0;virtual bool seek(std::uint64_t frame)=0;
};
// Opens the file by its content (not only its extension). Returns null and sets `error` when it cannot be decoded.
std::unique_ptr<Source> open(const std::filesystem::path& file,std::string* error=nullptr);
std::unique_ptr<Source> openMemory(std::string bytes,std::string* error=nullptr);
struct Tags {std::string title,artist,album;};
// ID3v2.3/2.4 title, artist and album (TIT2, TPE1, TALB), as the web player reads them.
Tags readTags(const std::string& firstBytes);
}
