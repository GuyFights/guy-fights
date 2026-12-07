#include "Gameplay/Simulation.hpp"
#include "Guys/SpecialLayout.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace gf;int main(){int checks=0;auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};auto near=[](double a,double b){return std::abs(a-b)<1e-6;};try{
struct Sample{bool balanced;Guy guy;double width,height,x,y,tx,ty,px,py,radius,vx,vy,damage,spin;};const Sample samples[]={
{false,Guy::Magician,63.2,81.2,200,200,113.2,131.2,229.704,211.368,20,-345.998446856886,-238.0862759014526,77,0},
{false,Guy::Magician,63.2,81.2,525.4,516.4,113.2,131.2,538,527.768,20,-307.01148663113975,-286.6076535554093,77,0},
{false,Guy::Magician,126.4,162.4,200,200,113.2,131.2,259.408,222.736,40,-711.976945567865,-445.7452512140242,77,0},
{false,Guy::Magician,126.4,162.4,493.8,475.8,113.2,131.2,518,498.53600000000006,40,-622.0572873754456,-564.4862542375167,77,0},
{false,Guy::Magician,189.60000000000002,243.60000000000002,200,200,113.2,131.2,289.11199999999997,234.104,60,-1087.5838422629065,-636.2086026207545,77,0},
{false,Guy::Magician,189.60000000000002,243.60000000000002,462.2,435.2,113.2,131.2,498,469.304,60,-946.5331158315618,-831.6700431265969,77,0},
{false,Guy::PingPong,63.2,81.2,200,200,113.2,131.2,200,190.256,8,3.7964050773567946e-14,620,50,0},
{false,Guy::PingPong,63.2,81.2,525.4,516.4,113.2,131.2,525.4,506.656,8,3.7964050773567946e-14,620,50,0},
{false,Guy::PingPong,126.4,162.4,200,200,113.2,131.2,200,180.512,14.5,3.7964050773567946e-14,620,50,0},
{false,Guy::PingPong,126.4,162.4,493.8,475.8,113.2,131.2,493.8,456.312,14.5,3.7964050773567946e-14,620,50,0},
{false,Guy::PingPong,189.60000000000002,243.60000000000002,200,200,113.2,131.2,200,170.768,18,3.7964050773567946e-14,620,50,0},
{false,Guy::PingPong,189.60000000000002,243.60000000000002,462.2,435.2,113.2,131.2,462.2,405.96799999999996,18,3.7964050773567946e-14,620,50,0},
{false,Guy::TimeTraveler,63.2,81.2,200,200,113.2,131.2,215.168,195.12800000000001,13.125,-254.17741977350255,-159.3544454268053,88,540},
{false,Guy::TimeTraveler,63.2,81.2,525.4,516.4,113.2,131.2,540.568,511.528,13.125,-224.1067991183966,-199.4395712713669,88,540},
{false,Guy::TimeTraveler,126.4,162.4,200,200,113.2,131.2,230.336,190.256,26.25,-267.8802658368689,-135.05614823164643,88,540},
{false,Guy::TimeTraveler,126.4,162.4,493.8,475.8,113.2,131.2,524.136,466.05600000000004,26.25,-232.56515809000558,-189.50843580846396,88,540},
{false,Guy::TimeTraveler,189.60000000000002,243.60000000000002,200,200,113.2,131.2,245.504,185.38400000000001,39.375,-277.6202124926655,-113.69704312569988,88,540},
{false,Guy::TimeTraveler,189.60000000000002,243.60000000000002,462.2,435.2,113.2,131.2,507.70399999999995,420.584,39.375,-241.897792105093,-177.4414218120482,88,540},
{true,Guy::Magician,63.2,81.2,200,200,113.2,131.2,229.704,211.368,20,-345.998446856886,-238.0862759014526,128.1,0},
{true,Guy::Magician,63.2,81.2,525.4,516.4,113.2,131.2,538,527.768,20,-307.01148663113975,-286.6076535554093,128.1,0},
{true,Guy::Magician,126.4,162.4,200,200,113.2,131.2,259.408,222.736,40,-711.976945567865,-445.7452512140242,128.1,0},
{true,Guy::Magician,126.4,162.4,493.8,475.8,113.2,131.2,518,498.53600000000006,40,-622.0572873754456,-564.4862542375167,128.1,0},
{true,Guy::Magician,189.60000000000002,243.60000000000002,200,200,113.2,131.2,289.11199999999997,234.104,60,-1087.5838422629065,-636.2086026207545,128.1,0},
{true,Guy::Magician,189.60000000000002,243.60000000000002,462.2,435.2,113.2,131.2,498,469.304,60,-946.5331158315618,-831.6700431265969,128.1,0},
{true,Guy::PingPong,63.2,81.2,200,200,113.2,131.2,200,190.256,8,3.7964050773567946e-14,620,96,0},
{true,Guy::PingPong,63.2,81.2,525.4,516.4,113.2,131.2,525.4,506.656,8,3.7964050773567946e-14,620,96,0},
{true,Guy::PingPong,126.4,162.4,200,200,113.2,131.2,200,180.512,14.5,3.7964050773567946e-14,620,96,0},
{true,Guy::PingPong,126.4,162.4,493.8,475.8,113.2,131.2,493.8,456.312,14.5,3.7964050773567946e-14,620,96,0},
{true,Guy::PingPong,189.60000000000002,243.60000000000002,200,200,113.2,131.2,200,170.768,18,3.7964050773567946e-14,620,96,0},
{true,Guy::PingPong,189.60000000000002,243.60000000000002,462.2,435.2,113.2,131.2,462.2,405.96799999999996,18,3.7964050773567946e-14,620,96,0},
{true,Guy::TimeTraveler,63.2,81.2,200,200,113.2,131.2,215.168,195.12800000000001,13.125,-254.17741977350255,-159.3544454268053,157.5,540},
{true,Guy::TimeTraveler,63.2,81.2,525.4,516.4,113.2,131.2,540.568,511.528,13.125,-224.1067991183966,-199.4395712713669,157.5,540},
{true,Guy::TimeTraveler,126.4,162.4,200,200,113.2,131.2,230.336,190.256,26.25,-267.8802658368689,-135.05614823164643,157.5,540},
{true,Guy::TimeTraveler,126.4,162.4,493.8,475.8,113.2,131.2,524.136,466.05600000000004,26.25,-232.56515809000558,-189.50843580846396,157.5,540},
{true,Guy::TimeTraveler,189.60000000000002,243.60000000000002,200,200,113.2,131.2,245.504,185.38400000000001,39.375,-277.6202124926655,-113.69704312569988,157.5,540},
{true,Guy::TimeTraveler,189.60000000000002,243.60000000000002,462.2,435.2,113.2,131.2,507.70399999999995,420.584,39.375,-241.897792105093,-177.4414218120482,157.5,540},
};for(const auto& sample:samples){Simulation world;world.balanced=sample.balanced;world.setup={sample.guy,Guy::Test};world.reset();world.area={0,0,558,558};world.start();auto& f=world.fighters[0];f.bodyWidth=sample.width;f.bodyHeight=sample.height;f.position=f.previous={sample.x,sample.y};f.speed=250;world.fighters[1].position=world.fighters[1].previous={sample.tx,sample.ty};f.special.rabbitAt=1;f.special.cooldown=0;f.cooldown=0;world.specialStep(f,.001,{});check(world.projectiles.size()==1,"Original special projectile created");const auto& shot=world.projectiles[0];check(near(shot.position.x,sample.px)&&near(shot.position.y,sample.py)&&near(shot.radius,sample.radius),"Original special projectile origin and radius");check(near(length(shot.velocity),std::hypot(sample.vx,sample.vy)),"Original special projectile flight speed");if(sample.guy!=Guy::PingPong)check(near(shot.velocity.x,sample.vx)&&near(shot.velocity.y,sample.vy),"Original special projectile aim");check(near(shot.damage,sample.damage)&&near(shot.spin,sample.spin),"Original special projectile damage and spin");}

