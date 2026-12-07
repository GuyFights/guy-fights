#pragma once
#include "Mods/Json.hpp"
#include <fstream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>
// Interface translations from the 0.7.1 dictionaries: one file per language (Assets/Localization/<code>.json, made by Tools/ExtractTranslations.py).
// English text is the key. Text with no translation stays in English, as in the web game.
namespace gf::localization {
inline const std::vector<std::string> languageCodes={"en","es","fr","de","pl","it","pt","nl","uk","ru","tr","ja","zh","ar"};
class Translator {
 std::unordered_map<std::string,std::string> strings_;std::string language_,loadedCode_;bool loaded_{};
 public:
 // Loads one language: the folder of the language files and the language code. Returns false if the file is missing or damaged; the game then stays in English.
 bool load(const std::string& folder,const std::string& code){strings_.clear();loaded_=false;loadedCode_.clear();if(!known(code)||code=="en")return false;std::ifstream in(folder+code+".json",std::ios::binary);if(!in)return false;const std::string text((std::istreambuf_iterator<char>(in)),{});if(text.size()>8u*1024*1024)return false;
  try{const auto root=json::parse(text);const auto* table=root.find("strings");if(!table||!table->isObject())return false;for(const auto& [key,value]:table->object)if(value.isString())strings_[key]=value.string;}catch(const std::exception&){strings_.clear();return false;}
  loaded_=!strings_.empty();if(loaded_)loadedCode_=code;return loaded_;}
 bool loaded()const{return loaded_;}const std::string& loadedLanguage()const{return loadedCode_;}
 void setLanguage(std::string code){language_=code=="en"?std::string{}:std::move(code);}
 const std::string& language()const{return language_;}
 const std::string* find(const std::string& english)const{if(language_.empty()||!loaded_||loadedCode_!=language_)return nullptr;const auto it=strings_.find(english);return it==strings_.end()?nullptr:&it->second;}
 static bool known(const std::string& code){for(const auto& c:languageCodes)if(c==code)return true;return false;}
 std::size_t size()const{return strings_.size();}
};
}
