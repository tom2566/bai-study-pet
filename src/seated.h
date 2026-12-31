#pragma once
// Points in reference drawing coordinates. Distances are measured inwards
// from each wing tip, so either wing can lead and the other can follow.
struct SeatedWing {
 int cosine,sine,inverseSpan,outerCosine,outerSine,articulated;
 void set(int bend,const StretchPose::WingTrack& stretch){
  int angle=limit(bend,-42,435);
  articulated=stretch.mix;
  if(articulated)angle=limit(angle+stretch.root,-205,760);
  SnowPose::rotation(angle,cosine,sine);
  SnowPose::rotation(limit(angle+stretch.distal,-205,840),outerCosine,outerSine);
  // During the deliberate stretch the outer span opens wider than a
  // usual small flap. Folding still narrows it to keep the membrane
  // anatomical and clear of the foreground hair.
  inverseSpan=1024+big(angle,0)*72/100;
  if(articulated){
   int target=1024+stretch.fold*265/1024+big(angle,0)*18/100;
   inverseSpan+=(target-inverseSpan)*articulated/1024;
  }
 }
 static int mask(int x,int y,bool right){
  int d=right?1055-x:x;
  if(d>=321||y<368||y>718)return 0;
  // Trace the inside of each membrane. The ribbon on the right and
  // the loose hair below the left wing are separate foreground shapes.
  int root=right?276-limit(y-389,0,56)*3/5-limit(y-478,0,115)*42/100:
                 314-limit(y-389,0,46)*67/100-limit(y-501,0,98)*91/100;
  int bottom=right?big(682,758-d*11/10):711-limit(d-70,0,56)*6/5-limit(d-126,0,62)*3/5;
  int edge=small(small(root-d,bottom-y),y-375);
  return limit(edge*24,0,256);
 }
 int wingMask(int x,int y,bool right)const{
  int m=mask(x,y,right);
  if(!articulated||!right||x<875)return m;
  // The tail arches immediately beneath the right membrane. Its tip
  // is foreground, never part of a distal wing patch. Cap the source
  // mask below the actual separation curve, including the old pose.
  int boundary=687+big(x-920,0)*43/100;
  return small(m,limit((boundary-y)*32,0,256));
 }
 template<class Surface>
 U layer(const Surface& f,const U* src,U v,int sx,int sy,bool right)const{
  int x=(sx+128)*1055/f.w,y=(sy+128)*1491/f.h;
  int old=wingMask(x/256,y/256,right);
  int root=(right?803:284)*256;
  int a=right?x-root:root-x,b=y-510*256;
  if(a< -42*256)return v;
  // Rigid hinge under the hair. Bind the innermost strip at the shoulder.
  int pin=ease(a/256+10,128);
  // A root hinge and a second compliant distal section form the
  // curved stretch. Tip lag is evaluated at the same point as the
  // inverse mapping, so it does not detach at the elbow.
  int c=cosine,s=sine;
  if(articulated){
   int distal=ease(a/256-52,155);
   c+=(outerCosine-c)*distal/1024;
   s+=(outerSine-s)*distal/1024;
  }
  int u=(c*a-s*b)/1024*inverseSpan/1024;
  int z=(s*a+c*b)/1024;
  int xx=x+(right?1:-1)*((u-a)*pin/1024);
  int yy=y+(z-b)*pin/1024;
  int moved=wingMask(xx/256,yy/256,right);
  if(!old&&!moved)return v;
  if(!pin)return v;
  U wing=moved?f.sample(src,xx*f.w/1055-128,yy*f.h/1491-128):0;
  // The occluding hair stays in front even when the membrane folds in.
  int cover=old?old:(v>>24?0:moved);
  if(!cover)return v;
  if(moved<cover){
   // Fade into the same membrane at the pinned root, not empty space.
   int back=limit(108-a/256,0,60)*limit(607-y/256,0,48)/48;
   wing=mix(mix(0,v,back*256/60),wing,moved*256/cover);
  }
  return mix(v,wing,cover);
 }
};
struct SeatMotion {
 SeatedWing wings[2];
 int kick,heel,lean,locks;
 void set(Q now,const ResponseMotion& fx,const TouchPose& touch,const SnowPose* snow){
  StretchPose stretch=fx.stretch(now);
  StepBeat step=fx.stepBeat(now);
  int beat=snow?snow->t:3000;
  int hello=fx.greeting(now)?int(now-fx.greetAt):3000;
  int helloLift=peak(hello-95,1020),helloRest=peak(hello-1920,825);
  int helloSway=cycle(Q(big(0,hello-640)),735)*small(ease(hello-600,280),ease(2400-hello,440))/1024;
  int contact=fx.press.elapsed(now);
  int head=touch.dip;
  int impulse=peak(beat-216,1010)+peak(beat-1160,740);
  int flick=fx.press.spot==Tail?peak(contact,540):0;
  int tapBeat=fx.press.spot==Wing?peak(contact-58,614):0;
  int rock=fx.petting.nest(now);
  lean=(head*3+rock*2-impulse*2)/4+helloLift/4-helloRest/8+helloSway/12;
  lean+=stretch.gather/5-stretch.reach/3+stretch.settle/12+step.lean/7-step.settle/12;
  locks=impulse+flick+head/2+fx.swing+tapBeat+helloLift/2+helloRest/3+helloSway/2+stretch.hair*2+step.hair;
  for(int i=0;i<2;i++){
   int side=i?1:-1;
   int phase=beat-i*76;
   int beatLift=peak(phase-148,1030)*35/100+peak(phase-1140,792)*43/100;
   int ripple=peak(int((now+1250-i*111)%13820),2230);
   int tap=0;
   if(fx.press.spot==Wing){
    bool near=side==touch.side;
    int t=contact-(near?0:88);
    tap=(peak(t,442)-peak(t-376,324)/4+peak(t-550,428)/3)*(near?43:24)/100;
   }
   int flutter=cycle(now+145-i*89,5260)/23+44+ripple/7;
   wings[i].set(flutter+beatLift+tap+rock/7+flick/5+head/11+fx.liftY/10+helloLift/(i?11:6)+helloRest/12+helloSway/16+step.lean/(i?24:13)+step.settle/22,stretch.wing[i]);
  }
  // Knee takes the weight first. Boot follows, then moves past rest once.
  kick=cycle(now+615,4320)/42+cycle(now+2030,7350)/98+
       peak(beat-221,936)/9-peak(beat-1020,955)/14+peak(beat-1720,532)/36+
       (head+flick+rock+tapBeat)/20+fx.swing/16-fx.settle/25+helloLift/25-helloRest/29;
  heel=cycle(now+364,4320)/47+peak(beat-412,752)/13-peak(beat-1215,720)/15+fx.swing/20;
  kick+=stretch.gather/30-stretch.reach/23+stretch.settle/47;
  heel+=stretch.gather/36-stretch.reach/30;
 }
};
