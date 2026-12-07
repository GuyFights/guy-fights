#include "Gameplay/Simulation.hpp"
#include "Gameplay/CombatReset.hpp"
#include "Guys/DealerLayout.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace gf;int main(){int checks=0;auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};auto near=[](double a,double b){return std::abs(a-b)<1e-6;};try{
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},0,0.05);check(near(v.point.x,238.75)&&near(v.point.y,325.90000000000003),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},0,0.72);check(near(v.point.x,233.0)&&near(v.point.y,332.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},0,1.4);check(near(v.point.x,233.0)&&near(v.point.y,332.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},2,0.05);check(near(v.point.x,279.0)&&near(v.point.y,279.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},2,0.72);check(near(v.point.x,279.0)&&near(v.point.y,332.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},2,1.4);check(near(v.point.x,279.0)&&near(v.point.y,332.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},4,0.05);check(near(v.point.x,279.0)&&near(v.point.y,279.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},4,0.72);check(near(v.point.x,325.0)&&near(v.point.y,332.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},63.2,81.2,{0,0,558.0,558.0},4,1.4);check(near(v.point.x,325.0)&&near(v.point.y,332.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},0,0.05);check(near(v.point.x,14.2)&&near(v.point.y,542.675),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},0,0.72);check(near(v.point.x,11.0)&&near(v.point.y,547.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},0,1.4);check(near(v.point.x,11.0)&&near(v.point.y,547.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},2,0.05);check(near(v.point.x,36.6)&&near(v.point.y,512.4),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},2,0.72);check(near(v.point.x,57.0)&&near(v.point.y,547.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},2,1.4);check(near(v.point.x,57.0)&&near(v.point.y,547.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},4,0.05);check(near(v.point.x,36.6)&&near(v.point.y,512.4),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},4,0.72);check(near(v.point.x,103.0)&&near(v.point.y,547.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,512.4},63.2,81.2,{0,0,558.0,558.0},4,1.4);check(near(v.point.x,103.0)&&near(v.point.y,547.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},0,0.05);check(near(v.point.x,198.5)&&near(v.point.y,372.80000000000007),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},0,0.72);check(near(v.point.x,187.0)&&near(v.point.y,386.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},0,1.4);check(near(v.point.x,187.0)&&near(v.point.y,386.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},2,0.05);check(near(v.point.x,279.0)&&near(v.point.y,279.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},2,0.72);check(near(v.point.x,279.0)&&near(v.point.y,386.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},2,1.4);check(near(v.point.x,279.0)&&near(v.point.y,386.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},4,0.05);check(near(v.point.x,279.0)&&near(v.point.y,279.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},4,0.72);check(near(v.point.x,371.0)&&near(v.point.y,386.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},126.4,162.4,{0,0,558.0,558.0},4,1.4);check(near(v.point.x,371.0)&&near(v.point.y,386.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},0,0.05);check(near(v.point.x,26.9)&&near(v.point.y,528.85),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},0,0.72);check(near(v.point.x,21.0)&&near(v.point.y,537.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},0,1.4);check(near(v.point.x,21.0)&&near(v.point.y,537.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},2,0.05);check(near(v.point.x,68.2)&&near(v.point.y,471.8),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},2,0.72);check(near(v.point.x,113.0)&&near(v.point.y,537.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},2,1.4);check(near(v.point.x,113.0)&&near(v.point.y,537.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},4,0.05);check(near(v.point.x,68.2)&&near(v.point.y,471.8),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},4,0.72);check(near(v.point.x,205.0)&&near(v.point.y,537.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,471.8},126.4,162.4,{0,0,558.0,558.0},4,1.4);check(near(v.point.x,205.0)&&near(v.point.y,537.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},0,0.05);check(near(v.point.x,158.25)&&near(v.point.y,419.70000000000005),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},0,0.72);check(near(v.point.x,141.0)&&near(v.point.y,439.8),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},0,1.4);check(near(v.point.x,141.0)&&near(v.point.y,439.8),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},2,0.05);check(near(v.point.x,279.0)&&near(v.point.y,279.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},2,0.72);check(near(v.point.x,279.0)&&near(v.point.y,439.8),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},2,1.4);check(near(v.point.x,279.0)&&near(v.point.y,439.8),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},4,0.05);check(near(v.point.x,279.0)&&near(v.point.y,279.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},4,0.72);check(near(v.point.x,417.0)&&near(v.point.y,439.8),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,279.0},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},4,1.4);check(near(v.point.x,417.0)&&near(v.point.y,439.8),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},0,0.05);check(near(v.point.x,39.6)&&near(v.point.y,515.025),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},0,0.72);check(near(v.point.x,31.0)&&near(v.point.y,527.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},0,1.4);check(near(v.point.x,31.0)&&near(v.point.y,527.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},2,0.05);check(near(v.point.x,99.80000000000001)&&near(v.point.y,431.2),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},2,0.72);check(near(v.point.x,169.0)&&near(v.point.y,527.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},2,1.4);check(near(v.point.x,169.0)&&near(v.point.y,527.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},4,0.05);check(near(v.point.x,99.80000000000001)&&near(v.point.y,431.2),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},4,0.72);check(near(v.point.x,307.0)&&near(v.point.y,527.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,431.2},189.60000000000002,243.60000000000002,{0,0,558.0,558.0},4,1.4);check(near(v.point.x,307.0)&&near(v.point.y,527.0),"Original card travel/clamping");check(near(v.radius,30.0)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},0,0.05);check(near(v.point.x,118.75)&&near(v.point.y,155.90000000000003),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},0,0.72);check(near(v.point.x,113.0)&&near(v.point.y,162.60000000000002),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},0,1.4);check(near(v.point.x,113.0)&&near(v.point.y,162.60000000000002),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},2,0.05);check(near(v.point.x,159.0)&&near(v.point.y,109.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},2,0.72);check(near(v.point.x,159.0)&&near(v.point.y,162.60000000000002),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},2,1.4);check(near(v.point.x,159.0)&&near(v.point.y,162.60000000000002),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},4,0.05);check(near(v.point.x,159.0)&&near(v.point.y,109.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},4,0.72);check(near(v.point.x,205.0)&&near(v.point.y,162.60000000000002),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},63.2,81.2,{0,0,318.0,218.0},4,1.4);check(near(v.point.x,205.0)&&near(v.point.y,162.60000000000002),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},0,0.05);check(near(v.point.x,14.2)&&near(v.point.y,202.675),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},0,0.72);check(near(v.point.x,11.0)&&near(v.point.y,207.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},0,1.4);check(near(v.point.x,11.0)&&near(v.point.y,207.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},2,0.05);check(near(v.point.x,36.6)&&near(v.point.y,172.4),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},2,0.72);check(near(v.point.x,57.0)&&near(v.point.y,207.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},2,1.4);check(near(v.point.x,57.0)&&near(v.point.y,207.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},4,0.05);check(near(v.point.x,36.6)&&near(v.point.y,172.4),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},4,0.72);check(near(v.point.x,103.0)&&near(v.point.y,207.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,172.4},63.2,81.2,{0,0,318.0,218.0},4,1.4);check(near(v.point.x,103.0)&&near(v.point.y,207.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},0,0.05);check(near(v.point.x,100.8125)&&near(v.point.y,191.578125),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},0,0.72);check(near(v.point.x,92.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},0,1.4);check(near(v.point.x,92.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},2,0.05);check(near(v.point.x,159.0)&&near(v.point.y,109.0),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},2,0.72);check(near(v.point.x,159.0)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},2,1.4);check(near(v.point.x,159.0)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},4,0.05);check(near(v.point.x,159.0)&&near(v.point.y,109.0),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},4,0.72);check(near(v.point.x,225.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},126.4,162.4,{0,0,318.0,218.0},4,1.4);check(near(v.point.x,225.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},0,0.05);check(near(v.point.x,21.321875)&&near(v.point.y,194.428125),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},0,0.72);check(near(v.point.x,14.625)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},0,1.4);check(near(v.point.x,14.625)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},2,0.05);check(near(v.point.x,68.2)&&near(v.point.y,131.8),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},2,0.72);check(near(v.point.x,81.125)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},2,1.4);check(near(v.point.x,81.125)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},4,0.05);check(near(v.point.x,68.2)&&near(v.point.y,131.8),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},4,0.72);check(near(v.point.x,147.625)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,131.8},126.4,162.4,{0,0,318.0,218.0},4,1.4);check(near(v.point.x,147.625)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},0,0.05);check(near(v.point.x,95.5625)&&near(v.point.y,191.578125),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},0,0.72);check(near(v.point.x,86.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},0,1.4);check(near(v.point.x,86.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},2,0.05);check(near(v.point.x,159.0)&&near(v.point.y,109.0),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},2,0.72);check(near(v.point.x,159.0)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},2,1.4);check(near(v.point.x,159.0)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},4,0.05);check(near(v.point.x,159.0)&&near(v.point.y,109.0),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},4,0.72);check(near(v.point.x,231.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({159.0,109.0},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},4,1.4);check(near(v.point.x,231.5)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},0,0.05);check(near(v.point.x,36.36250000000001)&&near(v.point.y,189.353125),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},0,0.72);check(near(v.point.x,27.30000000000001)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},0,1.4);check(near(v.point.x,27.30000000000001)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},2,0.05);check(near(v.point.x,99.80000000000001)&&near(v.point.y,91.19999999999999),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},2,0.72);check(near(v.point.x,99.80000000000001)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},2,1.4);check(near(v.point.x,99.80000000000001)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},4,0.05);check(near(v.point.x,99.80000000000001)&&near(v.point.y,91.19999999999999),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},4,0.72);check(near(v.point.x,172.3)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,91.19999999999999},189.60000000000002,243.60000000000002,{0,0,318.0,218.0},4,1.4);check(near(v.point.x,172.3)&&near(v.point.y,203.375),"Original card travel/clamping");check(near(v.radius,13.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},0,0.05);check(near(v.point.x,238.75)&&near(v.point.y,275.90000000000003),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},0,0.72);check(near(v.point.x,233.0)&&near(v.point.y,282.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},0,1.4);check(near(v.point.x,233.0)&&near(v.point.y,282.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},2,0.05);check(near(v.point.x,279.0)&&near(v.point.y,229.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},2,0.72);check(near(v.point.x,279.0)&&near(v.point.y,282.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},2,1.4);check(near(v.point.x,279.0)&&near(v.point.y,282.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},4,0.05);check(near(v.point.x,279.0)&&near(v.point.y,229.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},4,0.72);check(near(v.point.x,325.0)&&near(v.point.y,282.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},63.2,81.2,{0,0,558.0,458.0},4,1.4);check(near(v.point.x,325.0)&&near(v.point.y,282.6),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},0,0.05);check(near(v.point.x,14.2)&&near(v.point.y,442.675),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},0,0.72);check(near(v.point.x,11.0)&&near(v.point.y,447.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},0,1.4);check(near(v.point.x,11.0)&&near(v.point.y,447.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},2,0.05);check(near(v.point.x,36.6)&&near(v.point.y,412.40000000000003),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},2,0.72);check(near(v.point.x,57.0)&&near(v.point.y,447.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},2,1.4);check(near(v.point.x,57.0)&&near(v.point.y,447.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},4,0.05);check(near(v.point.x,36.6)&&near(v.point.y,412.40000000000003),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},4,0.72);check(near(v.point.x,103.0)&&near(v.point.y,447.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({36.6,412.40000000000003},63.2,81.2,{0,0,558.0,458.0},4,1.4);check(near(v.point.x,103.0)&&near(v.point.y,447.0),"Original card travel/clamping");check(near(v.radius,10.0)&&near(v.scale,0.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},0,0.05);check(near(v.point.x,198.5)&&near(v.point.y,322.80000000000007),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},0,0.72);check(near(v.point.x,187.0)&&near(v.point.y,336.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},0,1.4);check(near(v.point.x,187.0)&&near(v.point.y,336.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},2,0.05);check(near(v.point.x,279.0)&&near(v.point.y,229.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},2,0.72);check(near(v.point.x,279.0)&&near(v.point.y,336.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},2,1.4);check(near(v.point.x,279.0)&&near(v.point.y,336.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},4,0.05);check(near(v.point.x,279.0)&&near(v.point.y,229.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},4,0.72);check(near(v.point.x,371.0)&&near(v.point.y,336.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},126.4,162.4,{0,0,558.0,458.0},4,1.4);check(near(v.point.x,371.0)&&near(v.point.y,336.20000000000005),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},0,0.05);check(near(v.point.x,26.9)&&near(v.point.y,428.85),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},0,0.72);check(near(v.point.x,21.0)&&near(v.point.y,437.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},0,1.4);check(near(v.point.x,21.0)&&near(v.point.y,437.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},2,0.05);check(near(v.point.x,68.2)&&near(v.point.y,371.8),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},2,0.72);check(near(v.point.x,113.0)&&near(v.point.y,437.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},2,1.4);check(near(v.point.x,113.0)&&near(v.point.y,437.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},4,0.05);check(near(v.point.x,68.2)&&near(v.point.y,371.8),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},4,0.72);check(near(v.point.x,205.0)&&near(v.point.y,437.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({68.2,371.8},126.4,162.4,{0,0,558.0,458.0},4,1.4);check(near(v.point.x,205.0)&&near(v.point.y,437.0),"Original card travel/clamping");check(near(v.radius,20.0)&&near(v.scale,1.0),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},0,0.05);check(near(v.point.x,163.0625)&&near(v.point.y,368.49687500000005),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},0,0.72);check(near(v.point.x,146.5)&&near(v.point.y,388.425),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},0,1.4);check(near(v.point.x,146.5)&&near(v.point.y,388.425),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},2,0.05);check(near(v.point.x,279.0)&&near(v.point.y,229.0),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},2,0.72);check(near(v.point.x,279.0)&&near(v.point.y,388.425),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},2,1.4);check(near(v.point.x,279.0)&&near(v.point.y,388.425),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},4,0.05);check(near(v.point.x,279.0)&&near(v.point.y,229.0),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},4,0.72);check(near(v.point.x,411.5)&&near(v.point.y,388.425),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({279.0,229.0},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},4,1.4);check(near(v.point.x,411.5)&&near(v.point.y,388.425),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},0,0.05);check(near(v.point.x,38.396875)&&near(v.point.y,416.228125),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},0,0.72);check(near(v.point.x,29.625)&&near(v.point.y,428.375),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},0,1.4);check(near(v.point.x,29.625)&&near(v.point.y,428.375),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},2,0.05);check(near(v.point.x,99.80000000000001)&&near(v.point.y,331.2),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},2,0.72);check(near(v.point.x,162.125)&&near(v.point.y,428.375),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},2,1.4);check(near(v.point.x,162.125)&&near(v.point.y,428.375),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},4,0.05);check(near(v.point.x,99.80000000000001)&&near(v.point.y,331.2),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},4,0.72);check(near(v.point.x,294.625)&&near(v.point.y,428.375),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{const auto v=dealerLayout::position({99.80000000000001,331.2},189.60000000000002,243.60000000000002,{0,0,558.0,458.0},4,1.4);check(near(v.point.x,294.625)&&near(v.point.y,428.375),"Original card travel/clamping");check(near(v.radius,28.625)&&near(v.scale,1.5),"Original card size");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.balanced=false;world.reset();world.start();world.area={0,0,558,558};auto& f=world.fighters[0];f.position=f.previous={200,200};world.fighters[1].position=world.fighters[1].previous={430,200};f.bodyWidth=63.2;f.bodyHeight=81.2;auto& r=f.special;r.cards=std::array<Card,5>{{{14,2},{14,3},{2,1},{5,0},{8,2}}};r.score=scoreHand(r.cards);r.handActive=true;r.handAge=0;r.spawned=1;
world.specialStep(f,0.05,{});check(r.handActive==true&&near(r.handAge,0.05)&&r.spawned==1&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.09000000000000001,{});check(r.handActive==true&&near(r.handAge,0.14)&&r.spawned==2&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.36,{});check(r.handActive==true&&near(r.handAge,0.5)&&r.spawned==4&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==true&&near(r.handAge,0.7)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.10000000000000009,{});check(r.handActive==true&&near(r.handAge,0.8)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.1499999999999999,{});check(r.handActive==true&&near(r.handAge,0.95)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.18333333333333335,{});check(r.handActive==true&&near(r.handAge,1.1333333333333333)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.0)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.0)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.0)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.0)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.06666666666666665,{});check(r.handActive==true&&near(r.handAge,1.2)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.06666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.06666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.06666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.06666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.2666666666666666)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.2666666666666666)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.2666666666666666)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.2666666666666666)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,412.297111486326)&&near(v.velocity.y,-80.06929411473581),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,177.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,410.88029672480826)&&near(v.velocity.y,-87.04815772509775),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.31666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.31666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.31666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.31666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,412.297111486326)&&near(v.velocity.y,-80.06929411473581),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,177.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,410.88029672480826)&&near(v.velocity.y,-87.04815772509775),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.3666666666666667)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,412.297111486326)&&near(v.velocity.y,-80.06929411473581),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,177.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,410.88029672480826)&&near(v.velocity.y,-87.04815772509775),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
clearRoundCombat(world);check(!r.handActive&&!r.handRevealed&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Round cleanup removes Dealer sequence and remnants");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.balanced=false;world.reset();world.start();world.area={0,0,558,558};auto& f=world.fighters[0];f.position=f.previous={200,200};world.fighters[1].position=world.fighters[1].previous={430,200};f.bodyWidth=126.4;f.bodyHeight=162.4;auto& r=f.special;r.cards=std::array<Card,5>{{{14,2},{14,3},{2,1},{5,0},{8,2}}};r.score=scoreHand(r.cards);r.handActive=true;r.handAge=0;r.spawned=1;
world.specialStep(f,0.05,{});check(r.handActive==true&&near(r.handAge,0.05)&&r.spawned==1&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.09000000000000001,{});check(r.handActive==true&&near(r.handAge,0.14)&&r.spawned==2&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.36,{});check(r.handActive==true&&near(r.handAge,0.5)&&r.spawned==4&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==true&&near(r.handAge,0.7)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.10000000000000009,{});check(r.handActive==true&&near(r.handAge,0.8)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.1499999999999999,{});check(r.handActive==true&&near(r.handAge,0.95)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.18333333333333335,{});check(r.handActive==true&&near(r.handAge,1.1333333333333333)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.0)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.0)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.0)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.0)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.06666666666666665,{});check(r.handActive==true&&near(r.handAge,1.2)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.06666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.06666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.06666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.06666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.2666666666666666)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.2666666666666666)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.2666666666666666)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.2666666666666666)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,108.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,796.9929203426818)&&near(v.velocity.y,-265.33428900849526),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,783.0116341724337)&&near(v.velocity.y,-304.1262579104524),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.31666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.31666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.31666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.31666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,108.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,796.9929203426818)&&near(v.velocity.y,-265.33428900849526),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,783.0116341724337)&&near(v.velocity.y,-304.1262579104524),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.3666666666666667)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,108.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,796.9929203426818)&&near(v.velocity.y,-265.33428900849526),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,783.0116341724337)&&near(v.velocity.y,-304.1262579104524),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
clearRoundCombat(world);check(!r.handActive&&!r.handRevealed&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Round cleanup removes Dealer sequence and remnants");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.balanced=false;world.reset();world.start();world.area={0,0,558,558};auto& f=world.fighters[0];f.position=f.previous={200,200};world.fighters[1].position=world.fighters[1].previous={430,200};f.bodyWidth=189.60000000000002;f.bodyHeight=243.60000000000002;auto& r=f.special;r.cards=std::array<Card,5>{{{14,2},{14,3},{2,1},{5,0},{8,2}}};r.score=scoreHand(r.cards);r.handActive=true;r.handAge=0;r.spawned=1;
world.specialStep(f,0.05,{});check(r.handActive==true&&near(r.handAge,0.05)&&r.spawned==1&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.09000000000000001,{});check(r.handActive==true&&near(r.handAge,0.14)&&r.spawned==2&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.36,{});check(r.handActive==true&&near(r.handAge,0.5)&&r.spawned==4&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==true&&near(r.handAge,0.7)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.10000000000000009,{});check(r.handActive==true&&near(r.handAge,0.8)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.1499999999999999,{});check(r.handActive==true&&near(r.handAge,0.95)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.18333333333333335,{});check(r.handActive==true&&near(r.handAge,1.1333333333333333)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.0)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.0)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.0)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.0)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.06666666666666665,{});check(r.handActive==true&&near(r.handAge,1.2)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.06666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.06666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.06666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.06666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.2666666666666666)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.2666666666666666)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.2666666666666666)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.2666666666666666)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,62.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1154.5885457690076)&&near(v.velocity.y,-504.5049949990664),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,131.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1109.7032860069844)&&near(v.velocity.y,-596.7902621736558),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.31666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.31666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.31666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.31666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,62.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1154.5885457690076)&&near(v.velocity.y,-504.5049949990664),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,131.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1109.7032860069844)&&near(v.velocity.y,-596.7902621736558),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.3666666666666667)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,62.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1154.5885457690076)&&near(v.velocity.y,-504.5049949990664),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,131.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1109.7032860069844)&&near(v.velocity.y,-596.7902621736558),"Original aimed card velocity");check(near(v.damage,28.0),"Original card damage");}
clearRoundCombat(world);check(!r.handActive&&!r.handRevealed&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Round cleanup removes Dealer sequence and remnants");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.balanced=true;world.reset();world.start();world.area={0,0,558,558};auto& f=world.fighters[0];f.position=f.previous={200,200};world.fighters[1].position=world.fighters[1].previous={430,200};f.bodyWidth=63.2;f.bodyHeight=81.2;auto& r=f.special;r.cards=std::array<Card,5>{{{14,2},{14,3},{2,1},{5,0},{8,2}}};r.score=scoreHand(r.cards);r.handActive=true;r.handAge=0;r.spawned=1;
world.specialStep(f,0.05,{});check(r.handActive==true&&near(r.handAge,0.05)&&r.spawned==1&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.09000000000000001,{});check(r.handActive==true&&near(r.handAge,0.14)&&r.spawned==2&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.36,{});check(r.handActive==true&&near(r.handAge,0.5)&&r.spawned==4&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==true&&near(r.handAge,0.7)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.10000000000000009,{});check(r.handActive==true&&near(r.handAge,0.8)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.1499999999999999,{});check(r.handActive==true&&near(r.handAge,0.95)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.18333333333333335,{});check(r.handActive==true&&near(r.handAge,1.1333333333333333)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.0)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.0)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.0)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.0)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.06666666666666665,{});check(r.handActive==true&&near(r.handAge,1.2)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.06666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.06666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.06666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.06666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.2666666666666666)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.2666666666666666)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.2666666666666666)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.2666666666666666)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,412.297111486326)&&near(v.velocity.y,-80.06929411473581),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,177.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,410.88029672480826)&&near(v.velocity.y,-87.04815772509775),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.31666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,253.60000000000002)&&near(r.discards[0].radius,10.0)&&near(r.discards[0].age,0.31666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,223.0)&&near(r.discards[1].point.y,253.60000000000002)&&near(r.discards[1].radius,10.0)&&near(r.discards[1].age,0.31666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,246.0)&&near(r.discards[2].point.y,253.60000000000002)&&near(r.discards[2].radius,10.0)&&near(r.discards[2].age,0.31666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,412.297111486326)&&near(v.velocity.y,-80.06929411473581),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,177.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,410.88029672480826)&&near(v.velocity.y,-87.04815772509775),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.3666666666666667)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,412.297111486326)&&near(v.velocity.y,-80.06929411473581),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,177.0)&&near(v.position.y,253.60000000000002)&&near(v.radius,10.0),"Original launched card geometry");check(near(v.velocity.x,410.88029672480826)&&near(v.velocity.y,-87.04815772509775),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
clearRoundCombat(world);check(!r.handActive&&!r.handRevealed&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Round cleanup removes Dealer sequence and remnants");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.balanced=true;world.reset();world.start();world.area={0,0,558,558};auto& f=world.fighters[0];f.position=f.previous={200,200};world.fighters[1].position=world.fighters[1].previous={430,200};f.bodyWidth=126.4;f.bodyHeight=162.4;auto& r=f.special;r.cards=std::array<Card,5>{{{14,2},{14,3},{2,1},{5,0},{8,2}}};r.score=scoreHand(r.cards);r.handActive=true;r.handAge=0;r.spawned=1;
world.specialStep(f,0.05,{});check(r.handActive==true&&near(r.handAge,0.05)&&r.spawned==1&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.09000000000000001,{});check(r.handActive==true&&near(r.handAge,0.14)&&r.spawned==2&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.36,{});check(r.handActive==true&&near(r.handAge,0.5)&&r.spawned==4&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==true&&near(r.handAge,0.7)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.10000000000000009,{});check(r.handActive==true&&near(r.handAge,0.8)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.1499999999999999,{});check(r.handActive==true&&near(r.handAge,0.95)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.18333333333333335,{});check(r.handActive==true&&near(r.handAge,1.1333333333333333)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.0)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.0)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.0)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.0)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.06666666666666665,{});check(r.handActive==true&&near(r.handAge,1.2)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.06666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.06666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.06666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.06666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.2666666666666666)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.2666666666666666)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.2666666666666666)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.2666666666666666)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,108.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,796.9929203426818)&&near(v.velocity.y,-265.33428900849526),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,783.0116341724337)&&near(v.velocity.y,-304.1262579104524),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.31666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,307.2)&&near(r.discards[0].radius,20.0)&&near(r.discards[0].age,0.31666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,246.0)&&near(r.discards[1].point.y,307.2)&&near(r.discards[1].radius,20.0)&&near(r.discards[1].age,0.31666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,292.0)&&near(r.discards[2].point.y,307.2)&&near(r.discards[2].radius,20.0)&&near(r.discards[2].age,0.31666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,108.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,796.9929203426818)&&near(v.velocity.y,-265.33428900849526),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,783.0116341724337)&&near(v.velocity.y,-304.1262579104524),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.3666666666666667)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,108.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,796.9929203426818)&&near(v.velocity.y,-265.33428900849526),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,154.0)&&near(v.position.y,307.2)&&near(v.radius,20.0),"Original launched card geometry");check(near(v.velocity.x,783.0116341724337)&&near(v.velocity.y,-304.1262579104524),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
clearRoundCombat(world);check(!r.handActive&&!r.handRevealed&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Round cleanup removes Dealer sequence and remnants");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.balanced=true;world.reset();world.start();world.area={0,0,558,558};auto& f=world.fighters[0];f.position=f.previous={200,200};world.fighters[1].position=world.fighters[1].previous={430,200};f.bodyWidth=189.60000000000002;f.bodyHeight=243.60000000000002;auto& r=f.special;r.cards=std::array<Card,5>{{{14,2},{14,3},{2,1},{5,0},{8,2}}};r.score=scoreHand(r.cards);r.handActive=true;r.handAge=0;r.spawned=1;
world.specialStep(f,0.05,{});check(r.handActive==true&&near(r.handAge,0.05)&&r.spawned==1&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.09000000000000001,{});check(r.handActive==true&&near(r.handAge,0.14)&&r.spawned==2&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.36,{});check(r.handActive==true&&near(r.handAge,0.5)&&r.spawned==4&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==true&&near(r.handAge,0.7)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.10000000000000009,{});check(r.handActive==true&&near(r.handAge,0.8)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.1499999999999999,{});check(r.handActive==true&&near(r.handAge,0.95)&&r.spawned==5&&r.handRevealed==false,"Original hand timeline");
check(!r.noticeActive,"No premature score announcement");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.18333333333333335,{});check(r.handActive==true&&near(r.handAge,1.1333333333333333)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.0)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.0)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.0)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.0)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.06666666666666665,{});check(r.handActive==true&&near(r.handAge,1.2)&&r.spawned==5&&r.handRevealed==true,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.06666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.06666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.06666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.06666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==0,"Only scoring cards launch");
world.specialStep(f,0.19999999999999996,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.2666666666666666)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.2666666666666666)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.2666666666666666)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.2666666666666666)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,62.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1154.5885457690076)&&near(v.velocity.y,-504.5049949990664),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,131.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1109.7032860069844)&&near(v.velocity.y,-596.7902621736558),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.31666666666666665)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==3,"Original discard count");
check(r.discards[0].card.rank==2&&r.discards[0].card.suit==1&&near(r.discards[0].point.x,200.0)&&near(r.discards[0].point.y,360.8)&&near(r.discards[0].radius,30.0)&&near(r.discards[0].age,0.31666666666666665)&&near(r.discards[0].duration,0.32),"Original discarded card");
check(r.discards[1].card.rank==5&&r.discards[1].card.suit==0&&near(r.discards[1].point.x,269.0)&&near(r.discards[1].point.y,360.8)&&near(r.discards[1].radius,30.0)&&near(r.discards[1].age,0.31666666666666665)&&near(r.discards[1].duration,0.32),"Original discarded card");
check(r.discards[2].card.rank==8&&r.discards[2].card.suit==2&&near(r.discards[2].point.x,338.0)&&near(r.discards[2].point.y,360.8)&&near(r.discards[2].radius,30.0)&&near(r.discards[2].age,0.31666666666666665)&&near(r.discards[2].duration,0.32),"Original discarded card");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,62.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1154.5885457690076)&&near(v.velocity.y,-504.5049949990664),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,131.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1109.7032860069844)&&near(v.velocity.y,-596.7902621736558),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
world.specialStep(f,0.050000000000000044,{});check(r.handActive==false&&near(r.handAge,0.0)&&r.spawned==0&&r.handRevealed==false,"Original hand timeline");
check(r.noticeActive&&near(r.noticeAge,0.3666666666666667)&&near(r.noticeDuration,1.0666666666666667)&&std::string(r.noticeName)=="Pair"&&r.noticeMultiplier==2,"Original announcement timeline");
check(r.discards.size()==0,"Original discard count");
check(world.projectiles.size()==2,"Only scoring cards launch");
{const auto& v=world.projectiles[0];check(v.cardRank==14&&v.cardSuit==2,"Original scoring card identity");check(near(v.position.x,62.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1154.5885457690076)&&near(v.velocity.y,-504.5049949990664),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
{const auto& v=world.projectiles[1];check(v.cardRank==14&&v.cardSuit==3,"Original scoring card identity");check(near(v.position.x,131.0)&&near(v.position.y,360.8)&&near(v.radius,30.0),"Original launched card geometry");check(near(v.velocity.x,1109.7032860069844)&&near(v.velocity.y,-596.7902621736558),"Original aimed card velocity");check(near(v.damage,53.86874999999999),"Original card damage");}
clearRoundCombat(world);check(!r.handActive&&!r.handRevealed&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Round cleanup removes Dealer sequence and remnants");}
{check(dealerLayout::flip(.6).back&&near(dealerLayout::flip(.6).scale,1),"Cards begin facedown");check(!dealerLayout::flip(.8).back,"Cards turn over halfway through flip");check(near(dealerLayout::flip(dealerLayout::flipStart+.15).scale,.02),"Cards retain minimum edge width");check(near(dealerLayout::flip(1).scale,1),"Cards finish face up");const auto fall=dealerLayout::discard({20,30},20,.16);check(near(fall.x,20)&&near(fall.y,49),"Original discarded card fall");}
{Simulation world;world.setup={Guy::Dealer,Guy::Test};world.reset();world.start();world.soundEvents.clear();auto& f=world.fighters[0];auto& r=f.special;r.cooldown=0;world.specialStep(f,.6,{});check(r.spawned==5,"Five cards are dealt");check(world.soundEvents.size()==5,"Each dealt card plays its own cue");world.fighters[1].hp=0;world.specialStep(f,.9,{});check(!r.handActive&&!r.noticeActive&&r.discards.empty()&&world.projectiles.empty(),"Lost target cleans up hand at launch");}
std::cout<<checks<<" Dealer geometry and sequence checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<checks<<": "<<e.what()<<'\n';return 1;}}
