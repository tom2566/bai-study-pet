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
 // A posted menu command need not reset the system last-input tick.
 idleTime=420000;act(VIEW_PEEK);after(1000);tick();draw();
 TEST(!autoSleep&&stage==WindowSeat);
 lastVisit=now-360001;tick();TEST(autoSleep);
 idleTime=~0u;tick();TEST(!autoSleep&&quietMs==0);
 idleTime=0;act(VIEW_BODY);tick();draw();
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
 cfg.quiet=0;book.follow=1;mouse={9000,9000};after(250);
 for(int i=0;i<=16;++i){
  double a=i*3.141592653589793/8;
  mouse={displayAt.x+frame.pad+frame.w*46/100+int(86*std::cos(a)),
         displayAt.y+frame.pad+frame.h*20/100+int(86*std::sin(a))};
  after(68);
 }
 TEST(fx.cometAt&&!fx.reward);
 for(int i=0;i<75;++i)after(33);
 TEST(fx.gleam(now)==2400);
 cfg.quiet=1;mouse={9000,9000};after(100);TEST(!fx.cometAt);
 Petting gate{};
 for(int i=0;i<100;i++)TEST(!gate.sample(100+i*33,i%2?30:-30,-25,386,true));
 TEST(!gate.sample(5100,-55,-26,386,true));TEST(!gate.sample(5450,55,-26,386,true));
 TEST(!gate.sample(5800,-55,-26,386,true));TEST(gate.sample(6150,55,-26,386,true));
 TEST(gate.nest(6690)==1024&&gate.nest(7450)<0&&gate.nest(7900)==0);
 TEST(!gate.sample(6500,55,-26,386,true)&&!gate.steps);
 for(int kind=0;kind<2;kind++){
  act(kind?VIEW_PEEK:VIEW_BODY);after(1500);cfg.quiet=0;
  fx.reset();mouse={9000,9000};after(60);
  for(int i=0;i<34;i++){
   int tx=int(std::cos(i*3.14159265/10)*frame.h*.121);
   mouse={displayAt.x+frame.pad+frame.w*46/100+tx,displayAt.y+frame.pad+frame.h*(kind?45:13)/100};
   after(36);
  }
  TEST(fx.petting.begin&&temper.get(now)==Cozy&&!fx.cometAt);
  for(int i=0;i<48;i++)after(33);
  mouse={9000,9000};cfg.quiet=1;after(100);TEST(!fx.petting.begin);
 }
 // Deliver real button messages, including capture loss on release.
 cfg.quiet=0;act(VIEW_PEEK);after(400);after(250);
 int tx=frame.pad+frame.w*39/100,ty=frame.pad+frame.h*38/100;
 mouse={displayAt.x+tx,displayAt.y+ty};
 int taps=clickCounts[Head];int beforeXp=cfg.xp;dismiss();after(180);
 TEST(PetProc(pet,0x84,0,point(mouse.x,mouse.y))==1);
 PetProc(pet,0x201,1,point(tx,ty));
 TEST(pressed&&downSpot==Head&&fx.press.held(now)&&animMs==15);
 after(540);TEST(fx.press.sample(now).eyes==256&&current==Idle);
 PetProc(pet,0x202,0,point(tx,ty));PetProc(pet,0x215,0,0);
 TEST(!pressed&&fx.press.active(now)&&!fx.press.held(now));
 TEST(cfg.xp==beforeXp&&!bubbleUntil&&clickCounts[Head]==taps&&temper.get(now)==Cozy);
 after(920);TEST(!fx.press.active(now)&&!fx.press.start);
 PetProc(pet,0x201,1,point(tx,ty));after(50);PetProc(pet,0x215,0,0);
 TEST(!pressed&&!fx.press.active(now)&&!bubbleUntil);
 PetProc(pet,0x201,1,point(tx,ty));after(50);
 mouse.y-=23;mouse.x-=15;PetProc(pet,0x200,1,point(tx-15,ty-23));after(72);
 TEST(dragging&&fx.captured&&!fx.press.active(now)&&fx.liftY>0&&animMs==15);
 PetProc(pet,0x202,0,point(tx-15,ty-23));
 TEST(!fx.captured&&fx.releaseAt==now&&clickCounts[Head]==taps);
 cfg.x=x;cfg.y=y;movePet();mouse={9000,9000};after(760);
 act(ECO);PetProc(pet,0x201,1,point(tx,ty));TEST(pressed&&!fx.press.active(now));PetProc(pet,0x215,0,0);
 for(auto& a:prepared.slots)TEST(!a.image);
 act(ECO);after(150);after(100);cfg.quiet=1;
 act(VIEW_AUTO);after(400);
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
 showPet(false);TEST(animMs==0&&!dir.route.active);
 for(auto& texture:textures)TEST(!texture.pixel);
 for(auto& a:prepared.slots)TEST(!a.image);
 TEST(!flightImages&&!fadePixels&&!rendered);showPet(true);TEST(animMs&&stage==Seated&&rendered);
 act(SILVER);act(VIEW_BODY);after(500);
 cfg.quiet=0;cfg.eco=0;dismiss();dir.pref.roam=0;pending.mask=0;
 dateTime.hour=23;alerts.reset(now,cfg);nextEvent=now;lastRoutine=Idle;
 advance(1000);TEST(lastRoutine==Idle&&cfg.bedDay==today());
 dateTime.minute=31;dismiss();nextEvent=now;
 advance(1000);TEST(lastRoutine==Read&&visibleState()==Read);after(300);
 TEST(stage==Daybed);
 dismiss();nextEvent=now;advance(1000);TEST(lastRoutine==Sleep&&visibleState()==Sleep);
 dismiss();dateTime.hour=13;lastRoutine=Read;nextEvent=now;advance(1000);
 TEST(lastRoutine==Coffee&&visibleState()==Coffee);
 dismiss();nextEvent=now;focus.start(now,cfg);advance(1000);TEST(lastRoutine==Coffee);
 advance(int(focus.span));TEST(fx.cometAt&&fx.reward&&focus.phase==2);
 focus.stop();dismiss();cfg.quiet=1;nextEvent=~0ULL;after(330);
 TEST(!violation&&!borders&&!clipped&&!empty);
 freeFrame();TEST(live.empty()&&liveBytes==0);
 std::printf("Tracked texture and DIB buffers reached %.2f MiB in this scenario, all released.\n",double(peakBytes)/1048576.);
 std::printf("PASS  Interactive renderer: transparent hit tests, 3 close-up outfits, reading, sleep, interrupted and full return flights, resize, reduced motion, focus, hide/restore. %d assertions.\n",checks);
}
