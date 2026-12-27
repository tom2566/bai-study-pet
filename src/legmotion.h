#pragma once
// Source-space partition of the original Moon sitting drawing. The
// far and near shin/boot are separate surfaces, not a global x-warp.
// The old boot domain comes from its actual transparent silhouette.
// Newly exposed far boot uses mirrored pixels of its own visible
// half only; the gap above the cuff samples the adjacent original coat.
// No external assets or replacement face.
struct LegMotion {
 struct Bounds {int nl,nr,fl,fr;};
 static constexpr int knots[]={800,850,900,950,1000,1030,1050,1075,1100,1125,1150,1175,1200,1225,1250,1275,1300,1325,1350,1375,1400,1425,1440,1450,1460,1470,1491};
 static constexpr int nearL[]={231,246,258,274,294,307,316,324,334,342,350,348,350,352,359,364,367,370,368,368,369,371,374,374,370,372,380};
 static constexpr int nearR[]={348,369,380,383,382,384,390,394,397,411,419,426,436,445,469,490,470,448,451,464,459,446,432,416,424,416,410};
 static constexpr int farL[]={153,163,175,195,219,239,251,265,277,282,286,291,299,305,309,314,316,319,317,317,319,325,324,328,334,365,394};
 static constexpr int farW[]={97,99,100,94,90,85,81,79,76,78,88,96,97,99,104,100,97,93,90,87,80,57,46,43,32,0,0};
 StepBeat beat{};int visible{};
 struct Bone {
  Pt root{},ankle{},joint{};
  int angle{},turn{};
  struct Coeff {int c,s;};
  Coeff kneeLut[136],footLut[101];
  static Pt rotate(Pt p,Pt anchor,Coeff a){
   int x=p.x-anchor.x,y=p.y-anchor.y;
   return {anchor.x+(x*a.c-y*a.s)/1024,anchor.y+(x*a.s+y*a.c)/1024};
  }
  static Coeff coefficients(int angle){Coeff a{};SnowPose::rotation(angle,a.c,a.s);return a;}
  void start(int x,int y,int ax,int ay,int a,int b){
   root={x*256,y*256};ankle={ax*256,ay*256};angle=a;turn=b;
   joint=rotate(ankle,root,coefficients(angle));
   for(int i=0;i<=135;i++)kneeLut[i]=coefficients(-(angle*ease(i,135)/1024));
   for(int i=0;i<=100;i++)footLut[i]=coefficients(-(turn*ease(i,100)/1024));
  }
  Pt inverse(Pt p)const{
   if(!angle&&!turn)return p;
   Pt q=p;
   // Distal lower ankle/boot is rigid. Only the actual sock/cuff
   // transition and calf junction use the smooth joint envelope.
   int lastK=-1,lastF=-1;
   for(int i=0;i<3;i++){
    int k=limit(q.y/256-805,0,135),f=limit(q.y/256-1140,0,100);
    // Equal lookup inputs give the identical next fixed-point result.
    if(k==lastK&&f==lastF)break;
    lastK=k;lastF=f;
    Pt v=rotate(p,joint,footLut[f]);
    q=rotate(v,root,kneeLut[k]);
   }
   return q;
  }
 } near{},far{};
 void start(const StepBeat& p){
  beat=p;
  int a=big(big(p.near<0?-p.near:p.near,p.far<0?-p.far:p.far),big(p.nearAnkle<0?-p.nearAnkle:p.nearAnkle,p.farAnkle<0?-p.farAnkle:p.farAnkle));
  visible=limit(a*64,0,256);
  near.start(270,775,382,1180,p.near,p.nearAnkle);
  far.start(208,790,328,1170,p.far,p.farAnkle);
 }
 static int interp(const int* k,int i,int y){
  int a=knots[i]*256,b=knots[i+1]*256;
  int t=limit((y-a)*1024/(b-a),0,1024);
  return k[i]*256+(k[i+1]-k[i])*t/4;
 }
 static Bounds bounds(int y){
  int i=0,lo=0,hi=count(knots)-2;
  while(lo<hi){int m=(lo+hi+1)/2;if(knots[m]*256<=y)lo=m;else hi=m-1;}i=lo;
  int l=interp(farL,i,y);
  return {interp(nearL,i,y),interp(nearR,i,y),l,l+interp(farW,i,y)};
 }
 static int edge(int x,int l,int r){return limit((x-l+128)*3/5,0,256)*limit((r-x+128)*3/5,0,256)/256;}
 static bool domain(Pt p){
  return p.y>=1147*256&&p.x>=278*256&&p.x<(p.y<1195*256?475:510)*256;
 }
 static int nearMask(Pt p,const Bounds& b){
  if(p.y<800*256||p.y>=1491*256)return 0;
  return domain(p)?limit((p.x-b.nl+128)*3/5,0,256):edge(p.x,b.nl,b.nr);
 }
 static int farMask(Pt p,const Bounds& b,bool fill){
  if(p.y<800*256||p.y>1466*256)return 0;
  int visible=domain(p)?limit((b.nl-p.x+128)*3/5,0,256):edge(p.x,b.fl,b.nl);
  return fill?big(visible,edge(p.x,b.fl,b.fr)):visible;
 }
 template<class Surface>
 static U sample(const Surface& f,const U* src,Pt p){
  return f.detail(src,p.x*f.w/1055-128,p.y*f.h/1491-128);
 }
 template<class Surface>
 U layer(const Surface& f,const U* src,U base,int sx,int sy)const{
  Pt p{(sx+128)*1055/f.w,(sy+128)*1491/f.h};
  if(p.y<800*256||p.y>=1500*256||p.x<100*256||p.x>700*256)return base;
  if(!visible)return base;
  auto b=bounds(p.y);
  // One exterior union removes the original occlusion stripe too.
  // Summing the two feathered leg masks would leave a dark stationary
  // line between the separated thighs.
  int mask=domain(p)?256:edge(p.x,b.fl,b.nr);
  U back=base;
  if(mask){
   int show=limit((1140*256-p.y)/60,0,256);
   U donor=0;
   if(show){
    int u=b.nr+2*256+big(0,p.x-b.fl)*16/100;
    donor=mix(0,sample(f,src,{u,p.y}),show);
   }
   back=mix(base,donor,mask);
  }
  Pt a=far.inverse(p);
  auto c=bounds(a.y);
  int m=farMask(a,c,true);
  if(m){
   if(a.y<1140*256&&a.x>c.nl-6*256){
    // The original occlusion contour is not skin shading. Rebuild only
    // the revealed far edge from the contiguous inner calf colour,
    // keeping texture and old outline on the genuinely front leg.
    int reflected=limit(2*c.nl-a.x-9*256,c.fl,c.nl-6*256);
    int blend=ease((a.x-c.nl)/256+6,6);
    a.x+=(reflected-a.x)*blend/1024;
   }else if(a.x>=c.nl&&a.y<=1450*256)a.x=limit(2*c.nl-a.x-256,c.fl,c.nl);
   back=overPM(mix(0,sample(f,src,a),m),back);
  }
  Pt q=near.inverse(p);
  auto d=bounds(q.y);
  m=nearMask(q,d);
  if(m)back=overPM(mix(0,sample(f,src,q),m),back);
  // At the exact neutral state the shipping source is the authority.
  // The subpixel approach/recovery only blends while displacement is
  // smaller than one displayed pixel, preventing a visible pose jump.
  return mix(base,back,visible);
 }
};
