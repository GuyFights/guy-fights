#pragma once
// The order the Guys first appeared in the series ("Series Release"), the default order of every Guy list (Guypedia, the Fight Guy select,
// the Simulation Guy lists). One table, one place to correct it.
//
// Evidence, and how sure each position is:
//  * CONFIRMED (the first 14): the 0.7.1 web game's own SERIES_RELEASE_ORDER (Docs/Reference/live-code_game.js): Angry, Tired, Badass Cool,
//    Business, Chef, Woman, Dealer, Drunk, Tennis, Boxing, Magician, Gravity, Ping Pong, Time Traveler.
//  * DERIVED (everything after them): the 0.7.1 web game has no series order for these, and no series footage of them is in this repository.
//    They follow in the order they were added to the game (the roster order). That is the order the game itself ships them in, but it is NOT
//    verified against the series, so every one of them is listed as uncertain in the session report. Correct a position by editing the
//    name list below; nothing else needs to change.
//  * Modded Guys are never in this table: they always come after every original Guy.
#include <array>
#include <string_view>
namespace gf {
inline constexpr std::array<std::string_view,14> seriesConfirmed{"Angry Guy","Tired Guy","Badass Cool Guy","Business Guy","Chef Guy","Woman Guy","Dealer Guy","Drunk Guy","Tennis Guy","Boxing Guy","Magician Guy","Gravity Guy","Ping Pong Guy","Time Traveler Guy"};
// The position of a Guy in the confirmed part of the series order, or -1 when it is only derived from the game's own order.
inline int seriesConfirmedRank(std::string_view name){for(std::size_t i=0;i<seriesConfirmed.size();++i)if(seriesConfirmed[i]==name)return int(i);return -1;}
}