{const auto puff=specialLayout::puff({200,200},63.2,81.2,0);check(near(puff.point.x,200)&&near(puff.point.y,195.94),"Original smoke anchor");check(std::abs(puff.size-102.384)<.001&&near(puff.opacity,0.9),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},63.2,81.2,0.125);check(near(puff.point.x,200)&&near(puff.point.y,195.94),"Original smoke anchor");check(std::abs(puff.size-112.338)<.001&&near(puff.opacity,0.675),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},63.2,81.2,0.25);check(near(puff.point.x,200)&&near(puff.point.y,195.94),"Original smoke anchor");check(std::abs(puff.size-122.292)<.001&&near(puff.opacity,0.45),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},63.2,81.2,0.49);check(near(puff.point.x,200)&&near(puff.point.y,195.94),"Original smoke anchor");check(std::abs(puff.size-141.404)<.001&&near(puff.opacity,0.018),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},126.4,162.4,0);check(near(puff.point.x,200)&&near(puff.point.y,191.88),"Original smoke anchor");check(std::abs(puff.size-204.768)<.001&&near(puff.opacity,0.9),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},126.4,162.4,0.125);check(near(puff.point.x,200)&&near(puff.point.y,191.88),"Original smoke anchor");check(std::abs(puff.size-224.676)<.001&&near(puff.opacity,0.675),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},126.4,162.4,0.25);check(near(puff.point.x,200)&&near(puff.point.y,191.88),"Original smoke anchor");check(std::abs(puff.size-244.584)<.001&&near(puff.opacity,0.45),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},126.4,162.4,0.49);check(near(puff.point.x,200)&&near(puff.point.y,191.88),"Original smoke anchor");check(std::abs(puff.size-282.807)<.001&&near(puff.opacity,0.018),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},189.60000000000002,243.60000000000002,0);check(near(puff.point.x,200)&&near(puff.point.y,187.82),"Original smoke anchor");check(std::abs(puff.size-307.152)<.001&&near(puff.opacity,0.9),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},189.60000000000002,243.60000000000002,0.125);check(near(puff.point.x,200)&&near(puff.point.y,187.82),"Original smoke anchor");check(std::abs(puff.size-337.014)<.001&&near(puff.opacity,0.675),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},189.60000000000002,243.60000000000002,0.25);check(near(puff.point.x,200)&&near(puff.point.y,187.82),"Original smoke anchor");check(std::abs(puff.size-366.876)<.001&&near(puff.opacity,0.45),"Original smoke size and fade");}
{const auto puff=specialLayout::puff({200,200},189.60000000000002,243.60000000000002,0.49);check(near(puff.point.x,200)&&near(puff.point.y,187.82),"Original smoke anchor");check(std::abs(puff.size-424.211)<.001&&near(puff.opacity,0.018),"Original smoke size and fade");}
std::cout<<checks<<" special-size geometry checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<checks<<": "<<e.what()<<'\n';return 1;}}