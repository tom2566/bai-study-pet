// Real PERCH_WINDOW -> FLY input; only external window geometry simulated.
#include "capture.cpp"
static void step(int delta){now=ticks+=delta;PetProc(pet,0x113,1,0);inspect(checks);}
static void phase(Q start,int t){while(ticks<start+Q(t))step(small<Q>(33,start+t-ticks));}
static void attach(Rect r){
 fakeExternalRect=r;fakeMinimized=false;window(fakeExternal).visible=1;
 perchMenuTarget=fakeExternal;act(PERCH_WINDOW);TEST(perch.target==fakeExternal);
 step(350);Pt a=Perch::hip(frame);TEST(displayAt.y+a.y==r.t);
}
static void moveEdge(int x,int y){fakeExternalRect.l+=x;fakeExternalRect.r+=x;fakeExternalRect.t+=y;fakeExternalRect.b+=y;}
static Q depart(){act(FLY);TEST(dir.route.active&&dir.route.directed&&perchFlight.active);return dir.route.begin;}
int main(){
 initDemo(386);cfg.eco=cfg.quiet=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1000;draw();
 fakeExternal=&handles[99];fakeForeground=fakeExternal;
 attach({400,440,1350,960});Pt origin=displayAt;Q start=depart();
 phase(start,900);TEST(stage==Airborne&&dir.route.space.landingSeat().x==origin.x);
 // Move attached window in outbound flight; no teleport or velocity jump.
 FlightSpace old=dir.route.space;moveEdge(140,80);phase(start,1100);
 TEST(perchFlight.planned.x==origin.x+140&&perchFlight.planned.y==origin.y+80);
 for(int t=0;t<1750;t+=16){auto a=old.positionQ(t),b=dir.route.space.positionQ(t);TEST(a.x==b.x&&a.y==b.y);}
 TEST(cfg.x==origin.x&&cfg.y==origin.y);
 phase(start,lapTime+360);TEST(!dir.route.active&&!perchFlight.active&&perch.target==fakeExternal);
 Pt a=Perch::hip(frame);TEST(displayAt.y+a.y==fakeExternalRect.t&&displayAt.x==origin.x+140&&displayAt.y==origin.y+80);
 // The landing point is locked before banking. Large late moves detach;
 // the visible return ends at its booked, bounded position, not the window.
 origin=displayAt;start=depart();phase(start,3300);moveEdge(-140,-80);phase(start,lapTime+360);
 TEST(!perch.target&&!perchFlight.active&&displayAt.x==origin.x&&displayAt.y==origin.y);
 // Minimize while airborne: finish current path safely without following.
 attach({400,440,1350,960});origin=displayAt;start=depart();phase(start,1200);fakeMinimized=true;phase(start,1600);
 TEST(perchFlight.active&&perchFlight.released&&!perch.target);
 phase(start,lapTime+360);TEST(!perchFlight.active&&displayAt.x==origin.x&&displayAt.y==origin.y);fakeMinimized=false;
 // Cancel during anticipation, air and seated recovery. A stationary
 // target stays attached; a displaced target does not snap pet elsewhere.
 for(int t:{400,2100,4950}){
  if(!perch.target)attach({400,440,1350,960});origin=displayAt;start=depart();phase(start,t);act(FLY);
  TEST(!dir.route.active&&!perchFlight.active&&perch.target==fakeExternal&&stage==Seated&&displayAt.x==origin.x&&displayAt.y==origin.y);
 }
 origin=displayAt;start=depart();phase(start,1100);moveEdge(110,64);phase(start,1300);act(FLY);
 TEST(!dir.route.active&&!perch.target&&!perchFlight.active&&displayAt.x==origin.x&&displayAt.y==origin.y);
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS P21 real window departure, midflight retarget, exact touch-down, minimized/late target, cancellation (%d checks)\n",checks);
}
