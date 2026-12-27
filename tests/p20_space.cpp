// Real FLY entry, plus continuous world-anchor and monitor-edge tests.
#include "capture.cpp"
#include <cmath>
#include <vector>
static double dist(FlightSpace::Fixed a,FlightSpace::Fixed b){return std::hypot(double(a.x-b.x)/65536.,double(a.y-b.y)/65536.);}
static void plans(){
 int ok=0,fallback=0;
 for(auto area:{Rect{-1920,-200,0,840},Rect{0,0,640,480},Rect{0,0,1280,720},Rect{1920,-400,3600,820}})
  for(int size:{160,260,386,580,960}){
   Frame a,b;int maxH=small(size,(area.b-area.t-12)*12/13);
   a.fit(Seated,maxH,area.r-area.l);b.fit(Airborne,maxH,area.r-area.l,true);
   for(int x:{area.l,area.r-a.pitch,(area.l+area.r-a.pitch)/2})
    for(int y:{area.t,area.b-a.totalH(),(area.t+area.b-a.totalH())/2}){
     Route r{};
     if(!r.launchDirected(500,area,{x,y},{x,y},a.w,a.h,a.pad,b.w,b.pad)){fallback++;TEST(!r.directed&&r.running(500));continue;}
     ok++;
     TEST(r.worldAt(500).x==x+r.space.seatHead.x&&r.worldAt(500).y==y+r.space.seatHead.y);
     TEST(r.worldAt(500+lapTime).x==r.worldAt(500).x&&r.worldAt(500+lapTime).y==r.worldAt(500).y);
     // Check velocity continuity in Q16 across every authored knot.
     for(int i=1;i<FlightSpace::N-1;i++){
      int t=r.space.key[i].t;auto v=r.space.positionQ(t),p=r.space.positionQ(t-2),q=r.space.positionQ(t+2);
      double dx=double(q.x-2*v.x+p.x)/65536.,dy=double(q.y-2*v.y+p.y)/65536.;
      TEST(std::abs(dx)<0.12&&std::abs(dy)<0.12);
     }
     // The lateral apex is not a stop: the vertical derivative continues.
     auto p=r.space.positionQ(FlightSpace::bankTurn-20),q=r.space.positionQ(FlightSpace::bankTurn+20);
     TEST(dist(p,q)>0.01);
     for(int t=0;t<lapTime;t+=16){
      Pt head=r.worldAt(500+t);Pt origin{};const Frame* f;
      if(r.airborne(500+t)){
       auto p=r.at(500+t,{x,y},b.pitch,b.totalH());
       Pt local=flightFaceAnchor(b,p,Q(r.space.poseAge(t)),Q(t-FlightSpace::takeoff));
       origin={head.x-local.x,head.y-local.y};f=&b;
      }else{origin=r.seatOrigin(500+t);f=&a;}
      // Do not hide clipping by clamping the output. The planned corridor
      // and its exact face anchors must fit directly on the monitor.
      TEST(origin.x>=area.l&&origin.y>=area.t&&origin.x+f->pitch<=area.r&&origin.y+f->totalH()<=area.b);
     }
    }
  }
 std::fprintf(stderr,"Spatial plans: %d registered routes, %d intentionally retained legacy small-space routes\n",ok,fallback);
 TEST(ok>50&&fallback>0);
}
int main(int argc,char**argv){
 if(argc<3||std::strcmp(argv[2],"skip-plans"))plans();int h=argc>1?std::atoi(argv[1]):386;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1400;draw();nextBlink=~0ULL;
 Q zero=now;Pt chair=displayAt;int air=0,pre=0,settle=0,maxJump=0;bool directed=false;Pt prev{};bool was=false;
 for(int i=0;i<240;i++){
  now=ticks=zero+i*1000/30;
  if(i==15){act(FLY);TEST(dir.route.active);directed=dir.route.directed;}
  PetProc(pet,0x113,1,0);inspect(i);TEST(cfg.x==chair.x&&cfg.y==chair.y);
  if(dir.route.running(now)){
   if(stage==Airborne){air++;TEST(flightImages);}
   else if(dir.route.age(now)<FlightSpace::takeoff)pre++;else settle++;
   if(directed){
    TEST(opacity==255);Pt actual{};
    if(stage==Airborne){int age=dir.route.age(now);auto p=dir.route.at(now,chair,frame.pitch,frame.totalH());Pt a=flightFaceAnchor(frame,p,dir.route.space.poseAge(age),age-FlightSpace::takeoff);actual={displayAt.x+a.x,displayAt.y+a.y};}
    else actual={displayAt.x+dir.route.space.seatHead.x,displayAt.y+dir.route.space.seatHead.y};
    Pt expected=dir.route.worldAt(now);TEST(actual.x==expected.x&&actual.y==expected.y);
    if(was)maxJump=big(maxJump,int(std::hypot(double(actual.x-prev.x),double(actual.y-prev.y))));
    prev=actual;was=true;
   }
  }
 }
 TEST(displayAt.x==chair.x&&displayAt.y==chair.y&&!dir.route.active);
 if(directed)TEST(pre>=20&&air>=110&&settle>=25&&maxJump<80);
 else TEST(air>=168);
 TEST(!empty&&!borders&&!violation&&!clipped);
 // Cancellation during departure and *after* the sprite has returned to
 // the seated viewport but the landing settle is still in progress.
 for(int cut:{430,2100,4850}){
  act(FLY);TEST(dir.route.active);now=ticks+=cut;draw();act(FLY);
  TEST(!dir.route.active&&stage==Seated&&displayAt.x==chair.x&&displayAt.y==chair.y);
 }
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"P20 %dpx registered=%d pre=%d air=%d settle=%d max anchor step=%dpx; return/cancel and alpha/bounds PASS (%d checks)\n",h,directed,pre,air,settle,maxJump,checks);
}
