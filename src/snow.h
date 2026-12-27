#pragma once
// The 576 x 336 cells are registered at (96,560) in the 1055 x 1491
// illustration. The original head and silhouette never enter the atlas.
struct SnowPose {
 static constexpr int duration=2260,layers=4;
 static int resource(int suit){return 131+suit;}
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
 void start(const U* cells,int size,int ms,Q clock){
  atlas=cells;t=ms;w=width(size);h=height(size);
  // Anticipation, open the wrist on the upstroke, float, toss and recover.
  reach=small(ease(t-87,533),ease(2100-t,545));
  int toss=peak(t-1260,368);
  roll=reach*468/1024-peak(t,192)/36+peak(t-442,340)/26
       -peak(t-940,424)/20+toss/10-peak(t-1995,260)/45;
  // Keep the edge-on drawing readable even at the 30 ms large-window cadence.
  turn=small(ease(t-146,286),ease(2020-t,272));
  roll+=cycle(clock,1670)*small(ease(t-650,300),ease(1520-t,330))/65536;
  rotation(roll,co,sn);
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
  // Match the cuff centres in all four plates before any blending.
  // The elbow stays planted while the wrist moves 31 source pixels.
  int wrist=limit(527-ex/256,0,179);
  int slide=31*256*wrist/179;
  U top=0;
  if(turn<1024){
   int downY=ey-slide*turn/1024;
   int r=ex-338*256,s=downY-685*256;
   int lift=small(turn*3,1024)*limit(356-ex/256,0,55)/55;
   top=sample(1,ex+((s*473-r*116)/1024)*lift/1024,downY-((r*473+s*116)/1024)*lift/1024);
  }
  if(turn){
   // Hinge at the cuff. Keep the palm in world space as the sleeve rises.
   int flip=1024-turn;
   int upY=ey+slide*flip/1024;
   int r=ex-342*256,s=upY-716*256;
   int influence=limit((355-ex/256)*6,0,256);
   int hx=ex+(((handCo-1024)*r+handSn*s)/1024)*influence/256;
   int hy=upY+(((handCo-1024)*s-handSn*r)/1024)*influence/256;
   hx+=((hx-342*256)/6)*flip/1024*influence/256;
   U palm=sample(2,hx,hy);
   // The cuff moves continuously. Use a separate profile drawing between
   // the two finger silhouettes, registered at the moving wrist crease.
   U back=top;
   // Let one set of embroidered motifs dominate each exposure.
   top=mix(top,palm,ease(turn-267,490)/4);
   int mask=limit((346-ex/256)*13,0,256);
   if(mask&&turn<1024){
    int middle=small(ease(turn-165,255),ease(865-turn,245));
    int k=limit((turn-343)*256/338,0,256);
    int sideX=ex-5*256+(512-turn)*7+(ex-334*256)/3*limit(635-turn,0,512)/512;
    int sideY=ey+(512-turn)*7-2*256-(ex-334*256)*(turn+60)/2210;
    U side=sample(3,sideX,sideY);
    // In the centre of the turn show the actual side drawing.
    // Keep both adjacent poses near the matching endpoints only.
    int plate=middle/4;
    U outline=mix(mix(back,palm,k),side,plate);
    // Single silhouettes, not translucent duplicates, away from the cuff.
    // Preserve the anti-alias band on all four source channels.
    int a=outline>>24;
    if(a>5&&a<251&&mask>192){
     int sharpen=limit((a-44)*255/167,0,255);
     int cov=(a*3+sharpen*2)/5;
     outline=U(cov)<<24|U(small(cov,int(outline>>16&255)*cov/a))<<16|
       U(small(cov,int(outline>>8&255)*cov/a))<<8|U(small(cov,int(outline&255)*cov/a));
    }
    top=mix(top,outline,mask);
   }
  }
  return overPM(top,v);
 }
};
