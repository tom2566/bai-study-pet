#pragma once
// Source-space partition of the original Moon sitting drawing. The
// far and near shin/boot are separate surfaces, not a global x-warp.
// The old boot domain comes from its actual transparent silhouette.
// Newly exposed far boot uses mirrored pixels of its own visible
// half only; the gap above the cuff samples the adjacent original coat.
// No external assets or replacement face.
struct LegMotion {
 struct Bounds {int nl,nr,fl,fr;};
 struct Box {int l,t,r,b;};
 static constexpr int knots[]={800,850,900,950,1000,1030,1050,1075,1100,1125,1150,1175,1200,1225,1250,1275,1300,1325,1350,1375,1400,1425,1440,1450,1460,1470,1491};
 static constexpr int nearL[]={231,246,258,274,294,307,316,324,334,342,350,348,350,352,359,364,367,370,368,368,369,371,374,374,370,372,380};
 static constexpr int nearR[]={348,369,380,383,382,384,390,394,397,411,419,426,436,445,469,490,470,448,451,464,459,446,432,416,424,416,410};
 static constexpr int farL[]={153,163,175,195,219,239,251,265,277,282,286,291,299,305,309,314,316,319,317,317,319,325,324,328,334,365,394};
 static constexpr int farW[]={97,99,100,94,90,85,81,79,76,78,88,96,97,99,104,100,97,93,90,87,80,57,46,43,32,0,0};
 // Exact Q8 source silhouette lookup. Four small offset-packed coordinates
 // give one row load instead of three binary searches and divisions per
 // pixel. The 1.35 MiB immutable table is created only on the first step.
 struct BoundTable {
  static constexpr int first=800*256,last=1491*256,intervals=count(knots)-1;
  struct Packed {Word nl,nr,fl,fr;};
  Packed values[last-first+1];
  static constexpr int bandHeight=32,maxBands=22;
  Box bands[2][maxBands];int bandCount[2]{};
  static Packed pack(int i,int t){
   auto interp=[](const int* k,int i,int t){return k[i]*256+(k[i+1]-k[i])*t/4;};
   int l=interp(farL,i,t);
   return {Word(interp(nearL,i,t)-200*256),Word(interp(nearR,i,t)-300*256),
           Word(l-150*256),Word(l+interp(farW,i,t)-240*256)};
  }
  BoundTable(){
   for(int i=0;i<intervals;i++){
    int a=knots[i]*256,b=knots[i+1]*256;
    for(int y=a;y<b;y++)values[y-first]=pack(i,(y-a)*1024/(b-a));
   }
   values[last-first]=pack(intervals-1,1024);
   // Each band uses the exact extrema of its silhouette rows. Bound
   // interpolation is monotone inside each knot interval, and all knots
   // occur at integer source rows, so these extrema cover subpixel rows.
   for(int near=0;near<2;near++){
    int bottom=near?1491:1466;
    for(int y=800;y<bottom;y+=bandHeight){
     int lastY=small(y+bandHeight,bottom);Box box{0x7fffffff,y*256,-0x7fffffff,lastY*256};
     for(int row=y;row<=lastY;row++){
      Bounds b=at(row*256);
      int l=near?b.nl-128:b.fl-128,r=near?b.nr+128:big(b.nl,b.fr)+128;
      if(row>=1147){if(near)r=big(r,(row<1195?475:510)*256);else l=small(l,278*256);}
      box.l=small(box.l,l);box.r=big(box.r,r);
     }
     bands[near][bandCount[near]++]=box;
    }
   }
  }
  Bounds at(int y)const{
   const Packed& p=values[limit(y-first,0,last-first)];
   return {p.nl+200*256,p.nr+300*256,p.fl+150*256,p.fr+240*256};
  }
 };
 static const BoundTable& sourceBounds(){static const BoundTable table;return table;}
 const BoundTable* boundData{};
 StepBeat beat{};int visible{};
 // Exact signed division by a per-frame dimension. A floor reciprocal
 // underestimates the quotient by at most one for a 32-bit numerator;
 // the remainder comparison repairs that bit, retaining C++ truncation.
 struct Divisor {
  U d{};Q reciprocal{};
  void set(int divisor){d=U(divisor);reciprocal=(Q(1)<<32)/d;}
  int apply(int n,int fallback)const{
   if(!d)return n/fallback;
   U magnitude=n<0?U(-L(n)):U(n);
   U q=U(Q(magnitude)*reciprocal>>32);
   q+=(magnitude-q*d>=d);
   return n<0?int(-L(q)):int(q);
  }
 } sxDiv{},syDiv{};
 struct Bone {
  Pt root{},ankle{},joint{};
  int angle{},turn{};
  Box roi{};
  struct Row {int l,r;};Row rows[701];
  struct Coeff {int c,s;};
  Coeff kneeLut[136],footLut[101];
  static Pt rotate(Pt p,Pt anchor,Coeff a){
   int x=p.x-anchor.x,y=p.y-anchor.y;
   return {anchor.x+(x*a.c-y*a.s)/1024,anchor.y+(x*a.s+y*a.c)/1024};
  }
  static Coeff coefficients(int angle){Coeff a{};SnowPose::rotation(angle,a.c,a.s);return a;}
  static int absValue(int a){return a<0?-a:a;}
  // The inverse rotation kernel truncates each output by less than one
  // Q8 unit. Invert each possible fixed-point linear coefficient, taking
  // the rectangle corners and a proven error pad. Taking the union across
  // all knee coefficients, then all foot coefficients is conservative for
  // every composition used by the three fixed-point iterations.
  template<int N>
  static Box inverseEnvelope(Box src,Pt anchor,const Coeff (&lut)[N]){
   Box result{0x7fffffff,0x7fffffff,-0x7fffffff,-0x7fffffff};
   Coeff previous{};
   for(auto a:lut){
    if(a.c==previous.c&&a.s==previous.s)continue;
    previous=a;
    L det=L(a.c)*a.c+L(a.s)*a.s;
    int pad=int((L(1024)*(absValue(a.c)+absValue(a.s))+det-1)/det)+1;
    for(int i=0;i<4;i++){
     int x=(i&1?src.r:src.l)-anchor.x,y=(i&2?src.b:src.t)-anchor.y;
     int u=anchor.x+int(L(1024)*(L(x)*a.c+L(y)*a.s)/det);
     int v=anchor.y+int(L(1024)*(L(y)*a.c-L(x)*a.s)/det);
     result.l=small(result.l,u-pad);result.r=big(result.r,u+pad);
     result.t=small(result.t,v-pad);result.b=big(result.b,v+pad);
    }
   }
   return result;
  }
  void envelope(const BoundTable& table,bool near){
   // Union the projected silhouette bands into conservative row intervals.
   // This rejects a wedge of empty pixels above/beside each raised foot,
   // unlike a single rectangular AABB around the entire leg.
   roi={0x7fffffff,0x7fffffff,-0x7fffffff,-0x7fffffff};
   for(auto& row:rows)row={0x7fffffff,-0x7fffffff};
   for(int i=0;i<table.bandCount[near];i++){
    Box b=inverseEnvelope(inverseEnvelope(table.bands[near][i],root,kneeLut),joint,footLut);
    roi.l=small(roi.l,b.l);roi.r=big(roi.r,b.r);roi.t=small(roi.t,b.t);roi.b=big(roi.b,b.b);
    if(b.b<800*256||b.t>=1500*256)continue;
    int lo=limit(b.t/256-800,0,700),hi=limit(b.b/256-800,0,700);
    for(int r=lo;r<=hi;r++){rows[r].l=small(rows[r].l,b.l);rows[r].r=big(rows[r].r,b.r);}
   }
  }
  bool canSample(Pt p)const{
   if(p.x<roi.l||p.x>roi.r||p.y<roi.t||p.y>roi.b||p.y<800*256||p.y>=1500*256)return false;
   const Row& r=rows[p.y/256-800];return p.x>=r.l&&p.x<=r.r;
  }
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
    Pt v=turn?rotate(p,joint,footLut[f]):p;
    q=angle?rotate(v,root,kneeLut[k]):v;
   }
   return q;
  }
 } near{},far{};
 void start(const StepBeat& p,int w=0,int h=0){
  beat=p;
  int a=big(big(p.near<0?-p.near:p.near,p.far<0?-p.far:p.far),big(p.nearAnkle<0?-p.nearAnkle:p.nearAnkle,p.farAnkle<0?-p.farAnkle:p.farAnkle));
  visible=limit(a*64,0,256);
  if(!visible)return;
  boundData=&sourceBounds();
  if(w>0)sxDiv.set(w);if(h>0)syDiv.set(h);
  near.start(270,775,382,1180,p.near,p.nearAnkle);
  far.start(208,790,328,1170,p.far,p.farAnkle);
  near.envelope(*boundData,true);far.envelope(*boundData,false);
 }
 Bounds bounds(int y)const{return boundData->at(y);}
 static int ramp(int a){return a<=0?0:a>=427?256:a*3/5;}
 static int edge(int x,int l,int r){
  int a=x-l+128,b=r-x+128;
  if(a<=0||b<=0)return 0;
  if(a>=427&&b>=427)return 256;
  return ramp(a)*ramp(b)/256;
 }
 static bool domain(Pt p){
  return p.y>=1147*256&&p.x>=278*256&&p.x<(p.y<1195*256?475:510)*256;
 }
 static int nearMask(Pt p,const Bounds& b){
  if(p.y<800*256||p.y>=1491*256)return 0;
  return domain(p)?ramp(p.x-b.nl+128):edge(p.x,b.nl,b.nr);
 }
 static int farMask(Pt p,const Bounds& b,bool fill){
  if(p.y<800*256||p.y>1466*256)return 0;
  int visible=domain(p)?ramp(b.nl-p.x+128):edge(p.x,b.fl,b.nl);
  return fill?big(visible,edge(p.x,b.fl,b.fr)):visible;
 }
 template<class Surface>
 static U sample(const Surface& f,const U* src,Pt p){
  return f.detail(src,p.x*f.w/1055-128,p.y*f.h/1491-128);
 }
 template<class Surface>
 U layer(const Surface& f,const U* src,U base,int sx,int sy)const{
  if(!visible)return base;
  Pt p{sxDiv.apply((sx+128)*1055,f.w),syDiv.apply((sy+128)*1491,f.h)};
  if(p.y<800*256||p.y>=1500*256||p.x<100*256||p.x>700*256)return base;
  U back=base;
  // P19's exact exterior mask lies in [152,511]. Avoid anything outside
  // this conservative source ROI, not an opacity/quality shortcut.
  if(p.x>=152*256&&p.x<=511*256){
   auto b=bounds(p.y);
   int mask=domain(p)?256:edge(p.x,b.fl,b.nr);
   if(mask){
    int show=limit((1140*256-p.y)/60,0,256);
    U donor=0;
    if(show){
     int u=b.nr+2*256+big(0,p.x-b.fl)*16/100;
     donor=mix(0,sample(f,src,{u,p.y}),show);
    }
    back=mix(base,donor,mask);
   }
  }
  // The far and near masks have fixed source bounds. The reach AABB
  // rejects impossible destinations before inverse mapping; the second
  // source AABB check avoids row lookup where the mask is exactly zero.
  if(far.canSample(p)){
   Pt a=far.inverse(p);
   if(a.x>=152*256&&a.x<=440*256&&a.y>=800*256&&a.y<=1466*256){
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
   }
  }
  if(near.canSample(p)){
   Pt q=near.inverse(p);
   if(q.x>=230*256&&q.x<=511*256&&q.y>=800*256&&q.y<1491*256){
    auto d=bounds(q.y);
    int m=nearMask(q,d);
    if(m)back=overPM(mix(0,sample(f,src,q),m),back);
   }
  }
  // At the exact neutral state the shipping source is the authority.
  // The subpixel approach/recovery only blends while displacement is
  // smaller than one displayed pixel, preventing a visible pose jump.
  return mix(base,back,visible);
 }
};
