#pragma once
#include "Gameplay/TeamMatchSetup.hpp"
#include <algorithm>
#include <array>
#include <cmath>
namespace gf {
struct MenuPreparationLayout {int teams{},columns{},rows{};bool teamView{};std::array<int,4> selected{},scrollMax{};std::array<double,4> heights{},headingHeights{};std::array<double,2> rowHeights{},titleRowHeights{};double rosterHeight{},titleHeight{},titleExtra{},extra{},scale{1},arenaWidth{413.2},arenaHeight{413.2},areaDelta{};};
inline MenuPreparationLayout menuPreparationLayout(const TeamMatchSetup& setup,const std::array<int,40>& picks,bool result){
 MenuPreparationLayout layout;layout.teams=setup.teamCount;layout.columns=layout.teams==4?2:layout.teams;layout.rows=layout.teams==4?2:1;layout.teamView=layout.teams>2;
 for(int team=0;team<layout.teams;++team){layout.teamView=layout.teamView||setup.counts[team]>1;for(int slot=0;slot<setup.counts[team];++slot)if(picks[TeamMatchSetup::sourceIndex(team,slot)]>=0)++layout.selected[team];}
 for(int team=0;team<layout.teams;++team){double natural=layout.teamView?26:0;for(int slot=0;slot<setup.counts[team];++slot)natural+=17+(picks[TeamMatchSetup::sourceIndex(team,slot)]<0?32.4:45.45)+7;natural-=4;layout.heights[team]=std::min(165.3,natural);layout.scrollMax[team]=int(std::ceil(std::max(0.0,natural-layout.heights[team])));layout.headingHeights[team]=layout.teamView?26.5+layout.selected[team]*19:47;}
 for(int row=0;row<layout.rows;++row){for(int column=0;column<layout.columns;++column){const int team=row*layout.columns+column;if(team>=layout.teams)break;layout.rowHeights[row]=std::max(layout.rowHeights[row],layout.heights[team]);layout.titleRowHeights[row]=std::max(layout.titleRowHeights[row],layout.headingHeights[team]);}layout.rosterHeight+=layout.rowHeights[row];layout.titleHeight+=layout.titleRowHeights[row];}if(layout.rows==2){layout.rosterHeight+=10;layout.titleHeight+=10;}layout.titleExtra=std::max(0.0,layout.titleHeight-47);layout.extra=layout.titleExtra+(result?52.8*413.2/600:0);layout.arenaWidth=setup.outerWidth*413.2/600;layout.arenaHeight=setup.outerHeight*413.2/600;layout.areaDelta=layout.arenaHeight-413.2;layout.scale=std::min({1.0,710/(710+std::max(0.0,layout.rosterHeight-52)+layout.extra+layout.areaDelta),1240/std::max(428.0,layout.arenaWidth)});return layout;
}
}
