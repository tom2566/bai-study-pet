#pragma once
#include "faceflow_data.h"
#include "faceflow_plates.h"
// Reusable facial interpolation for the existing Moon artwork. A pair of
// bidirectional correspondence fields is computed from the original art
// offline; the runtime samples only the registered interior face. No new
// illustration, head silhouette deformation or artificial iris painting.
struct FaceBlend {
 int pout{},joy{};       // animation channels in 0..1024
 static Pt field(const short* table,Pt p,int k){
  constexpr int W=FaceFlowData::w,H=FaceFlowData::h;
  int x=limit((p.x-FaceFlowData::x0*256)/FaceFlowData::step,0,(W-1)*256-1);
  int y=limit((p.y-FaceFlowData::y0*256)/FaceFlowData::step,0,(H-1)*256-1);
  const short* a=table+((y>>8)*W+(x>>8))*4+k;
  int fx=x&255,fy=y&255;
  auto interp=[&](int off){
   int u=a[off]*(256-fx)+a[off+4]*fx;
   int v=a[off+W*4]*(256-fx)+a[off+(W+1)*4]*fx;
   // Stored Q4 converted to Q8 in the interpolated reference coordinate.
   return (u*(256-fy)+v*fy)/4096;
  };
  return {interp(0),interp(1)};
 }
 static Pt invert(const short* table,Pt p,int amount,int k){
  Pt s=p;
  // Invert projected sample position by iteration, independent of FPS.
  for(int i=0;i<3;i++){
   Pt d=field(table,s,k);
   s={p.x-d.x*amount/1024,p.y-d.y*amount/1024};
  }
  return s;
 }
 static int ellipse(Pt p,int x,int y,int rx,int ry,int tilt){
  int u=p.x/256-x,v=p.y/256-y+u*tilt/100;
  if(u<-rx||u>rx||v<-ry||v>ry)return 0;
  return limit(1024-u*u*1024/(rx*rx)-v*v*1024/(ry*ry),0,256);
 }
 template<class Surface>
 U paint(U base,const Surface& f,const U* idle,int sx,int sy,int closure,int gx=0,int gy=0)const{
  if((!pout&&!joy)||base>>24<248)return base;
  Pt p{(sx+128)*1055/f.w,(sy+128)*1491/f.h};
  if(p.x<340*256||p.x>630*256||p.y<230*256||p.y>450*256)return base;
  const int mouth=ellipse(p,510,369,50,32,27);
  int eye=big(ellipse(p,439,333,45,27,40),ellipse(p,529,289,43,26,40));
  eye=eye*(256-limit(closure,0,256))/256;
  const int cheek=big(ellipse(p,462,360,47,32,22),ellipse(p,553,331,39,31,30));
  auto warp=[&](U old,const short* data,int amount,int mask,bool happy){
   if(!amount||!mask)return old;
   Pt sampling=p;
   if(!happy&&(gx||gy)){
    int tx=p.x/256,ty=p.y/256,u=tx-(tx<480?439:529);
    int v=ty-(tx<480?330:289)+u*38/100;
    int weight=limit((676-u*u-v*v*3)*3/4,0,256);
    sampling.x-=gx*5*weight/1024;sampling.y-=gy*3*weight/1024;
   }
   Pt a=invert(data,sampling,amount,0),b=invert(data,sampling,1024-amount,2);
   U from=f.detail(idle,a.x*f.w/1055-128,a.y*f.h/1491-128);
   U to=LifeArt::sample(happy?FaceFlowPlates::happy:FaceFlowPlates::pout,
                        FaceFlowPlates::w,FaceFlowPlates::h,
                        b.x-FaceFlowPlates::x0*256-128,b.y-FaceFlowPlates::y0*256-128);
   if(from>>24<248||to>>24<248)return old;
   U value=mix(from,to,amount/4);
   U c=mix(old,value,mask*ease(amount,170)/1024);
   U a0=old>>24;
   return (a0<<24)|(small(a0,c>>16&255)<<16)|(small(a0,c>>8&255)<<8)|small(a0,c&255);
  };
  if(pout)base=warp(base,FaceFlowData::pout,pout,big(mouth,big(eye,cheek)),false);
  if(joy)base=warp(base,FaceFlowData::happy,joy,mouth,true);
  return base;
 }
};
