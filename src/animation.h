#pragma once
inline int peak(int,int);
inline int ease(int,int);
inline int cycle(Q,int);
// Coordinates passed in here are relative to the pet. No cursor path is saved.
// Eight sectors, no cursor history or global input hooks. Reject straight
// sweeps, jitter, reversals and slow aimless walks across the desktop.
struct OrbitGesture {
 int last,turns;Q since,changed,cooldown;
 void clear(){since=changed=0;turns=0;}
 bool sample(Q t,int x,int y,int size,bool enabled){
  if(!enabled||t<cooldown||size<1||x>size||x<-size||y>size||y<-size){clear();return false;}
  int ax=x<0?-x:x,ay=y<0?-y:y;
  int r2=ax*ax+ay*ay;
  if(r2<size*size/180||r2>size*size/5){clear();return false;}
  int s=ay*5<ax*2?(x>0?0:4):ax*5<ay*2?(y>0?2:6):x>0?(y>0?1:7):(y>0?3:5);
  if(!since||t-since>2900||t-changed>700){since=changed=t;turns=0;last=s;return false;}
  int delta=(s-last+12)%8-4;
  if(!delta)return false;
  last=s;changed=t;
  if(delta>2||delta< -2||delta*turns<0){turns=0;since=t;return false;}
  turns+=delta;
  if((turns>=8||turns<=-8)&&t-since>=350){clear();cooldown=t+8500;return true;}
  return false;
 }
};
// Detect two back-and-forth caresses just above the eye line. No pointer
// trajectory is stored. The dead band rejects tremor and single crossings.
struct Petting {
 int side,steps;Q first,changed,rest,begin;
 void reset(){side=steps=0;first=changed=0;}
 bool sample(Q t,int x,int y,int h,bool enabled){
  if(!enabled||t<rest||h<=0||y< -h*14/100||y>h/34||x< -h/5||x>h/5){
   reset();return false;
  }
  int edge=x>h/18?1:x< -h/18?-1:0;
  if(!edge||edge==side)return false;
  if(!side||t-changed>880||t-first>2900||t-changed<95){steps=0;first=t;}
  else steps++;
  changed=t;side=edge;
  if(steps>=3&&t-first>=520){begin=t;rest=t+6400;reset();return true;}
  return false;
 }
 int age(Q t)const{return begin&&t>=begin?int(small<Q>(t-begin,1800)):1800;}
 int nest(Q t)const{int a=age(t);return peak(a,1080)-peak(a-900,560)/4;}
};
#include "contact.h"
// A single expressive stretch, not an extra repeating idle cycle.
// The contacted wing leads, the far side and distal membrane follow.
// The upper body exhales before the slower hair and tail settle.
struct StretchPose {
 static constexpr int duration=3400;
 int gather{},reach{},head{},settle{},hair{},tail{},lids{},smile{};
 struct WingTrack {int root{},distal{},mix{},fold{};} wing[2];
 static StretchPose at(int t,int lead){
  StretchPose p{};
  if(t<0||t>=duration)return p;
  p.gather=peak(t,690);
  p.reach=small(ease(t-380,720),ease(2690-t,1000));
  p.head=small(ease(t-210,750),ease(2540-t,930));
  p.settle=peak(t-2580,720);
  p.hair=peak(t-415,1280)-peak(t-2110,1030)/2;
  p.tail=peak(t-470,1640)-peak(t-2230,760)/3;
  p.lids=small(ease(t-880,260),ease(1740-t,430))/4;
  p.smile=peak(t-1750,1300)/2;
  for(int i=0;i<2;i++){
   int age=t-(i==lead?0:138);
   int fold=peak(age,660);
   int open=small(ease(age-370,755),ease(2820-age,1050));
   int tip=small(ease(age-485,760),ease(2930-age,1050));
   int recoil=peak(age-2790,420);
   auto& w=p.wing[i];
   w.root=open*535/1024-fold*160/1024-recoil*73/1024;
   w.distal=(tip-open)*178/1024+tip*142/1024;
   w.mix=big(big(fold,open),big(tip,recoil));
   w.fold=fold;
  }
  return p;
 }
};
// A one-shot response to a successful long forehead caress. The
// shoulder anticipates the arm; the gaze notices the hand, then returns
// to the viewer. These tracks share one monotonic clock.
struct LifeBeat {
 static constexpr int duration=5100;
 int raise{},lean{},joy{},gaze{},lids{},wink{},hair{},settle{};
 int wave{},wristTurn{},fingerCurl{},contact{};
 static constexpr int waveDuration=4100;
 static LifeBeat at(int t){
  LifeBeat a{};
  if(t<0||t>=duration)return a;
  a.raise=small(ease(t-270,1370),ease(4880-t,1420));
  a.lean=small(ease(t-90,1100),ease(4960-t,1230));
  a.gaze=peak(t-420,1310);
  a.joy=small(ease(t-1350,560),ease(3710-t,690));
  a.lids=small(ease(t-1660,200),ease(2520-t,330))/4;
  a.wink=peak(t-2770,530)/4;
  a.hair=peak(t-310,1430)-peak(t-3880,980)/2;
  a.settle=peak(t-4250,790);
  return a;
 }
 // An outward, low open-palm greeting, distinct from the cheek V-sign.
 // The hand remains offered for contact instead of immediately returning.
 static LifeBeat greeting(int t,int impactAge){
  LifeBeat a{};
  if(t<0||t>=waveDuration)return a;
  a.wave=1;
  a.raise=small(ease(t-135,1080),ease(3980-t,1120));
  a.lean=small(ease(t-10,1050),ease(4060-t,1250));
  a.gaze=small(ease(t-260,760),ease(1650-t,450));
  // Wait with a closed smile. A short, deliberate opening follows
  // palm contact (or the greeting's acknowledgement beat).
  a.joy=small(ease(t-1850,175),ease(3380-t,420));
  a.lids=peak(t-1590,450)/4;
  a.wink=0;
  a.hair=peak(t-210,1370)-peak(t-3120,900)/2;
  a.settle=peak(t-3440,660);
  int sway=small(ease(t-1180,390),ease(2930-t,530));
  a.wristTurn=cycle(Q(big(0,t-1140)),920)*sway/12288;
  a.fingerCurl=cycle(Q(big(0,t-1260)),920)*sway/1024;
  a.contact=peak(impactAge,410);
  a.wristTurn-=a.contact/7;
  int contactSmile=small(ease(impactAge,130),ease(900-impactAge,420));
  a.joy=big(a.joy,small(contactSmile,ease(4000-t,350)));
  return a;
 }

};
// A single seated foot response. The knee leads, cuff/boot follows,
 // the far leg counterbalances a little later, and the chest/face settle.
