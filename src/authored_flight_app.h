#pragma once
#include "k1_flight_rig.h"
// Authored K1 uses a larger explicitly bounded viewport and the original
// face scale. The default P20 route remains untouched when small spaces
// cannot fit every pixel of this new source pose.
struct AppK1 {
 static constexpr int mw=1523,mh=1849,ax=535,ay=398;
 fullrig::K1Runtime rig{};
 U* art{};
 bool ready{};
 static int fitW(int h){return (mw*h+745)/1491;}
 static int fitH(int h){return (mh*h+745)/1491;}
 static int gutter(int h){return (130*h+1490)/1491+2;}
 static Pt anchor(int h,bool mirror){
  int w=fitW(h),p=gutter(h),x=p+int(L(ax)*w/mw);
  return {mirror?w+2*p-1-x:x,p+int(L(ay)*fitH(h)/mh)};
 }
 static Rect safe(Rect work,int h,bool mirror){
  auto a=anchor(h,mirror);int w=fitW(h)+2*gutter(h),z=fitH(h)+2*gutter(h);
  return {work.l+a.x,work.t+a.y,work.r-w+a.x,work.b-z+a.y};
 }
 bool load(){
  if(ready)return true;
  if(!art){
   art=(U*)alloc(Q(mw)*mh*4);if(!art)return false;
   for(int j=0;j<4;++j)for(int i=0;i<4;++i){
    int x=i*mw/4,y=j*mh/4,w=(i+1)*mw/4-x,h=(j+1)*mh/4-y;
    U* part=decodeAt(136+j*4+i,w,h);
    if(!part){release(art);art=nullptr;return false;}
    for(int py=0;py<h;++py)for(int px=0;px<w;++px)art[(y+py)*mw+x+px]=part[py*w+px];
    release(part);
   }
  }
  if(!art)return false;normalizeAlpha(art,mw*mh);
  ready=rig.init({art,mw,mh,mw});
  if(!ready){release(art);art=nullptr;}
  return ready;
 }
 void clear(){release(art);art=nullptr;ready=false;rig.ready=false;}
 bool draw(const Frame& f,U* dst,int t,bool mirror){
  if(!ready)return false;
  fullrig::Surface s{dst,f.pitch,f.totalH(),f.pitch,mw,mh,f.pad,f.pad,f.w,f.h};
  fullrig::Stats stat{};if(!rig.draw(s,t,stat))return false;
  if(mirror)for(int y=0;y<f.totalH();++y)for(int x=0;x<f.pitch/2;++x){
   U a=dst[y*f.pitch+x];dst[y*f.pitch+x]=dst[y*f.pitch+f.pitch-1-x];dst[y*f.pitch+f.pitch-1-x]=a;
  }
  return true;
 }
};
AppK1 authoredK1;
