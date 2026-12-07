#pragma once
#include "Mods/Pak.hpp"
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>
// Installed mods: declarative data folders (Mods/<id>/mod.json plus images and sounds), never code.
// Built-in packs ship next to the game; imported .pak Guys are converted (Decision D1) into the user's mods folder.
namespace gf::mods {
struct InstalledMod {
 std::string id,name,problem;bool builtIn{},enabled{true},requiresSecret{},pack{};std::filesystem::path directory;json::Value manifest;
 std::vector<std::string> notes;std::vector<int> guys;   // roster indices registered for this mod
};
// One control from a mod's mod-settings.json (already validated when the mod was imported).
struct SettingControl {std::string id,label,help,type,textDefault;double min{},max{},step{1},numberDefault{};bool boolDefault{};std::size_t maxLength{100};std::vector<std::pair<std::string,std::string>> options;};
class ModStore {
 std::filesystem::path user_,state_,builtIn_,packs_;std::vector<InstalledMod> mods_;std::set<std::string> disabled_;std::map<std::string,std::vector<int>> registered_;bool secret_{};double roundDuration_{60};json::Value values_{json::Value::makeObject()};
 void saveState()const;
 void saveValues()const;
 public:
 ModStore(std::filesystem::path userFolder,std::filesystem::path builtInFolder);
 // Guy packs (Mods/<pack>/mod.json beside the game): their Guys fill the reserved slots 41-43 (Guys/PackSlots.hpp). Call before scan().
 void setPackFolder(std::filesystem::path folder){packs_=std::move(folder);}
 // Reads every folder that has a mod.json. Broken folders are listed with their problem and never registered.
 void scan();
 const std::vector<InstalledMod>& mods()const{return mods_;}
 const InstalledMod* find(const std::string& id)const;
 // The Guy pack whose Guys fill the reserved slots, or nullptr (its mod.json "pack" section holds its theme, music and secret).
 const InstalledMod* activePack()const;
 // Adds the Guys of every enabled mod to the roster (once per mod). Returns how many were added.
 int registerGuys();
 // Imports a mod .zip (a .pak is wrapped into one first and kept as a .zip). Returns the mod id; throws std::runtime_error with a message for the dialog.
 std::string install(const std::string& pakBytes);
 void setEnabled(const std::string& id,bool enabled);
 void uninstall(const std::string& id);
 std::string exportPak(const std::string& id)const;
 // The mod as a .zip: the ZIP it was installed from, or one rebuilt from its data.
 std::string exportZip(const std::string& id)const;
 // Packs that need the secret stay hidden and unregistered until it is found.
 void setSecretUnlocked(bool unlocked){secret_=unlocked;}bool secretUnlocked()const{return secret_;}
 // Hides or shows the roster entries of a mod after it is enabled, disabled or uninstalled.
 void applyAvailability();
 // The default round time set by enabled packs (changes.matchSettings.roundDuration); 60 seconds when none sets it.
 double roundDuration()const{return roundDuration_;}
 // Settings listed by a mod (mod-settings.json), their saved values, and changing one.
 std::vector<SettingControl> controls(const std::string& modId)const;
 json::Value settingValue(const std::string& modId,const SettingControl& control)const;
 void setSetting(const std::string& modId,const std::string& controlId,json::Value value);
 // Guy names that enabled packs list in categories.json order, in that order.
 std::vector<std::string> categoryOrder()const;
};
}
