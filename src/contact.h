#pragma once
// Times are milliseconds on the app's monotonic clock. All amplitudes are
// in 1/1024 units. The model stores one local hit point, never a cursor trail.
struct TouchPose {
 int dip,tilt,wing,tail,side,eyes,warmth;
};
struct Contact {
 static constexpr int sootheAt=460;
 Q start,up;
 Spot spot;
 int x,y; // in thousandths of the visible frame
 bool cuddle;
 void cancel(){*this={};}
 void down(Q t,Spot part,int u,int v,bool resting){
  start=t;up=0;spot=part;x=limit(u,0,1000);y=limit(v,0,1000);
  cuddle=resting&&spot==Head;
 }
 bool active(Q t)const{return start&&t>=start&&(!up||t-up<860);}
 bool held(Q t)const{return active(t)&&!up;}
 int elapsed(Q t)const{return active(t)?int(small<Q>(t-start,10000)):10000;}
 bool release(Q t){
  if(!held(t))return false;
  up=t;
  return cuddle&&t-start>=sootheAt;
 }
 int echo(Q t)const{
  if(!active(t)||t-start<68||spot!=Wing)return 0;
  Contact past=*this;
  if(up&&t-68<up)past.up=0;
  return past.sample(t-68).wing;
 }
 TouchPose sample(Q t)const{
  TouchPose r{};
  if(!active(t))return r;
  int a=elapsed(t),dt=up?int(t-up):0;
  int contact=180+ease(a,106)*844/1024;
  int push=contact;
  // A short tap continues through contact even when both messages arrived
  // within one timer interval. Long holds relax from their actual pressure.
  if(up){
   int until=int(small<Q>(up-start,106));
   int lag=106-until;
   push=contact*(1024-ease(dt-lag,198))/1024;
   push-=peak(dt-lag-92,264)*3/10;
   push+=peak(dt-lag-309,240)/14;
  }
  int side=x<463?-1:1;r.side=side;
  int pulse=up?peak(dt,216)-peak(dt-165,306)/2+peak(dt-411,265)/6:0;
  if(spot==Head){
   int heldFor=up?int(small<Q>(up-start,sootheAt)):a;
   int relax=cuddle?ease(heldFor-168,sootheAt-168):0;
   if(up)relax=relax*ease(342-dt,320)/1024;
   r.dip=push+relax/2;
   r.tilt=limit(x-465,-170,170)*(push+relax)/208;
   r.eyes=relax/4;
   r.warmth=big(0,push/2+relax/2);
  }else if(spot==Horn){
   r.dip=-push/2;r.tilt=-side*(push-pulse*2/3);
   r.wing=pulse/3;
  }else if(spot==Wing){
   r.wing=push-pulse*3/2;r.tilt=-side*push/4;
  }else if(spot==Tail){
   r.tail=push-pulse*7/4;r.tilt=push/4;
  }else r.dip=push/3;
  return r;
 }
};
