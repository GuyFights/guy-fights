#pragma once
#include "Mods/Json.hpp"
#include "Mods/Zip.hpp"
#include <string>
#include <vector>
// .pak Guys (ZIP archives with manifest.json) converted into declarative mod data (Decision D1).
// Nothing from a .pak is ever executed. Script modules are read as text, the known 0.7.1 Script API patterns are
// translated into declarative weapon data, and anything else is reported by name and left out.
namespace gf::mods {
struct Converted {
 std::string id,name;
 json::Value manifest;                 // the guy-fights-mod/2 document written to mod.json
 std::vector<zip::Entry> files;        // everything else, with paths relative to the mod folder
 std::vector<std::string> warnings;    // translation notes and what could not be converted
};
// Throws std::runtime_error with a message fit for the Mods dialog.
Converted convertPak(const std::string& bytes);
// The same for the files of one Guy already read from an archive; created paths start with `prefix`.
Converted convertEntries(std::vector<zip::Entry> files,const std::string& prefix);
// A mod ZIP made for the Mod Portal (mod.json with package.guys, themes, music, sidecars and changes). Never executes anything.
Converted convertModZip(const std::string& bytes);
// Reads either kind: a mod ZIP (root mod.json) or a single-Guy .pak (root manifest.json).
Converted convertArchive(const std::string& bytes);
// The reverse: a mod folder's data as a .pak that 0.7.1 can import (declarative only).
std::string exportPak(const json::Value& manifest,const std::vector<zip::Entry>& files);
std::string slug(const std::string& name);
// Mods are .zip files: a mod.json plus the Guys (folders with a manifest.json), themes, music and sidecars.
// A single-Guy .pak is wrapped into that shape. exportZip is the reverse of an installed mod's data; templateZip is a starting point.
std::string wrapPakAsModZip(const std::string& pakBytes,const json::Value* meta=nullptr);
std::string exportZip(const json::Value& manifest,const std::vector<zip::Entry>& files);
std::string templateZip();
// A starting point for a new Guy (a valid .pak with a sprite and a projectile) and the written guide for it.
std::string templatePak();
const char* manualText();
}
