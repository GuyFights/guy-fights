#pragma once
#include "Areas/Layout.hpp"
#include <filesystem>
#include <string>
#include <vector>
// The layout creator's model (no drawing here, so it is tested on its own) and the folder player-made layouts live in.
namespace gf::layout {
class Editor {
 Layout current_;std::vector<Layout> undo_,redo_;bool stroke_{},strokeSaved_{};Layout saved_;
 void remember();
 public:
 explicit Editor(Layout start);
 const Layout& layout()const{return current_;}
 // A drag paints many tiles: one undo step covers the whole stroke.
 void beginStroke();void endStroke();
 bool paintSolid(int x,int y,bool solid);
 bool paintZone(int x,int y,int value);          // value 0 erases; solid tiles refuse zones
 bool placeSpawn(int x,int y,int team,int slot);  // moves the marker with this team and slot, or adds it
 bool removeSpawnAt(int x,int y);
 bool placeHenchSpawn(int x,int y);                // the optional Henchman spawn markers (Session 089)
 bool removeHenchSpawnAt(int x,int y);
 bool resize(int width,int height);               // keeps what overlaps, drops spawns that fall outside
 void clearTiles();                                // every tile open, no zones; spawns stay
 void mirrorHorizontal();void mirrorVertical();   // copy the left half onto the right, or the top half onto the bottom
 void rename(const std::string&);void setWind(int degrees);
 bool undo();bool redo();bool canUndo()const{return !undo_.empty();}bool canRedo()const{return !redo_.empty();}
 bool dirty()const{return !(current_==saved_);}void markSaved(){saved_=current_;}
 std::vector<Issue> issues()const{return check(current_);}
 void setId(const std::string& id){current_.id=id;saved_.id=id;}
};
// Player-made layouts: one versioned JSON file each in their own folder, separate from the saves.
class Store {
 std::filesystem::path folder_;
 public:
 explicit Store(std::filesystem::path folder):folder_(std::move(folder)){}
 const std::filesystem::path& folder()const{return folder_;}
 static bool validId(const std::string&);
 // Every readable file. Layouts with problems are still returned (so they can be fixed) with their issues in `problems`.
 struct Entry {Layout layout;std::vector<Issue> issues;};
 std::vector<Entry> loadAll(std::vector<std::string>* skipped=nullptr)const;
 std::string freshId()const;
 bool save(Layout& layout,std::string* error=nullptr)const;   // gives the layout an id when it has none; drafts with problems can be saved
 bool remove(const std::string& id)const;
 std::optional<Layout> duplicate(const std::string& id,std::string* error=nullptr)const;
 static bool exportFile(const Layout&,const std::filesystem::path& to,std::string* error=nullptr);
 Loaded importFile(const std::filesystem::path& from,std::string* error=nullptr)const;   // reads and validates; does not save
};
}
