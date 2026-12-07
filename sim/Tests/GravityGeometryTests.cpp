#include "Gameplay/Simulation.hpp"
#include "Areas/Orbit.hpp"
#include <iostream>
#include <stdexcept>
#include <cmath>
using namespace gf;int main(){int checks=0;auto check=[&](bool ok,const char* message){++checks;if(!ok)throw std::runtime_error(message);};auto near=[](double a,double b){return std::abs(a-b)<1e-7;};try{
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={185.29999999999998,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 0");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 0");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 0");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={185.1,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==false,"Source Gravity capture boundary 1");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={175.2,323.65999999999997};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==true,"Source Gravity capture boundary 2");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 2");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 2");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={175.2,323.86};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==false,"Source Gravity capture boundary 3");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={217.83999999999997,278.9};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 4");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 4");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 4");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={217.83999999999997,279.1};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 5");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 5");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 5");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={90.49999999999997,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 6");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 6");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 6");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={90.29999999999998,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==false,"Source Gravity capture boundary 7");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={80.39999999999998,358.41999999999996};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==true,"Source Gravity capture boundary 8");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 8");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 8");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={80.39999999999998,358.62};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==false,"Source Gravity capture boundary 9");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={135.67999999999998,278.9};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 10");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 10");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 10");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={135.67999999999998,279.1};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 11");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 11");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 11");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-4.300000000000011,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 12");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 12");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 12");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-4.500000000000057,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==false,"Source Gravity capture boundary 13");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-14.400000000000034,393.18};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==true,"Source Gravity capture boundary 14");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 14");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 14");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-14.400000000000034,393.38000000000005};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==false,"Source Gravity capture boundary 15");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={53.51999999999995,278.9};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 16");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 16");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 16");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=false;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={53.51999999999995,279.1};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 17");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 17");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 17");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={185.29999999999998,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 18");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 18");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 18");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={185.1,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==false,"Source Gravity capture boundary 19");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={175.2,323.65999999999997};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==true,"Source Gravity capture boundary 20");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 20");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 20");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={175.2,323.86};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==false,"Source Gravity capture boundary 21");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={217.83999999999997,278.9};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 22");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 22");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 22");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=63.2;holder.bodyHeight=81.2;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={217.83999999999997,279.1};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 23");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 23");check(near(shot.gravityRadius,63.6480538354061)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 23");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={90.49999999999997,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 24");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 24");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 24");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={90.29999999999998,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==false,"Source Gravity capture boundary 25");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={80.39999999999998,358.41999999999996};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==true,"Source Gravity capture boundary 26");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 26");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 26");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={80.39999999999998,358.62};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==false,"Source Gravity capture boundary 27");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={135.67999999999998,278.9};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 28");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 28");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 28");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=126.4;holder.bodyHeight=162.4;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={135.67999999999998,279.1};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 29");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 29");check(near(shot.gravityRadius,111.29610767081225)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 29");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-4.300000000000011,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 30");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 30");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 30");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-4.500000000000057,279};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==false,"Source Gravity capture boundary 31");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-14.400000000000034,393.18};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==true,"Source Gravity capture boundary 32");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 32");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 32");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={-14.400000000000034,393.38000000000005};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.1);check(captured==false,"Source Gravity capture boundary 33");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={53.51999999999995,278.9};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 34");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 34");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==1,"Source width-scaled stable orbit 34");
}
{Simulation world;world.setup={Guy::Gravity,Guy::Throw};world.balanced=true;world.reset(701);world.area={0,0,558,558};world.start();auto& holder=world.fighters[0];holder.position={300,279};holder.bodyWidth=189.60000000000002;holder.bodyHeight=243.60000000000002;world.fighters[1].position={800,279};Projectile shot;shot.owner=1;shot.team=1;shot.position={53.51999999999995,279.1};shot.velocity={1000,0};shot.radius=10;const bool captured=world.gravityStep(shot,0.01);check(captured==true,"Source Gravity capture boundary 35");
check(shot.gravityHolder==0&&shot.team==-1&&shot.originalTeam==1&&shot.captures.contains(0),"Source neutral capture ownership 35");check(near(shot.gravityRadius,158.94416150621828)&&near(shot.gravitySpeed,1000)&&shot.gravityDirection==-1,"Source width-scaled stable orbit 35");
}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({100,279},{400,300},10,zones,{0,0,558,558});check(near(point.x,400)&&near(point.y,300),"Source orbit wall slide/arena clamp 0");}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({450,279},{200,250},10,zones,{0,0,558,558});check(near(point.x,200)&&near(point.y,250),"Source orbit wall slide/arena clamp 1");}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({279,50},{300,400},10,zones,{0,0,558,558});check(near(point.x,300)&&near(point.y,400),"Source orbit wall slide/arena clamp 2");}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({279,500},{250,200},10,zones,{0,0,558,558});check(near(point.x,250)&&near(point.y,200),"Source orbit wall slide/arena clamp 3");}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({279,279},{279,279},10,zones,{0,0,558,558});check(near(point.x,279)&&near(point.y,279),"Source orbit wall slide/arena clamp 4");}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({279,279},{700,-20},10,zones,{0,0,558,558});check(near(point.x,548)&&near(point.y,10),"Source orbit wall slide/arena clamp 5");}
{std::vector<terrain::Zone> zones;
const auto point=terrain::orbitPosition({100,100},{120,120},30,zones,{0,0,558,558});check(near(point.x,120)&&near(point.y,120),"Source orbit wall slide/arena clamp 6");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({100,279},{400,300},10,zones,{0,0,558,558});check(near(point.x,229.94)&&near(point.y,300),"Source orbit wall slide/arena clamp 7");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({450,279},{200,250},10,zones,{0,0,558,558});check(near(point.x,328.06)&&near(point.y,250),"Source orbit wall slide/arena clamp 8");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,50},{300,400},10,zones,{0,0,558,558});check(near(point.x,300)&&near(point.y,101.6),"Source orbit wall slide/arena clamp 9");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,500},{250,200},10,zones,{0,0,558,558});check(near(point.x,250)&&near(point.y,456.4),"Source orbit wall slide/arena clamp 10");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,279},{279,279},10,zones,{0,0,558,558});check(near(point.x,229.94)&&near(point.y,279),"Source orbit wall slide/arena clamp 11");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,279},{700,-20},10,zones,{0,0,558,558});check(near(point.x,548)&&near(point.y,10),"Source orbit wall slide/arena clamp 12");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=20;z.w=14;z.h=60;zones.push_back(z);}
const auto point=terrain::orbitPosition({100,100},{120,120},30,zones,{0,0,558,558});check(near(point.x,120)&&near(point.y,120),"Source orbit wall slide/arena clamp 13");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({100,279},{400,300},10,zones,{0,0,558,558});check(near(point.x,157.4)&&near(point.y,300),"Source orbit wall slide/arena clamp 14");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({450,279},{200,250},10,zones,{0,0,558,558});check(near(point.x,400.6)&&near(point.y,250),"Source orbit wall slide/arena clamp 15");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,50},{300,400},10,zones,{0,0,558,558});check(near(point.x,300)&&near(point.y,157.4),"Source orbit wall slide/arena clamp 16");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,500},{250,200},10,zones,{0,0,558,558});check(near(point.x,250)&&near(point.y,400.6),"Source orbit wall slide/arena clamp 17");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,279},{279,279},10,zones,{0,0,558,558});check(near(point.x,157.4)&&near(point.y,279),"Source orbit wall slide/arena clamp 18");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,279},{700,-20},10,zones,{0,0,558,558});check(near(point.x,548)&&near(point.y,10),"Source orbit wall slide/arena clamp 19");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=30;z.y=30;z.w=40;z.h=40;zones.push_back(z);}
const auto point=terrain::orbitPosition({100,100},{120,120},30,zones,{0,0,558,558});check(near(point.x,120)&&near(point.y,120),"Source orbit wall slide/arena clamp 20");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({100,279},{400,300},10,zones,{0,0,558,558});check(near(point.x,229.94)&&near(point.y,328.06),"Source orbit wall slide/arena clamp 21");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({450,279},{200,250},10,zones,{0,0,558,558});check(near(point.x,328.06)&&near(point.y,229.94),"Source orbit wall slide/arena clamp 22");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,50},{300,400},10,zones,{0,0,558,558});check(near(point.x,328.06)&&near(point.y,229.94),"Source orbit wall slide/arena clamp 23");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,500},{250,200},10,zones,{0,0,558,558});check(near(point.x,229.94)&&near(point.y,328.06),"Source orbit wall slide/arena clamp 24");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,279},{279,279},10,zones,{0,0,558,558});check(near(point.x,229.94)&&near(point.y,229.94),"Source orbit wall slide/arena clamp 25");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({279,279},{700,-20},10,zones,{0,0,558,558});check(near(point.x,548)&&near(point.y,10),"Source orbit wall slide/arena clamp 26");}
{std::vector<terrain::Zone> zones;
{terrain::Zone z;z.id=1;z.type=terrain::Type::Wall;z.x=43;z.y=0;z.w=14;z.h=100;zones.push_back(z);}
{terrain::Zone z;z.id=2;z.type=terrain::Type::Wall;z.x=0;z.y=43;z.w=100;z.h=14;zones.push_back(z);}
const auto point=terrain::orbitPosition({100,100},{120,120},30,zones,{0,0,558,558});check(near(point.x,120)&&near(point.y,120),"Source orbit wall slide/arena clamp 27");}
{Simulation world;world.setup={Guy::Gravity,Guy::Dummy};world.reset();world.area={0,0,558,558};world.start();world.fighters[0].position={300,279};world.fighters[0].velocity={};world.fighters[1].position={500,279};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=100.0/558*100;wall.y=0;wall.w=20.0/558*100;wall.h=100;world.terrainSetup.zones={wall};Projectile shot;shot.owner=1;shot.team=-1;shot.originalTeam=1;shot.gravityHolder=0;shot.position=shot.previous={80,279};shot.radius=10;shot.gravityRadius=200;shot.gravityAngle=0;shot.gravitySpeed=1000;shot.gravityDirection=1;world.projectiles={shot};for(int i=0;i<20;++i)world.tick(1.0/120);check(world.projectiles.size()==1&&world.projectiles[0].position.x<=90.000001&&world.projectiles[0].gravityHolder==0,"Actual orbit slides against solid terrain and stays held");}
{Simulation world;world.setup={Guy::Gravity,Guy::Dummy};world.reset();world.area={0,0,558,558};world.start();world.fighters[0].position={203.3,279};world.fighters[0].velocity={};world.fighters[1].position={500,279};terrain::Zone wall;wall.type=terrain::Type::Wall;wall.x=100.0/558*100;wall.y=0;wall.w=40.0/558*100;wall.h=100;world.terrainSetup.zones={wall};Projectile shot;shot.owner=1;shot.team=-1;shot.originalTeam=1;shot.gravityHolder=0;shot.position=shot.previous={150,279};shot.radius=10;shot.gravityRadius=111.3;shot.gravityAngle=3.141592653589793;shot.gravitySpeed=1000;shot.gravityDirection=1;shot.damage=50;world.projectiles={shot};world.tick(1.0/120);check(world.fighters[0].hp==950&&world.projectiles.empty(),"Wall-pinned orbit damages its holder normally");}
{Simulation world;world.setup={Guy::Gravity,Guy::Dummy};world.reset();world.area={0,0,558,558};world.start();world.fighters[0].position={300,279};world.fighters[0].velocity={};world.fighters[1].position={500,279};terrain::Zone shield;shield.type=terrain::Type::Shield;shield.x=90.0/558*100;shield.y=0;shield.w=3;shield.h=100;world.terrainSetup.zones={shield};Projectile shot;shot.owner=1;shot.team=-1;shot.originalTeam=1;shot.gravityHolder=0;shot.position=shot.previous={80,279};shot.radius=10;shot.gravityRadius=200;shot.gravityAngle=0;shot.gravitySpeed=1000;shot.gravityDirection=1;world.projectiles={shot};world.tick(1.0/120);check(world.projectiles.empty(),"Shield consumes raw orbit travel before wall handling");}
std::cout<<checks<<" Gravity geometry checks passed\n";return 0;}catch(const std::exception& e){std::cerr<<checks<<": "<<e.what()<<'\n';return 1;}}
