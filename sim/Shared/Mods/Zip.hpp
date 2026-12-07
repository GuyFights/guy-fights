#pragma once
#include <cstdint>
#include <string>
#include <vector>
// ZIP reading (stored and deflate) and writing (stored) for .pak files and mod exports.
namespace gf::zip {
struct Entry {std::string path;std::string bytes;};
struct Limits {std::size_t archive{32u*1024*1024},entries{512},file{32u*1024*1024},total{96u*1024*1024};std::string only;};   // only: when set, extract just the files whose path ends with this text
// Throws std::runtime_error with a user-readable message. Paths are checked: no "..", no absolute or drive paths, no backslashes, no control characters.
std::vector<Entry> read(const std::string& bytes,const Limits& limits={});
std::string write(const std::vector<Entry>& entries);
std::uint32_t crc32(const std::string& data);
bool safePath(const std::string& path);
}