struct StepBeat {
 static constexpr int duration=4600;
 int near{},far{},nearAnkle{},farAnkle{},lean{},gaze{},pout{},joy{},hair{},settle{};
 static StepBeat at(int t){
  StepBeat p{};
  if(t<0||t>=duration)return p;
  auto arc=[](int t,int start,int rise,int end,int fall){return small(ease(t-start,rise),ease(end-t,fall));};
  int a=arc(t,280,750,1900,650),b=arc(t,1930,530,3330,610);
  int f=arc(t,445,770,2040,700),g=arc(t,2110,570,3490,660);
  p.near=-a*255/1024-b*205/1024+peak(t-3350,810)*43/1024;
  p.far=-f*124/1024-g*94/1024+peak(t-3540,700)*24/1024;
  p.nearAnkle=-peak(t-720,1050)/12-peak(t-2240,790)/17+peak(t-3370,810)/26;
  p.farAnkle=-peak(t-930,970)/24-peak(t-2410,740)/34;
  p.lean=arc(t,20,725,3720,840)+peak(t-2000,850)/5;
  p.gaze=arc(t,25,410,1450,410);
  p.pout=peak(t-70,970);
  p.joy=arc(t,1260,340,3710,680);
  p.hair=peak(t-260,1260)-peak(t-3270,940)/2;
  p.settle=peak(t-3590,940);
  return p;
 }
};
struct ResponseMotion {
 Contact press;
 Q reachAt{};
 bool reaching(Q t)const{return reachAt&&t>=reachAt&&t-reachAt<3900;}
 Q stepAt,stepReady;
 bool stepping(Q t)const{return stepAt&&t>=stepAt&&t-stepAt<StepBeat::duration;}
 StepBeat stepBeat(Q t)const{return travelSeat?travelLegs:(stepping(t)?StepBeat::at(int(t-stepAt)):StepBeat{});}
 bool beginStep(Q t){
  if(stepping(t)||t<stepReady)return false;
  finishLife();finishStretch();finishGreeting();dismissOffer();
  stepAt=t;stepReady=t+14000;return true;
 }
 void finishStep(){stepAt=0;}
 Q lifeAt,lifeReady;
 bool living(Q t)const{return lifeAt&&t>=lifeAt&&t-lifeAt<LifeBeat::duration;}
 LifeBeat life(Q t)const{return living(t)?LifeBeat::at(int(t-lifeAt)):LifeBeat{};}
 bool beginLife(Q t){
  if(living(t)||t<lifeReady)return false;
  finishStep();finishStretch();finishGreeting();dismissOffer();
  lifeAt=t;lifeReady=t+14000;return true;
 }
 void finishLife(){lifeAt=0;}
 // The gesture clock stops at the apex. The second clock keeps the
 // wrist, butterfly wings and orbit moving while the button is held.
 Q snowAt,handAt,skyAt;
 Q stretchAt,stretchReady;
 int stretchSide,stretchSuit;
 bool stretching(Q t)const{return stretchAt&&t>=stretchAt&&t-stretchAt<StretchPose::duration;}
 // Temporary directed launch/seat landing channels use the same validated
 // limb and body renderer. They are independent of the clickable wing
 // stretch timer, so they cannot accidentally reward that interaction.
 bool travelSeat{};StretchPose travelPose{};StepBeat travelLegs{};
 StretchPose stretch(Q t)const{return travelSeat?travelPose:(stretching(t)?StretchPose::at(int(t-stretchAt),stretchSide):StretchPose{});}
 bool beginStretch(Q t,int side,int suit){
  if(stretching(t)||t<stretchReady)return false;
  finishStep();finishLife();finishGreeting();dismissOffer();stretchAt=t;stretchSide=side?1:0;stretchSuit=suit;stretchReady=t+10000;
  return true;
 }
 void finishStretch(){stretchAt=0;}
 Q greetAt,greetReady,greetAway,greetContact;
 int greetSuit,greetX,greetY,greetRadius;bool greetPress;
 static constexpr int greetLength=2840;
 int greetingLength()const{return greetSuit==0?LifeBeat::waveDuration:greetLength;}
 bool greeting(Q t)const{return greetAt&&t>=greetAt&&t-greetAt<Q(greetingLength());}
 LifeBeat meshBeat(Q t)const{
  if(greetSuit==0&&greeting(t)){
   int age=greetContact&&t>=greetContact?int(small<Q>(t-greetContact,1400)):1400;
   return LifeBeat::greeting(int(t-greetAt),age);
  }
  return life(t);
 }
 void waveHello(Q t,int suit){finishStep();finishLife();finishStretch();dismissOffer();greetAt=t;greetSuit=suit;greetReady=t+90000;greetAway=0;greetContact=0;greetRadius=0;greetPress=false;}
 void finishGreeting(){greetAt=greetContact=0;greetRadius=0;}
 bool greetingHit(Q t,int x,int y)const{
  if(!greeting(t)||!greetRadius)return false;
  int dx=x-greetX,dy=y-greetY;
  if(dx>greetRadius||dx<-greetRadius||dy>greetRadius||dy<-greetRadius)return false;
  return (dx*dx+dy*dy)<=greetRadius*greetRadius;
 }
 int greetingImpact(Q t)const{return greetContact&&t>=greetContact?int(small<Q>(t-greetContact,430)):430;}
 // A returning pointer may earn a greeting, but never a repetitive loop
 // while the user is working near the pet. No pointer trajectory stored.
 bool returnGreeting(Q t,bool near,bool enabled){
  if(!enabled){greetAway=0;return false;}
  if(!near){if(!greetAway)greetAway=t;return false;}
  bool arrived=greetAway&&t-greetAway>=45000&&t>=greetReady;
  greetAway=0;return arrived;
 }
 bool offering;
 int sleeve;
 static constexpr int apex=1040;
 bool onHand()const{
  return press.spot==Body&&press.x>=178&&press.x<=394&&press.y>=430&&press.y<=505;
 }
 void offer(Q t,int suit,bool hold){
  finishStep();finishLife();finishStretch();finishGreeting();skyAt=snowAt=t;offering=hold;sleeve=suit;
 }
 void dismissOffer(){snowAt=skyAt=0;offering=false;}
 void letGo(Q t){
  if(offering&&t>=snowAt+apex)snowAt=t-apex;
  offering=false;
 }
 bool snowing(Q t)const{return snowAt&&t>=snowAt&&(offering||t-snowAt<SnowPose::duration);}
 int progress(Q t)const{return int(small<Q>(t-snowAt,offering?apex:SnowPose::duration));}
 Petting petting;
 OrbitGesture orbit;Q cometAt;bool reward;
 void light(Q t,bool goal){cometAt=t;reward=goal;}
 int gleam(Q t)const{return cometAt&&t>=cometAt?int(small<Q>(t-cometAt,2400)):2400;}
 int neckX,neckY,settle;
 Q releaseAt,awayAt;
 int lookX,lookY,dragRatio,swing,speed,fromX,fromY;
 int dragY,liftY,speedY,residue;
 Q trackingUntil;
 Q lastStep,hoverStart,winkStart,burstTime,ready;
 bool captured;
 void hold(int dx,int dy=0,int size=386){
  captured=true;
  int unit=big(size,180);
  dragRatio=limit(dragRatio-limit(dx,-unit,unit)*6000/unit,-1000,1000);
  dragY=limit(dragY-limit(dy,-unit,unit)*4800/unit,-940,940);
 }
 void drop(Q t=0){
  if(!captured)return;
  releaseAt=t?t:lastStep;captured=false;
  speed=-swing/7;speedY=-liftY/7;dragRatio=dragY=0;
 }
 void reset(){*this={};}
 void step(Q time,int x,int y,int size,bool follow,bool forehead){
  int dt=lastStep?int(small<Q>(time-lastStep,220)):40;lastStep=time;
  int wantX=0,wantY=0;
  if(follow&&!captured&&x>-2*size&&x<2*size&&y>-2*size&&y<2*size){
   wantX=limit(1800*x/size,-1024,1024);wantY=limit(1800*y/size,-900,900);
  }
  bool away=follow&&!captured&&!forehead&&(x>=2*size||x<= -2*size||y>=2*size||y<= -2*size);
  if(!away)awayAt=0;
  else if(!awayAt)awayAt=time;
  if(away&&time-awayAt>=2100){
   // A short glance to the side, then a second, smaller refixation.
   int phase=int((time-awayAt)%11830);
   int amount=peak(phase-2610,1520)-peak(phase-7770,1170);
   if(amount){wantX=amount*5/9;wantY=amount/5;}
  }
  if(follow&&forehead&&!captured&&!petting.steps){
   if(!hoverStart)hoverStart=time;
   if(time-hoverStart>=1050&&time>=ready){winkStart=time;ready=time+12500;hoverStart=time;}
  }else hoverStart=0;
  // Fast eyes, slower neck. Neither filter depends on a fixed render rate.
  if(follow&&(wantX-lookX>105||wantX-lookX< -105||wantY-lookY>105||wantY-lookY< -105))trackingUntil=time+240;
  int weight=dt>=148?256:256*dt/(dt+39);
  lookX+=(wantX-lookX)*weight/256;lookY+=(wantY-lookY)*weight/256;
  if(time<ready&&time-winkStart<330)lookX=lookY=0;
  neckX+=(lookX-neckX)*dt/(dt+128);
  neckY+=(lookY-neckY)*dt/(dt+128);
  if(!lookX&&neckX<5&&neckX>-5)neckX=0;
  if(!lookY&&neckY<5&&neckY>-5)neckY=0;
  int relax=petting.nest(time);
  if(relax){lookX=lookX*(1024-relax)/1024;lookY=lookY*(1024-relax)/1024;}
  int age=releaseAt&&time>=releaseAt?int(small<Q>(time-releaseAt,520)):520;
  settle=captured?0:(peak(age,180)-peak(age-162,300)/3);
  // Fixed integration interval, even when redraws arrive at 1 or 31 ms.
  // Don't accelerate a spring by counting a burst of pointer messages.
  residue+=dt;
  for(;residue>=16;residue-=16){
   int target=captured?dragRatio:0;
   speed+=(target-swing)/16;speed=speed*(captured?71:80)/100;
   swing=limit(swing+speed,-1024,1024);
   speedY+=((captured?dragY:0)-liftY)/13;speedY=speedY*(captured?68:78)/100;
   liftY=limit(liftY+speedY,-1024,1024);
   if(captured){dragRatio=dragRatio*92/100;dragY=dragY*90/100;}
  }
  if(!captured&&liftY>=-16&&liftY<=16&&speedY==0)liftY=0;
  if(!captured&&swing>=-16&&swing<=16&&speed==0)swing=0;
 }
 int wink(Q t)const{
  if(!winkStart||t-winkStart>=370)return 0;
  int age=int(t-winkStart);
  return small(ease(age,94),ease(370-age,165))/4;
 }
 void flash(int x,int y,Q t){fromX=x;fromY=y;burstTime=t;}
};
inline void sparkle(U& dst,U color,U alpha){
 if(!alpha)return;
 // One rounding rule for coverage and channels, including highlights on clear pixels.
 U result=0;
 for(int shift=0;shift<=24;shift+=8){
  U front=(color>>shift)&255,behind=(dst>>shift)&255;
  result|=((front*alpha+behind*(255-alpha)+127)/255)<<shift;
 }
 dst=result;
}
inline void stars(U* dst,int pitch,int height,int h,int framePad,const ResponseMotion& fx,Q now){
 if(!fx.burstTime||now-fx.burstTime>700)return;
 int t=int(now-fx.burstTime);
 const int vx[]={-39,-22,5,34,40,-14},vy[]={-10,-48,-33,-39,1,9};
 for(int b=0;b<6;b++){
  int u=t-b*17;if(u<0||u>=610)continue;
  int d=1000-(610-u)*(610-u)/375;
  int px=fx.fromX+vx[b]*d*h/386000;
  int py=fx.fromY+vy[b]*d*h/386000-u*h/15300;
  int power=limit(small(u*6,(610-u)/2),0,240);
  int radius=big(2,(6+(b%3)*2)*h/386);
  if(px<-radius||py<-radius||px>=pitch+radius||py>=height+radius)continue;
  for(int y=big(1,py-radius);y<=small(height-2,py+radius);y++)
   for(int x=big(1,px-radius);x<=small(pitch-2,px+radius);x++){
    int a=x-px,b1=y-py;if(a<0)a=-a;if(b1<0)b1=-b1;
    int k=limit((radius*radius-a*a-b1*b1-a*b1*16)*power/(radius*radius),0,255);
    if(k>20)sparkle(dst[y*pitch+x],(b%2)?0xffffedc0:0xffe9dbff,k);
   }
 }
}
