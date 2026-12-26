#pragma once
// The 576 x 336 cells are registered at (96,560) in the 1055 x 1491
// illustration. The original head and silhouette never enter the atlas.
struct SnowPose {
 static constexpr int duration=2260;
 int t,reach,roll,co,sn,handCo,handSn,turn,dx,dy;
 const U* atlas;
 int w,h;
 static int width(int size){return big(64,(size*576+745)/1491);}
 static int height(int size){return big(36,(size*336+745)/1491);}
 static void rotation(int angle,int& c,int& s){
  int sq=angle*angle/1024;
  c=1024-sq/2+sq*sq/24576;
  s=angle*(1024-sq/6+sq*sq/122880)/1024;
 }
 void start(const U* cells,int size,int ms){
  atlas=cells;t=ms;w=width(size);h=height(size);
  // Anticipation, open the wrist on the upstroke, float, toss and recover.
  reach=small(ease(t-87,533),ease(2100-t,545));
  int toss=peak(t-1260,368);
  roll=reach*468/1024-peak(t,192)/36+peak(t-442,340)/26
       -peak(t-940,424)/20+toss/10-peak(t-1995,260)/45;
  rotation(roll,co,sn);
  turn=small(ease(t-207,124),ease(1990-t,138));
  rotation(-roll*8/9+peak(t-1240,310)/14,handCo,handSn);
  dx=-(reach*29+toss*8)/1024;
  dy=-(reach*28+toss*13)/1024;
 }
 U sample(int layer,int x,int y)const{
  x=(x-96*256+128)*w/576-128;
  y=(y-560*256+128)*h/336-128;
  if(x<0||y<0||x>=(w-1)*256||y>=(h-1)*256)return 0;
  const U* p=atlas+(h*layer+(y>>8))*w+(x>>8);
  return mix(mix(p[0],p[1],x&255),mix(p[w],p[w+1],x&255),y&255);
 }
 U paint(U v,int x,int y)const{
  int u=x/256,z=y/256;
  // Bring in the hidden lap before separation. Feather only inside the
  // dress and knees, leaving the loose hair and wing untouched.
  int edge=small(small(u-144,665-u),small(z-575-limit(253-u,0,61),886-z));
  if(edge>0){
   int weight=small(256,edge*7)*small(ease(t,86),ease(duration-t,143))/1024;
   v=mix(v,sample(0,x,y),weight);
  }
  int a=x-(531+dx)*256,b=y-(758+dy)*256;
  int ex=531*256+(co*a+sn*b)/1024,ey=758*256+(co*b-sn*a)/1024;
  U top=0;
  if(turn<1024){
   int r=ex-338*256,s=ey-685*256;
   int lift=small(turn*2,1024)*limit(356-ex/256,0,55)/55;
   top=sample(1,ex+((s*473-r*116)/1024)*lift/1024,ey-((r*473+s*116)/1024)*lift/1024);
  }
  if(turn){
   // Hinge at the cuff. Keep the palm in world space as the sleeve rises.
   int r=ex-342*256,s=ey-716*256;
   int influence=limit((355-ex/256)*6,0,256);
   int hx=ex+(((handCo-1024)*r+handSn*s)/1024)*influence/256;
   int hy=ey+(((handCo-1024)*s-handSn*r)/1024)*influence/256;
   int flip=1024-turn;
   hx+=((hx-342*256)/3)*flip/1024;
   hy+=flip*15;
   U palm=sample(2,hx,hy);
   // Flip the fingers on one exposure. Only the fabric blends.
   int k=ex<335*256?(turn>=512?256:0):turn/4;
   top=mix(top,palm,k);
  }
  return top+mix(0,v,256-int(top>>24));
 }
};
