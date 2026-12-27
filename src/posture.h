#pragma once
// Seated chain, from the planted pelvis through the ribs to the neck.
// Angles in 1/1024 rad, lengths in the 1055 x 1491 drawing. The clock
// drives all tracks, including the return, so skipped paints don't add drift.
struct Posture {
 int lumbar{},thorax{},neck{},down{},follow{};
 static int wave(int t){
  // Shift away to make space, then bring the shoulder toward the visitor.
  int reach=small(ease(t-210,535),ease(2620-t,650));
  int pulse=cycle(Q(big(0,t-660)),735)*small(ease(t-670,245),ease(2180-t,286))/1024;
  return peak(t,430)/2-reach+pulse/4+peak(t-2310,400)/4;
 }
 static int offer(int t){
  return peak(t,320)/3-small(ease(t-140,544),ease(1750-t,510))
         +peak(t-1280,746)*2/3-peak(t-1910,280)/6;
 }
 void set(Q time,const ResponseMotion& fx,const SnowPose* snow,const GreetingPose* hand){
  int a=hand?hand->t:4000,b=snow?snow->t:4000;
  int pressure=fx.press.sample(time).dip;
  int rest=fx.petting.nest(time);
  int hit=hand?fx.greetingImpact(time):430;
  int recoil=peak(hit-22,198)-peak(hit-184,236)/3;
  int start=wave(a)+offer(b)*2/3;
  int chest=wave(a-68)+offer(b-56)*2/3;
  int late=wave(a-123)+offer(b-106)*2/3;
  int idle=cycle(time+841,7610)+cycle(time+3123,11730)/2;
  lumbar=limit(idle/166+start/25+recoil/37-rest/60,-55,55);
  thorax=limit(chest/30+recoil/46+cycle(time+460,7610)/202-pressure/76,-53,53);
  // Counter-rotate to keep the face directed at the viewer.
  neck=limit(-late/19+peak(a-960,910)/29+pressure/57-recoil/44,-90,90);
  down=peak(a,480)*6/1024+peak(a-975,895)*13/1024+
       peak(a-2090,590)*7/1024+pressure/147+rest/157+
       peak(b-170,1070)*8/1024-peak(b-1210,700)*5/1024-recoil/120;
  follow=late-start+recoil/2;
  StretchPose stretch=fx.stretch(time);
  // Plant the seated pelvis, gather the shoulder slightly forward,
  // lift the rib cage, and let the neck counter-rotate a beat later.
  lumbar=limit(lumbar+stretch.gather/39-stretch.reach/34,-75,75);
  thorax=limit(thorax+stretch.gather/32-stretch.reach/21,-86,86);
  neck=limit(neck-stretch.gather/40+stretch.head/20,-112,112);
  down+=stretch.gather/61-stretch.reach/35+stretch.settle/90;
  follow+=stretch.hair/2;
  LifeBeat life=fx.meshBeat(time);
  // The body inclines a few degrees from its pinned pelvis before the
  // forearm emerges. Chest leads, neck follows, and the free hair comes
  // back last. No lower-body source swap.
  lumbar=limit(lumbar-life.lean/(life.wave?17:22)+life.settle/48+life.contact/35,-84,84);
  thorax=limit(thorax-life.lean/(life.wave?13:15)+life.contact/27,-96,96);
  neck=limit(neck+life.lean/(life.wave?17:22)+life.gaze/43-life.contact/40,-110,110);
  down+=life.lean/(life.wave?34:47)-life.settle/72-life.contact/90;
  follow+=life.hair/3;
  StepBeat step=fx.stepBeat(time);
  // Counterbalance the kicking legs around the planted seated pelvis.
  // Waist turns first, shoulder follows, the face looks down then back.
  if(fx.stepping(time)){
  lumbar=limit(lumbar+step.lean/14-step.settle/41,-100,100);
  thorax=limit(thorax+step.lean/21-step.settle/47,-115,115);
  neck=limit(neck-step.lean/13+step.gaze/31,-125,125);
  down+=step.gaze/28-step.joy/65+step.settle/75;
  follow+=step.hair/2;
  }
 }
 // The reading gaze leads the sternum across the spread. For a sip,
 // both arms and the rim travel together before the chin dips.
 void study(Q age,bool book,int sip){
  if(book){
   int t=int(age%8100);
   int cross=small(ease(t-790,2600),ease(7010-t,1070));
   int settle=peak(t-155,2020),lookUp=peak(t-3750,2140);
   lumbar=(cross-450)/32+lookUp/84;
   thorax=(cross-512)/26-settle/95;
   neck=peak(t-2570,2210)/26-lookUp/20;
   down=settle/79+peak(t-6180,1690)/100-lookUp/51;
   follow=cycle(age+1720,8100)/2;
  }else{
   int t=int(age%8250);
   int lean=small(ease(t-215,1080),ease(3900-t,1460));
   int swallow=peak(t-1770,870);
   lumbar=-lean/48+peak(t-3110,1300)/88;
   thorax=-lean/61+swallow/92;
   neck=sip/21-swallow/29;
   down=lean/106-swallow/82;
   follow=lean-sip;
  }
 }
 // Per-scanline inverse transform. Blend at joints, keeping the face rigid
 // and ending all influence above the seated contact surface.
 struct Row {
  int dx{},dy{},sinA{},cosDelta{};
  void add(int x,int y,int px,int py,int ang,int travel){
   int c,s;SnowPose::rotation(ang,c,s);
   int u=x-px,v=y-py;
   dx+=((c-1024)*u+s*v)/1024;
   dy+=((c-1024)*v-s*u)/1024-travel;
   sinA+=s;cosDelta+=c-1024;
  }
  void map(int x,int& sx,int& sy)const{
   sx+=dx+cosDelta*x/4;
   sy+=dy-sinA*x/4;
  }
 };
 // Separate arm parent. Inheriting the per-row neck field would bend
 // the palm when it travels in front of the cheek. Attach the elbow
 // to the ribs and use one rigid transform along the whole forearm.
 struct Arm {
  int x,y,dx,dy,c,s;
  template<class Limb> void bind(const Posture& pose,const Limb& hand){
   x=hand.elx;y=hand.ely;
   Row anchor=pose.at(y/256,1491,1055);
   dx=dy=0;
   anchor.map(x/256-527,dx,dy);
   SnowPose::rotation(pose.lumbar+pose.thorax/2,c,s);
  }
  Pt local(int u,int v)const{
   int a=u-x+dx,b=v-y+dy;
   return {x+(a*c+b*s)/1024,y+(b*c-a*s)/1024};
  }
  Pt screen(Pt p)const{
   int a=p.x-x,b=p.y-y;
   return {x-dx+(a*c-b*s)/1024,y-dy+(b*c+a*s)/1024};
  }
 };
 Row at(int y,int h,int w)const{
  Row r{};
  int v=y*1491/h;
  if(v>=790)return r;
  int back=ease(790-v,218),shoulder=ease(622-v,162),head=ease(468-v,92);
  int x=w/2*256,z=y*256;
  r.add(x,z,w*132,h*130,lumbar*back/1024,down*h*back/5964);
  r.add(x,z,w*133,h*96,thorax*shoulder/1024,0);
  r.add(x,z,w*130,h*72,neck*head/1024,0);
  return r;
 }
};
