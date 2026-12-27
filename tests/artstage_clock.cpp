#include <cstdio>
#include "../src/artstage.h"
using namespace atelier;
int checks;
#define CHECK(c) do{++checks;if(!(c)){std::fprintf(stderr,"CHECK %d: %s\n",__LINE__,#c);return 2;}}while(0)
int main(){
 constexpr QuadKey q[]={{0,{{390,414},{510,430},{502,506},{395,493}}},
  {4500,{{438,435},{582,459},{565,550},{434,538}}},
  {10000,{{390,414},{510,430},{502,506},{395,493}}}};
 Spec s{1055,1491,300,160,420,580,241,24,10000,2100,4500,{500,270},110,130,q,3};
 Player p{};p.enter(1000);
 CHECK(p.active&&p.phase==0&&p.state==Reading);
 p.observe(1000,s,true);p.observe(1239,s,true);CHECK(p.target==0);
 p.observe(1240,s,true);CHECK(p.target==2100&&p.state==Noticing);
 p.advance(1740,s);CHECK(p.phase==500);
 p.observe(1740,s,false);CHECK(p.target==0);p.advance(1940,s);CHECK(p.phase==300);
 p.observe(1940,s,true);p.observe(2180,s,true);CHECK(p.phase==60&&p.target==2100);
 p.advance(2380,s);CHECK(p.phase==260);
 CHECK(!p.click(2380,s,{450,460},false));CHECK(!p.click(2380,s,{100,100},true));
 CHECK(p.click(2380,s,{450,460},true));CHECK(p.target==s.duration&&p.state==Inviting);
 p.advance(3380,s);CHECK(p.phase==1260);
 p.togglePause(3380,s);p.advance(6000,s);CHECK(p.phase==1260&&p.paused);
 p.togglePause(6000,s);p.advance(6500,s);CHECK(p.phase==1760);
 p.reverse(6500,s);CHECK(p.phase==1760&&p.target==0);
 p.advance(6900,s);CHECK(p.phase==1360);
 p.reverse(6900,s);CHECK(p.phase==1360&&p.target==s.duration);
 p.replay(6900,s);CHECK(p.replayPending&&p.target==0&&p.phase==1360);
 p.advance(8260,s);CHECK(p.phase==0&&p.target==s.duration&&!p.replayPending);
 p.advance(18260,s);CHECK(p.phase==0&&p.state==Reading);
 // Direct letter click from reading, second click while in authored invitation reverses silently.
 CHECK(p.click(18260,s,{450,460},true));p.advance(20260,s);CHECK(p.phase==2000);
 CHECK(!p.click(20260,s,{455,465},true)&&p.target==0);
 p.advance(22260,s);CHECK(!p.phase);
 CHECK(frameAt(s,0)==0&&frameAt(s,s.duration)==240&&frameAt(s,4500)==108);
 CHECK(faceHit(s,{500,270})&&!faceHit(s,{120,270}));
 // Irregular paint cadence is deterministic for the same wall clock.
 Player a{},b{};a.enter(500);b.enter(500);a.replay(500,s);b.replay(500,s);
 for(Tick t=517;t<3800;t+=17)a.advance(t,s);
 for(Tick t=553;t<3800;t+=53)b.advance(t,s);
 a.advance(3800,s);b.advance(3800,s);CHECK(a.phase==b.phase&&a.phase==3300);
 std::printf("Atelier clock/input tests PASS %d checks\n",checks);
}
