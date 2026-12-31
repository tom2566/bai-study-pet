// Drive the production WM_TIMER, command, cursor, hit test and capture paths.
#include "capture.cpp"
#include "cradle_rig.h"
static L packLocal(Pt p){return (L(p.y)<<16)|p.x;}
static void aim(Pt p){mouse={displayAt.x+p.x,displayAt.y+p.y};}
static void step(int count,int dt=40){
 for(int i=0;i<count;i++){
  ticks+=dt;PetProc(pet,0x113,1,0);inspect(i);
  TEST(moonlight.on&&moonlight.gift.enabled&&moonWide);
 }
}
static void tapGift(Pt p){
 aim(p);TEST(hitAt(p.x,p.y));L lp=packLocal(p);
 PetProc(pet,0x201,1,lp);TEST(pressed);
 PetProc(pet,0x202,0,lp);TEST(!pressed);
}
int main(int argc,char**argv){
 int size=argc>1?std::atoi(argv[1]):386;
 if(size==386)TEST(sleeveCheck());
 // The pose must lift the free hand and preserve both shoe lengths.
 for(int i=0;i<=80;++i){
  moon::Offering o{};float a=i<40?i*37.f:1480.f;
  o.pose(0,a,i<40?-1000.f:(i-40)*36.f,-.3f,0);o.perform(a,i<40?-1000.f:(i-40)*36.f,0,0);
  auto finger=o.left.reach({525,819});
  if(!i)TEST(finger.y>813);
  if(i>=40)TEST(finger.y<535);
  for(int leg=0;leg<2;leg++){
   moon::V toe=leg?moon::V{553,1413}:moon::V{265,1495};
   moon::V heel=leg?moon::V{620,1290}:moon::V{389,1370};
   auto diff=o.gait.project(toe,leg)-o.gait.project(heel,leg);
   auto length=[](moon::V d){return std::sqrt(d.x*d.x+d.y*d.y);};
   TEST(std::abs(length(toe-heel)-length(diff))<.03f);
  }
 }
 initDemo(size);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();
 Pt start{cfg.x,cfg.y};int pitch=frame.pitch;
 act(STARGIFT);auto& m=moonlight;auto& g=m.gift.motion;
 step(3);Pt at=displayAt,rest=m.palm;TEST(!g.age&&m.gift.sleeve.p);
 TEST(m.gift.layers.palm.keys.p&&m.gift.layers.arm.p&&m.gift.layers.feet.front.p&&m.gift.layers.feet.back.p);
 TEST(hitAt(m.gem.x,m.gem.y)&&hitAt(m.palm.x,m.palm.y)&&!hitAt(0,0));
 aim({frame.pitch/4,frame.h/3});step(4);
 TEST(m.lookX<-.45f&&g.age>0&&g.age<240);
 step(14);float mid=g.age;Pt halfway=m.palm;
 TEST(mid>480&&mid<1020);
 mouse={9000,9000};step(1);
 TEST(g.pause>0&&g.hesitate>0&&g.age==mid);
 TEST(g.age>400&&std::abs(m.palm.x-halfway.x)<size/22+2);
 step(26);TEST(g.age==0&&!g.contact);
 aim({frame.pitch/4,frame.h/3});step(44);
 TEST(g.age==1480&&rest.x-m.palm.x>size/11);
 TEST(hitAt(m.palm.x,m.palm.y)&&hitAt(m.gem.x,m.gem.y));
 TEST(m.gift.layers.palm.last==0);
 if(size==386){
  // A hesitant visitor gets one more invitation. No duplicate contact,
  // stuck curl or phase restart when the hand settles again.
  step(45);TEST(g.waiting>1800&&g.waiting<2300);
  TEST(m.gift.layers.palm.last>900&&!g.contact);
  step(29);TEST(g.waiting==3000&&m.gift.layers.palm.last==0);
 }
 tapGift(m.gem);Q contact=ticks;TEST(g.contact==contact);
 for(int k=0;k<4;k++){step(1);tapGift(m.palm);TEST(g.contact==contact);}
 step(3);TEST(m.gift.layers.palm.last>6000);
 step(11); // 720 ms. The star has travelled to the bow rather than vanishing.
 TEST(m.gem.x-m.palm.x>size/6&&m.gem.y>m.head.y&&hitAt(m.gem.x,m.gem.y));
 step(42);TEST(!g.age&&g.latched&&g.contact==contact);
 mouse={9000,9000};step(3);TEST(!g.latched);
 tapGift(m.head);TEST(m.stroke==ticks);
 step(12);TEST(g.age==0&&g.contact==contact);
 mouse={9000,9000};step(18);
 TEST(displayAt.x==at.x&&displayAt.y==at.y&&start.x==cfg.x&&start.y==cfg.y);
 book.follow=0;aim(m.palm);step(20);TEST(g.age==0);
 tapGift(m.palm);TEST(g.contact==ticks);step(64);book.follow=1;
 mouse={9000,9000};step(2);
 Pt p=m.head;aim(p);PetProc(pet,0x201,1,packLocal(p));TEST(pressed);
 mouse.x-=24;mouse.y-=16;PetProc(pet,0x200,1,0);TEST(dragging);step(2);
 Q saved=g.contact;PetProc(pet,0x202,0,packLocal(p));
 TEST(!pressed&&!dragging&&g.contact==saved&&needWrite);
 mouse={9000,9000};step(14);Pt after=displayAt;step(10);
 TEST(displayAt.x==after.x&&displayAt.y==after.y&&!g.age);
 // Keep all legacy files byte-compatible. Exercise failed atomic moves too.
 storageReady=true;
 act(STARGIFT_DEFAULT);TEST(m.on&&giftDefault&&fileSize==8);
 giftDefault=false;TEST(giftPreference(false)&&giftDefault);
 failMove=true;TEST(!giftPreference(true,false)&&giftDefault);failMove=false;
 act(STARGIFT);TEST(!m.on&&!giftDefault&&giftPreference(false)&&!giftDefault);
 act(STARGIFT);step(1);
 if(size==386){
  int initial=frame.h;act(LARGER);step(1);TEST(frame.h>initial);
  act(SMALLER);step(1);TEST(frame.h==initial);
 }
 act(MOONLIGHT);TEST(m.on&&!m.gift.enabled&&m.flying(ticks)&&!m.gift.sleeve.p&&!m.gift.layers.palm.keys.p);
 act(STARGIFT);step(1);act(STARGIFT);TEST(!m.on&&frame.pitch==pitch&&!moonWide);
 act(STARGIFT);step(1);act(BOOK);TEST(!m.on&&!moonWide&&!m.gift.sleeve.p);
 TEST(!empty&&!violation&&!borders&&!clipped);freeFrame();TEST(!liveBytes);
 std::printf("PASS stargift %d px: approach, reverse, receive, repeat, no-follow, drag, P23 & book (%d checks)\n",size,checks);
}
