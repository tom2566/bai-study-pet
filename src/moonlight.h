#pragma once
// P23. Coordinates in the 1024 x 1536 portrait's rest space. The shoulder
// blades and the sacrum carry independent textured membranes and a spine.
// All vertices keep their UV through the complete arc, including touchdown.
#ifdef BAI_STAR_GPU
#include "star_gpu.h"
#endif
namespace moon {
struct V {
 float x,y;
 V operator+(V b)const{return {x+b.x,y+b.y};}
 V operator-(V b)const{return {x-b.x,y-b.y};}
 V operator*(float k)const{return {x*k,y*k};}
};
inline float fade(float v,float lo,float hi){
 float q=limit((v-lo)/(hi-lo),0.f,1.f);return q*q*(3-2*q);
}
inline float envelope(float t,float a,float b,float c,float d){return fade(t,a,b)*(1-fade(t,c,d));}
inline float osc(float t,float period){
 int i=int(t);i=i%int(period);if(i<0)i+=int(period);return cycle(i,int(period))/1024.f;
}
inline V turn(V d,float a){
 // Joint angles stay below one radian.
 float q=a*a,s=a*(1-q*(1.f/6-q/120)),c=1-q*(.5f-q/24);
 return {c*d.x-s*d.y,s*d.x+c*d.y};
}
inline V swing(V pt,V joint,float angle){return turn(pt-joint,angle)-(pt-joint);}
struct Texture {
 U* p;int w,h;float ratio;
 // Conservative 32-texel occupancy. Empty mesh cells never enter the
 // scan converter. Include the bilinear footprint on all four edges.
 Q rows[64];bool indexed;
 void indexCoverage(){
  if(w>2016||h>2016)return;
  for(auto& row:rows)row=0;
  for(int y=0;y<h;++y)for(int x=0;x<w;x+=32){
   for(int i=x;i<small(x+32,w);++i)if(p[y*w+i]){
    rows[y>>5]|=Q(1)<<(x>>5);break;
   }
  }
  indexed=true;
 }
 bool empty(V a,V b)const{
  if(!indexed)return false;
  int l=big(0,int(a.x*ratio)-2)>>5,r=small(w-1,int(b.x*ratio)+2)>>5;
  Q mask=((Q(1)<<(r+1))-1)&(~Q(0)<<l);
  int y=big(0,int(a.y*ratio)-2)>>5,end=small(h-1,int(b.y*ratio)+2)>>5;
  for(;y<=end;++y)if(rows[y]&mask)return false;
  return true;
 }
 void clear(){release(p);p=nullptr;indexed=false;}
 bool load(int id,int width,int height,int divisor){
  w=width/divisor;h=height/divisor;ratio=1.f/divisor;
  p=decodeAt(id,w,h);if(!p)return false;
  normalizeAlpha(p,w*h);
  for(int k=0;k<w*h;k++)if((p[k]>>24)<10)p[k]=0;
  return true;
 }
 U pixel(float u,float v)const{
  int x=int((u*ratio-.5f)*256),y=int((v*ratio-.5f)*256);
  if(x<0||y<0||x>=((w-1)<<8)||y>=((h-1)<<8))return 0;
  const U* r=p+(y>>8)*w+(x>>8);
  if(!(r[0]|r[1]|r[w]|r[w+1]))return 0;
  return mix(mix(r[0],r[1],x&255),mix(r[w],r[w+1],x&255),y&255);
 }
};
struct Node {V pos,uv;};
struct Canvas {
 U* pixels;int w,h;float scale;
#ifdef BAI_STAR_GPU
 bool gpu=false;
#endif
 V screen(V p)const{return {(p.x-505)*scale+w*.5f,(p.y-735)*scale+h*.5f};}
 static int edge(float a){int i=int(a);return i+(i<a);}
 // Half-open spans put each shared pixel on one triangle, including on
 // translucent wing edges. Interpolate texture coordinates along the row.
 void tri(const Texture& tex,Node a,Node b,Node c){
  if(a.pos.y>b.pos.y){Node tmp=a;a=b;b=tmp;}
  if(b.pos.y>c.pos.y){Node tmp=b;b=c;c=tmp;}
  if(a.pos.y>b.pos.y){Node tmp=a;a=b;b=tmp;}
  V ab=b.pos-a.pos,ac=c.pos-a.pos,bc=c.pos-b.pos;
  float det=ab.x*ac.y-ac.x*ab.y;
  if(det<.001f&&det>-.001f)return;
  V da=b.uv-a.uv,db=c.uv-a.uv;
  V step=(da*ac.y-db*ab.y)*(1/det);
  int y0=big(1,edge(a.pos.y-.5f)),y1=small(h-1,edge(c.pos.y-.5f));
  for(int y=y0;y<y1;y++){
   float z=y+.5f,r=(z-a.pos.y)/ac.y;
   float l=a.pos.x+ac.x*r;
   float end=z<b.pos.y?a.pos.x+ab.x*((z-a.pos.y)/ab.y):b.pos.x+bc.x*((z-b.pos.y)/bc.y);
   int first=big(1,edge(small(l,end)-.5f)),last=small(w-1,edge(big(l,end)-.5f));
   V uv=a.uv+db*r+step*(first+.5f-l);
   U* row=pixels+y*w;
   for(int x=first;x<last;x++,uv=uv+step){
    U color=tex.pixel(uv.x,uv.y);
    if(color)row[x]=overPM(color,row[x]);
   }
  }
 }
 template<class Transform>
 void layer(const Texture& tex,int cols,int rows,int top,int bottom,int width,Transform project){
#ifdef BAI_STAR_GPU
  if(gpu){
   star_gpu::Vertex* dst=star_gpu::map(cols,rows);
   if(!dst)return;
   for(int j=0;j<=rows;++j)for(int i=0;i<=cols;++i){
    V uv{float(width*i)/cols,top+float((bottom-top)*j)/rows};
    V q=screen(project(uv));
    *dst++={q.x*2/w-1,1-q.y*2/h,uv.x*tex.ratio/tex.w,uv.y*tex.ratio/tex.h};
   }
   star_gpu::draw(tex.p,tex.w,tex.h);
   return;
  }
#endif
  Node strip[2][49];
  for(int j=0;j<=rows;++j){
   Node* row=strip[j&1];Node* prev=strip[1-(j&1)];
   for(int i=0;i<=cols;++i){
    V uv{float(width*i)/cols,top+float((bottom-top)*j)/rows};
    row[i]={screen(project(uv)),uv};
    if(i&&j&&!tex.empty(prev[i-1].uv,uv)){tri(tex,prev[i-1],prev[i],row[i]);tri(tex,prev[i-1],row[i],row[i-1]);}
   }
  }
 }
};
struct Pose {
 float t,beat,lift,catching,nod,wind,kick,reach,breathe,pat,bank,up,across,blink,flap,gazeX,gazeY;
 void sample(float clock,float time,float touch){
  t=clock;beat=time;
  float crouch=envelope(time,280,700,715,1050),land=envelope(time,4110,4510,4540,5000);
  lift=envelope(time,730,1550,3510,4500);
  catching=envelope(time,30,585,1820,2450)+envelope(time,3300,4020,4350,5020);
  pat=envelope(touch,0,240,500,1040);
  breathe=osc(t,3580);
  wind=envelope(time,810,1730,3840,5000);
  flap=envelope(time,420,860,4110,4810)*osc(time-680,865);
  kick=envelope(time,810,1600,3640,4650);
  reach=.55f*catching+.72f*lift+.16f*osc(t-170,2600);
  nod=.084f*crouch-.103f*lift+.09f*land+.14f*pat+.023f*osc(t-210,3580);
  bank=-.102f*lift+.045f*wind*osc(time,2460)+.025f*pat;
  up=57*crouch+67*land-42*lift+14*flap+9*breathe-12*envelope(time,4540,4870,4880,5360);
  across=envelope(time,800,2600,2670,4520);
  float b=float(int(t)%4170);
  blink=big(envelope(b,182,260,291,420),big(envelope(time,4280,4360,4470,4600),envelope(touch,54,189,480,695)));
 }
 V core(V p)const{return p+swing(p,{554,742},bank)+V{0,up};}
 V body(V p)const{
  float x=p.x,y=p.y;
  // Above the cuff the old arm weights crossed the left horn. When
  // lifting the palm they inverted triangles around the hairline.
  float shoulder=fade(y,365,542);
  float sleeve=(1-fade(x,219+50*shoulder,319+119*shoulder))*envelope(y,260,344,605,726);
  float head=(1-fade(y,308,469))*fade(x,206+71*shoulder,313+104*shoulder)*(1-fade(x,712,905));
  float hair=fade(x,687,970)*envelope(y,171,377,831,953);
  // Both lower legs are separate layers. No leg weights on skirt UVs.
  // Pleats are anchored at the hips. Delay the outside hem in flight
  // without dragging the middle of the ruffle through either knee.
  float hem=fade(y,741,1192)*(.33f+.67f*big(1-fade(x,225,425),fade(x,545,808)));
  // The skull leads the gaze, without scaling the eyes or the lower jaw.
  V shift=swing(p,{552,366},nod+.091f*gazeX)*head;
  shift=shift+V{10*gazeX,12*gazeY}*head;
  shift=shift+swing(p,{311,563},.34f*reach)*sleeve;
  shift=shift+swing(p,{205,402},.10f*catching)*(sleeve*(1-fade(x,185,260)));
  shift=shift+V{-7*breathe,-12*breathe-17*lift+19*pat}*(1-fade(y,375,780));
  shift=shift+V{24*wind+12*osc(t-y*.48f,2510),34*wind+22*osc(t-1.08f*x-y*.41f,2210)+21*flap}*hair;
  shift=shift+V{13*osc(t-x*.73f,2410)+wind*16,13*osc(t-x*.52f,2010)-20*wind+11*flap}*hem;
  return core(p+shift);
 }
 V wing(V uv,int side)const{
  float s=fade(uv.x,80,1220);
  V root=body({side>0?645.f:470.f,502});
  float spread=.55f+.16f*wind+.038f*osc(t,3500);
  float flex=envelope(beat,380,740,4050,4900);
  float phase=osc(beat-612-131*s,865)*flex;
  float angle=.16f+.081f*osc(t-200*s,3220)+.36f*phase-.115f*wind;
  V d={(uv.x-98)*spread,(uv.y-591)*(.57f+.072f*wind)};
  // Fold at the carpal joint, then pitch the membrane in depth.
  d=d+swing(d,{207, -173},(.118f*phase+.05f*osc(t-420,3220))*fade(uv.x,415,750));
  // A membrane follows the spar, with less lag on the leading edge.
  float web=fade(uv.y+uv.x*.34f,405,744)*fade(uv.x,142,690);
  d.y+=web*flex*(29*osc(beat-752-156*s,865)-20*phase);
  d=turn(d,angle);d.x*=side*(side<0?.91f:1.f);d.y*=1-.17f*phase*phase;
  return root+d;
 }
 V tail(V uv)const{
  // Nonlinear longitudinal coordinate continues past the returning hook.
  float s=fade(uv.x,60,1170)+.55f*(1-fade(uv.y,700,1060))*fade(uv.x,575,900);
  V r={(uv.x-95)*.63f,(uv.y-973)*.68f};
  float a=.074f*osc(t-s*730,3110)-.091f*wind;
  float lag=wind*fade(s,.12f,1.18f);
  r=r+swing(r,{258,25},.095f*lag*osc(beat-355*s,1730));
  V v=turn(r,a);
  v=v+V{30*osc(t-s*630,3100),42*osc(t-1130*s,2950)-31*wind}*s;
  return core({631,819})+v;
 }
};
#include "stargift.h"
struct Scene {
 Gift gift;
 Texture portrait,dragon;
 Q start,launch,stroke,last;
 float lookX,lookY;
 bool on;
 int loaded;bool loadedGift;
 Pt palm,head,gem;
#ifdef BAI_STAR_GPU
 int driver;bool renderedD3D;
#endif
 void clear(){
#ifdef BAI_STAR_GPU
  if(driver)star_gpu::clear();
  driver=0;renderedD3D=false;
#endif
  portrait.clear();dragon.clear();gift.sleeve.clear();gift.layers.clear();loaded=0;}
 void stop(){on=false;gift.enabled=false;clear();}
 void enter(Q time,bool offer=false){
  if(loaded&&loadedGift!=offer)clear();
  gift.enabled=offer;gift.motion.reset();on=true;start=time;launch=offer?0:time;
  head=palm=gem={};stroke=last=0;lookX=lookY=0;}
 bool flying(Q time)const{return launch&&time-launch<5420;}
 bool busy(Q time)const{return (gift.enabled&&gift.motion.active(time))||flying(time)||(stroke&&time-stroke<1160);}
 bool prepare(int height){
  // One registration across scenes. The old flight quarter-resolution
  // map discarded the eyelash edge even at the default size.
  int div=height>=700?1:2;
  if(div==loaded&&loadedGift==gift.enabled)return true;
  clear();
  if(!portrait.load(172,1024,1536,div)||!dragon.load(173,1254,1254,2)){
   clear();return false;
  }
  silk::silkFilter(portrait,div==2?78:64,true);
  silk::silkFilter(dragon,height>=700?54:116,true);
  if(!gift.prepare(portrait,div)){clear();return false;}
  // Index the final alpha silhouettes after the arm and legs are separated.
  // Dynamic face updates stay on opaque skin; the sleeve uses a moving atlas.
  portrait.indexCoverage();dragon.indexCoverage();
  auto& layers=gift.layers;
  layers.feet.front.indexCoverage();layers.feet.back.indexCoverage();
  layers.feet.lining.indexCoverage();layers.arm.indexCoverage();layers.shade.indexCoverage();
#ifdef BAI_STAR_GPU
  W option[4]{};
  if(gift.enabled&&GetEnvironmentVariableW(L"BAI_STARS_D3D",option,4)==1&&option[0]==L'1')driver=1;
#endif
  loaded=div;loadedGift=gift.enabled;return true;
 }
 static Pt point(V p){return {int(p.x+.5f),int(p.y+.5f)};}
 void tap(Pt p,int h,Q time){
  if(gift.enabled){
   auto nearPoint=[&](Pt a,int r){int x=p.x-a.x,y=p.y-a.y;return x*x+y*y<=r*r;};
   if(nearPoint(palm,big(9,h/15))||nearPoint(gem,big(8,h/18)))gift.motion.receive(time);
   else if(nearPoint(head,h/10)){
    if(!stroke||time-stroke>=1600)stroke=time;
    // A pat should not immediately invite a second exchange.
    gift.motion.inhibit=big(gift.motion.inhibit,time+1060);
    gift.motion.manual=0;
   }
   else if(time>=gift.motion.inhibit)gift.motion.manual=time+3010;
   return;
  }
  int dx=p.x-head.x,dy=p.y-head.y;
  if(dx*dx+dy*dy<h*h/80){stroke=time;return;}
  if(!flying(time))launch=time;
 }
 void offer(const Frame& f,U* out,Q time,Pt at,bool held,B* shape){
  Canvas c{out,f.pitch,f.totalH(),small(f.totalH()/1860.f,f.pitch/2060.f)};
  float dt=last?float(small<Q>(time-last,100)):0;last=time;
  Pt pointer{};float tx=0,ty=0;
  bool nearby=false;
  if(book.follow&&!held&&GetCursorPos(&pointer)){
   float x=float(pointer.x-at.x-c.w/2)/f.h;
   float y=float(pointer.y-at.y-c.h/2)/f.h;
   float threshold=gift.motion.near?.64f:.46f;
   nearby=x*x+y*y<threshold*threshold;
   if(nearby){
    tx=limit(3.8f*x,-1.f,1.f);ty=limit(3.4f*(y+.25f),-1.f,1.f);
   }
  }
  gift.motion.advance(dt,time,nearby,held);
  if(!held){
   lookX+=(tx-lookX)*dt/(58+dt);lookY+=(ty-lookY)*dt/(58+dt);
  }
  float t=float((time-start)%3600000),reply=gift.motion.reply(time);
  float pat=stroke&&time-stroke<1620?float(time-stroke):-1000.f;
  Offering o{};o.pose(t,gift.motion.age,reply,lookX,lookY);
  o.thanks=big(o.thanks,envelope(pat,60,330,540,1050));
  o.perform(gift.motion.age,reply,gift.motion.hesitate,gift.motion.linger,pat,gift.motion.waiting);
  float blink=big(envelope(float(int(t)%4780),2730,2810,2840,2960),envelope(pat,37,164,411,631));
  blink=big(blink,envelope(reply,289,406,751,960));
  gift.expression(portrait,loaded,o,blink);
  V elbow=o.body({314,567});
  auto paintLayers=[&](){
   c.layer(dragon,28,16,630,1254,1254,[&](V p){return o.tail(p);});
   for(int side=-1;side<=1;side+=2)
    c.layer(dragon,24,12,0,625,1254,[&](V p){return o.wing(p,side);});
   auto& legs=gift.layers.feet;
   c.layer(legs.lining,24,14,0,352,640,[&](V p){return o.body(p+V{125,864});});
   c.layer(legs.back,14,32,0,800,352,[&](V p){return o.foot(p+V{390,752},1);});
   c.layer(legs.front,14,32,0,800,352,[&](V p){return o.foot(p+V{245,752},0);});
   c.layer(portrait,40,62,0,1536,1024,[&](V p){return o.body(p);});
   c.layer(gift.sleeve,36,28,0,384,424,[&](V p){return o.arm(p+V{0,304},elbow);});
   c.layer(gift.layers.shade,24,20,0,212,280,[&](V p){
    return o.freeHand(p+V{500,632})+V{5+4*o.heart,6+10*o.heart};
   });
   c.layer(gift.layers.arm,24,20,0,212,280,[&](V p){return o.freeHand(p+V{500,632});});
  };
  bool done=false;
#ifdef BAI_STAR_GPU
  if(driver){
   if(star_gpu::start(c.w,c.h,driver==2)){
    c.gpu=true;paintLayers();c.gpu=false;
    done=star_gpu::finish(out);
   }
   // On creation failure or device removal reuse this exact pose on CPU.
   if(!done){star_gpu::clear();driver=0;}
  }
  renderedD3D=done;
#endif
  if(!done){
   for(int i=0;i<c.w*c.h;++i)out[i]=0;
   paintLayers();
  }
  head=point(c.screen(o.body({530,243})));
  V hand=o.arm({144,392},elbow);palm=point(c.screen(hand));
  // Settle below her jaw. Resolve both ends against the live bones so
  // a moving head or an early tap cannot leave the jewel behind.
  V star=hand+V{-14,-96+8*osc(t,2480)};
  // The star sinks into her fingers, pauses, then follows the opening
  // wrist to the brooch. Both endpoints stay attached on early clicks.
  star=star+(o.arm({133,348},elbow)-star)*o.close;
  if(reply>=0&&reply<1250){
   float u=fade(reply,316,698),v=1-u;
   V bow=o.body({613,394});
   V control=star+(bow-star)*.48f+V{-48,148};
   star=star*(v*v)+control*(2*u*v)+bow*(u*u);
  }
  gem=point(c.screen(star));
  if(shape)for(int i=0;i<c.w*c.h;++i)shape[i]=B(out[i]>>24);
#ifndef BAI_CRADLE_UNLIT
  gift.light(c,f,gem,o,reply);
#endif
  // The solid jewel is clickable. Ambient light and satellites pass through.
  if(shape&&(reply<0||reply>=1520)){
   int r=big(4,int(38*c.scale));
   for(int y=big(1,gem.y-r);y<=small(c.h-2,gem.y+r);++y)
    for(int x=big(1,gem.x-r);x<=small(c.w-2,gem.x+r);++x){
     int i=c.w*y+x;if((out[i]>>24)>=56)shape[i]=B(out[i]>>24);
    }
  }
 }
 void draw(const Frame& f,U* out,Q time,Pt& at,Rect area,bool held,B* shape=nullptr){
  if(gift.enabled){offer(f,out,time,at,held,shape);return;}
  Pose pose{};
  float elapsed=flying(time)?float(time-launch):-1000.f;
  pose.sample(float((time-start)%3600000),elapsed,stroke&&time-stroke<1200?float(time-stroke):-1000.f);
  // During flight follow the star. At rest glance toward the pointer only
  // inside a local region and only when the user enabled eye tracking.
  float targetX=0,targetY=0;
  if(elapsed>=0){
   float watch=envelope(elapsed,40,640,3930,4760);
   targetX=watch*(-.87f+1.87f*envelope(elapsed,1360,2140,2980,3570));
   targetY=-.85f*envelope(elapsed,745,1630,3020,3950);
  }else if(book.follow&&!held){
   Pt cursor{};
   if(GetCursorPos(&cursor)){
    float x=float(cursor.x-at.x-head.x)/f.h,y=float(cursor.y-at.y-head.y)/f.h;
    float w=1-fade(x*x+y*y,.54f,1.35f);
    targetX=w*limit(x*2,-1.f,1.f);targetY=w*limit(y*2,-1.f,1.f);
   }
  }
  float delta=last?float(small<Q>(time-last,200)):0;last=time;
  lookX+=(targetX-lookX)*delta/(109+delta);
  lookY+=(targetY-lookY)*delta/(109+delta);
  if(targetX==0&&lookX>-.002f&&lookX<.002f)lookX=0;
  if(targetY==0&&lookY>-.002f&&lookY<.002f)lookY=0;
  pose.gazeX=lookX;pose.gazeY=lookY;
  Offering facePose{};
  facePose.gx=lookX;facePose.gy=lookY;facePose.petting=pose.pat;
  gift.expression(portrait,loaded,facePose,pose.blink);
  if(!held){
   int room=area.r-at.x-f.pitch,left=at.x-area.l;
   int dx=room>left?small(room,f.h*3/4):-small(left,f.h*3/4);
   int dy=small(at.y-area.t,f.h*2/5);
   at.x+=int(dx*pose.across);
   if(dy>=f.h/10)at.y-=int(dy*pose.lift);
   else at.y+=int(small(area.b-at.y-f.totalH(),f.h/6)*pose.across);
  }
  Canvas c{out,f.pitch,f.totalH(),small(f.totalH()/1860.f,f.pitch/2060.f)};
  for(int i=0;i<c.w*c.h;++i)out[i]=0;
  c.layer(dragon,28,16,630,1254,1254,[&](V v){return pose.tail(v);});
  for(int side=-1;side<=1;side+=2)
   c.layer(dragon,24,12,0,625,1254,[&](V v){return pose.wing(v,side);});
  auto& cloth=gift.layers;
  silk::Gait gait{};
  float wind=pose.wind, kick=pose.kick;
  gait.pose(pose.t,0,0,pose.flap*.4f,envelope(elapsed,4110,4510,4540,5000),
            -.13f*kick+.07f*wind*osc(pose.t-190,1680),
            -.32f*kick+.09f*wind*osc(pose.t-360,1680),
            -.15f*kick,.23f*kick);
  c.layer(cloth.feet.lining,24,14,0,352,640,[&](V p){return pose.body(p+V{125,864});});
  c.layer(cloth.feet.back,14,32,0,800,352,[&](V p){return pose.core(gait.project(p+V{390,752},1));});
  c.layer(cloth.feet.front,14,32,0,800,352,[&](V p){return pose.core(gait.project(p+V{245,752},0));});
  c.layer(portrait,36,48,0,1536,1024,[&](V v){return pose.body(v);});
  c.layer(cloth.shade,24,20,0,212,280,[&](V p){return pose.body(p+V{505,638});});
  c.layer(cloth.arm,24,20,0,212,280,[&](V p){return pose.body(p+V{500,632});});
  head=point(c.screen(pose.body({530,243})));
  V hand=pose.body({141,391});
  palm=point(c.screen(hand));
  // A mote leaves her palm, passes over the shoulder and returns.

  V star=hand+V{-14,-88+10*osc(pose.t,1930)};
  float travel=envelope(elapsed,920,1660,3300,4020);
  float side=envelope(elapsed,1400,2140,2900,3560);
  float sweep=envelope(elapsed,1960,2470,2630,3100);
  V path=V{192+757*side+143*sweep,-61+292*sweep+13*osc(elapsed,1430)};
  star=star+(path-star)*travel;
  star.y-=24*travel*(1-side);
  gem=point(c.screen(star));
  float glow=1+.17f*osc(pose.t,1390)+.35f*pose.pat;
  int r=big(4,int(c.scale*64*glow));
  for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++){
   int u=gem.x+x,v=gem.y+y;
   if(u<=0||v<=0||u>=c.w-1||v>=c.h-1)continue;
   float w=1-float(x*x+y*y)/(r*r);
   if(w>0)sparkle(out[v*c.w+u],0xff9deaff,int(162*w*w*w));
  }
  twinkle(out,f,gem.x,gem.y,r,255,0xffffe7a9);
  twinkle(out,f,gem.x,gem.y,r*2/3,255,0xffffffff);
  for(int i=0;i<9;++i){
   float a=float((int(pose.t)+i*451)%1810)/1810.f;
   float radius=43+132*a;
   Pt p=point(c.screen(star+V{radius*osc(i*112.f+pose.t,1870),-a*139+33*osc(i*245.f+pose.t,1350)}));
   float visibility=fade(float(p.y),c.scale*22,c.scale*75);
   twinkle(out,f,p.x,p.y,int(c.scale*(8+13*(i%3))),int(850*a*(1-a)*visibility),i%2?0xffecfbff:0xffffdf99);
  }
  if(pose.pat>0)for(int i=-1;i<=1;i++)
   twinkle(out,f,head.x+int((201+i*55)*c.scale),head.y-int((177+78*pose.pat+54*i)*c.scale),
      int(c.scale*(29+8*i)),int(254*pose.pat));
 }
};
}
moon::Scene moonlight;
