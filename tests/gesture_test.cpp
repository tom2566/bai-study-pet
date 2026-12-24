#include "capture.cpp"
static L point(int x,int y){return L((U(y)&65535u)<<16|(U(x)&65535u));}
void after(int step){now=ticks+=step;PetProc(pet,0x113,1,0);inspect(step);}
void clickAt(int x,int y){
 int px=frame.pad+frame.w*x/1000,py=frame.pad+frame.h*y/1000;
 mouse={displayAt.x+px,displayAt.y+py};
 TEST(PetProc(pet,0x84,0,point(mouse.x,mouse.y))==1);
 PetProc(pet,0x201,0,point(px,py));
 PetProc(pet,0x202,0,point(px,py));
}
int main(){
 initDemo(386);TEST(stage==Seated&&current==Idle);
 int x=cfg.x,y=cfg.y;
 ResponseMotion trial{};
 trial.step(10000,150,50,386,true,false);
 TEST(trial.lookX>trial.neckX&&trial.neckX>0);
 trial.hold(24);trial.step(10100,0,0,386,false,false);trial.drop();
 trial.step(10190,0,0,386,false,false);TEST(trial.settle==1024);
 trial.step(10412,0,0,386,false,false);TEST(trial.settle<0);
 trial.step(10800,0,0,386,false,false);TEST(trial.settle==0);
 trial.reset();TEST(!trial.neckX&&!trial.releaseAt&&!trial.settle);
 for(int style : {SILVER,KNIT,NIGHT}){
  act(style);act(VIEW_BODY);
  for(int cmd : {TEMP_HAPPY,TEMP_ANGRY,DRINK,BOOK}){
   act(cmd);after(300);TEST(stage==Seated);TEST(presentedId==resourceBase(cfg.outfit)+int(current));
  }
 }
 act(SILVER);act(TEMP_IDLE);after(6000);
 TEST(PetProc(pet,0x84,0,point(x,y))==-1);
 act(VIEW_PEEK);after(240);TEST(stage==WindowSeat);
 clickAt(455,510);after(320);TEST(current==Happy&&lastSpot==Head);
 after(5500);clickAt(585,160);after(170);TEST(current==Angry&&lastSpot==Horn);
 after(5500);clickAt(935,308);after(260);TEST(current==Happy&&lastSpot==Tail);
 act(NIGHT);after(260);TEST(presentedId==129);
 act(KNIT);after(260);TEST(presentedId==128);
 act(LOUNGE);after(330);TEST(stage==Daybed&&current==Read&&presentedId==125);
 clickAt(178,871);TEST(dir.pageStart==now);
 for(int i=0;i<57;i++)after(33);
 act(SLUMBER);after(410);TEST(asleep&&stage==Daybed&&presentedId==124);
 clickAt(253,454);after(280);TEST(!asleep&&stage==WindowSeat);
 act(FLY);after(2550);TEST(dir.route.active&&stage==Airborne&&displayAt.x<x);
 after(3450);TEST(!dir.route.active&&stage==WindowSeat&&cfg.x==x&&cfg.y==y);
 act(FLY);after(510);PetProc(pet,0x201,0,0);
 TEST(!dir.route.active&&stage==WindowSeat&&!pressed&&cfg.x==x);
 act(VIEW_AUTO);zoom(208);after(260);TEST(stage==WindowSeat);
 zoom(386);after(260);TEST(stage==Seated);
 act(PLAY_REEL);after(2520);TEST(stage==WindowSeat);
 PetProc(pet,0x201,0,0);TEST(!reelStart&&stage==Seated);
 act(REDUCE);after(410);U p=bits[(frame.h/4)*frame.pitch+frame.w/2];
 after(2200);TEST(bits[(frame.h/4)*frame.pitch+frame.w/2]==p);
 act(REDUCE);act(ROAM);dir.roamAt=now;cfg.quiet=0;dismiss();nextEvent=~0ULL;
 focus.start(now,cfg);advance(1000);TEST(!dir.route.active);
 focus.stop();advance(1000);TEST(dir.route.active);
 showPet(false);TEST(animMs==0&&!dir.route.active);showPet(true);TEST(animMs&&stage==Seated);
 TEST(!violation&&!borders&&!clipped&&!empty);
 freeFrame();TEST(live.empty()&&liveBytes==0);
 std::printf("Tracked texture and DIB buffers reached %.2f MiB in this scenario, all released.\n",double(peakBytes)/1048576.);
 std::printf("PASS  Interactive renderer: transparent hit tests, 3 close-up outfits, reading, sleep, interrupted and full return flights, resize, reduced motion, focus, hide/restore. %d assertions.\n",checks);
}
