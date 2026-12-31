#pragma once
#include "fullrig.h"
// P21 K1: guarded single-surface skinning of independently authored
// mid-lift art. A fixed topology eliminates transparent overlap seams.
// A joint only moves its registered visible material neighbourhood;
// this is NOT hidden-pixel recovery or a complete separated 3-D model.
namespace fullrig {
struct K1Runtime {
 static constexpr I modelW=1523,modelH=1849,faceX=535,faceY=398;
 static constexpr I nx=44,ny=54,vertexCap=(nx+1)*(ny+1),triangleCap=nx*ny*2;
 static constexpr I duration=2000;
 enum J {Body,Chest,Pelvis,LShoulder,LElbow,LWrist,RShoulder,RElbow,RWrist,
  LHip,LKnee,LAnkle,RHip,RKnee,RAnkle,LWing,LWingTip,RWing,RWingTip,Tail,TailTip,
  HairL,HairR,ClothL,ClothR,JointCount};
 Bone bones[JointCount]{};
 Pose pose[JointCount]{};
 Affine world[JointCount]{},skin[JointCount]{};
 Vertex vertices[vertexCap]{};
 Triangle tris[triangleCap]{};
 ScreenVertex scratch[vertexCap]{};
 I order[1]{};
 Layer layer{};
 bool ready{};
 static I viewW(I nominal){return (modelW*nominal+745)/1491;}
 static I viewH(I nominal){return (modelH*nominal+745)/1491;}
 static I pad(I nominal){return (130*nominal+1490)/1491+2;}
 static I localFaceX(I nominal){return pad(nominal)+faceX*viewW(nominal)/modelW;}
 static I localFaceY(I nominal){return pad(nominal)+faceY*viewH(nominal)/modelH;}
 // Measured image registration, world + (53,68); raw source is 1099x1431.
 static V canvas(I x,I y){return {I((L(132193)*x+L(8500)*y-1526585)*one/100000),
                                  I((-L(8500)*x+L(132193)*y+3723046)*one/100000)};}
 static V raw(V p){
  constexpr L det=132193LL*132193+8500LL*8500;
  L x=L(p.x)+L(1526585)*one/100000,y=L(p.y)-L(3723046)*one/100000;
  return {I((132193*x-8500*y)*100000/det/one),I((8500*x+132193*y)*100000/det/one)};
 }
 static I smooth(I x){x=clamp(x,0,one);return times(times(x,x),3*one-2*x);}
 static I ramp(I x,I a,I b){return b>a?smooth(I(L(x-a)*one/(b-a))):0;}
 static I oval(I x,I y,I cx,I cy,I rx,I ry,I edge=36000){
  L dx=L(x-cx)*one/rx,dy=L(y-cy)*one/ry;
  L d=(dx*dx+dy*dy)/one;
  return one-ramp(I(min(I(d),2*one)),edge,one);
 }
 static I cap(I x,I y,I ax,I ay,I bx,I by,I r0,I r1){
  I u=bx-ax,v=by-ay,den=u*u+v*v;if(!den)return 0;
  I t=clamp(I((L(x-ax)*u+L(y-ay)*v)*1024/den),0,1024);
  I dx=x-ax-u*t/1024,dy=y-ay-v*t/1024;
  return one-ramp(dx*dx+dy*dy,r0*r0,r1*r1);
 }
 static void put(I* w,I k,I value){w[k]=max(w[k],clamp(value,0,one));}
 // Weight regions are manual visible anatomical registration, not
 // runtime detection. Each narrow sleeve and boot has a rigid distal
 // plate weight, smooth shoulder/knee overlap, and fixed face guard.
 static Vertex vertex(V p){
  V r=raw(p);I x=r.x,y=r.y;
  Vertex v=rigid(p,p,Body);
  I px=p.x/one,py=p.y/one;
  // Source faithful head, fringe, horn and pin preservation. Soft
  // exterior is allowed to move only beyond a two-cell support guard.
  if(px>=250&&px<=925&&py<=633)return v;
  I w[JointCount]{};
  I torso=oval(x,y,493,570,190,245,29000);
  put(w,Chest,torso/2);
  I waist=oval(x,y,520,755,240,195,23000);
  put(w,Pelvis,waist/2);
  I a=cap(x,y,374,404,270,488,67,135);
  I b=cap(x,y,270,488,151,478,73,140);
  I c=cap(x,y,151,478,79,461,55,100);
  put(w,LShoulder,a);put(w,LElbow,b);put(w,LWrist,c);
  a=cap(x,y,566,409,677,643,90,158);
  b=cap(x,y,677,643,775,750,79,144);
  c=cap(x,y,775,750,865,790,45,92);
  put(w,RShoulder,a);put(w,RElbow,b);put(w,RWrist,c);
  // Both knee/palm groups have distinct measured silhouettes: front
  // raised leg left of x~400, low leg curves diagonally right.
  I divide=410+clamp(y-890,0,420)*120/420;
  I lg=one-ramp(x,divide-70,divide+70);
  a=times(cap(x,y,402,752,313,721,57,125),lg);
  b=times(cap(x,y,313,721,392,983,59,104),lg);
  c=times(cap(x,y,392,983,403,1225,56,140),lg);
  put(w,LHip,a);put(w,LKnee,b);put(w,LAnkle,c);
  I rg=one-lg;
  a=times(cap(x,y,560,840,448,948,62,136),rg);
  b=times(cap(x,y,448,948,618,1150,72,148),rg);
  c=times(cap(x,y,618,1150,695,1377,58,146),rg);
  put(w,RHip,a);put(w,RKnee,b);put(w,RAnkle,c);
  // Wing triangles outside the guards. The trailing curl is pinned
  // at its covered base and bends progressively toward the distal hook.
  I lf=one-ramp(x,225,390);
  put(w,LWing,times(oval(x,y,170,415,235,350,22000),lf));
  put(w,LWingTip,times(oval(x,y,65,610,140,260,27000),lf));
  I rf=ramp(x,665,820);
  put(w,RWing,times(oval(x,y,875,350,375,290,29000),rf));
  put(w,RWingTip,times(oval(x,y,1010,460,220,245,28000),rf));
  I tailMask=ramp(x,758,878)*1;
  put(w,Tail,times(oval(x,y,913,821,232,172,26000),tailMask));
  put(w,TailTip,times(oval(x,y,1000,658,135,179,27000),tailMask));
  put(w,HairL,times(oval(x,y,236,659,170,145,22000),one-ramp(x,290,399)));
  put(w,HairR,times(oval(x,y,853,610,205,164,19000),ramp(x,748,840)));
  put(w,ClothL,oval(x,y,220,905,136,186,16000)/2);
  put(w,ClothR,oval(x,y,746,1017,185,188,20000)/2);
  // Keep the 3 largest influences. Normalize only above unity, so the
  // rest-body contribution is continuous locally; no hidden strips.
  I ids[3]={-1,-1,-1};
  for(I i=1;i<JointCount;i++)for(I j=0;j<3;j++){
   if(ids[j]<0||w[i]>w[ids[j]]){for(I k=2;k>j;k--)ids[k]=ids[k-1];ids[j]=i;break;}
  }
  I ws=0;for(I j:ids)if(j>0)ws+=w[j];
  // Fixed guard feather beyond hard rectangle; no weights inside.
  I gate=one;
  if(py<720&&px>=210&&px<=970){
   I dy=ramp(py,633,720);
   I dx=px<250?one-ramp(px,210,250):px>925?ramp(px,925,970):0;
   gate=max(dx,dy);
  }
  I sum=0;
  for(I j=0;j<3;j++){I k=ids[j];if(k<1)continue;
   I wt=times(I(L(w[k])*one/max(ws,one)),gate);v.weights[j+1]={k,wt};sum+=wt;}
  v.weights[0]={Body,one-sum};return v;
 }
 void joint(J id,I parent,I x,I y){bones[id]={parent,canvas(x,y)};}
 void bind(){
  joint(Body,-1,468,745);joint(Chest,Body,460,451);joint(Pelvis,Body,475,752);
  joint(LShoulder,Chest,374,404);joint(LElbow,LShoulder,270,488);joint(LWrist,LElbow,151,478);
  joint(RShoulder,Chest,566,409);joint(RElbow,RShoulder,677,643);joint(RWrist,RElbow,775,750);
  joint(LHip,Pelvis,402,752);joint(LKnee,LHip,313,721);joint(LAnkle,LKnee,392,983);
  joint(RHip,Pelvis,560,840);joint(RKnee,RHip,448,948);joint(RAnkle,RKnee,618,1150);
  joint(LWing,Chest,260,356);joint(LWingTip,LWing,180,491);
  joint(RWing,Chest,695,369);joint(RWingTip,RWing,870,329);
  joint(Tail,Pelvis,788,869);joint(TailTip,Tail,992,773);
  joint(HairL,Body,294,495);joint(HairR,Body,722,471);
  joint(ClothL,Pelvis,306,778);joint(ClothR,Pelvis,685,848);
 }
 static bool occupied(Texture t,I x0,I y0,I x1,I y1){
  x0=max(0,x0-8);y0=max(0,y0-8);x1=min(t.w-1,x1+8);y1=min(t.h-1,y1+8);
  for(I y=y0;y<=y1;y++)for(I x=x0;x<=x1;x++)if(t.pixels[y*t.stride+x]>>24)return true;
  return false;
 }
 bool init(Texture tex){
  ready=false;
  if(!valid(tex)||tex.w!=modelW||tex.h!=modelH)return false;
  bind();I vi=0,ti=0;
  for(I y=0;y<=ny;y++)for(I x=0;x<=nx;x++)
   vertices[vi++]=vertex({I(L(modelW)*x*one/nx),I(L(modelH)*y*one/ny)});
  for(I y=0;y<ny;y++)for(I x=0;x<nx;x++){
   if(!occupied(tex,modelW*x/nx,modelH*y/ny,(modelW*(x+1)+nx-1)/nx,(modelH*(y+1)+ny-1)/ny))continue;
   I b=y*(nx+1)+x;tris[ti++]={b,b+1,b+nx+2};tris[ti++]={b,b+nx+2,b+nx+1};
  }
  if(!ti)return false;
  layer={tex,vertices,vi,tris,ti,0,256,{},true};
  return ready=true;
 }
 // One authored asymmetric wingbeat with forward weight-shift,
 // knee recoil, arm-led balance and a delayed tail/cloth follow.
 void evaluate(I ms){
  ms=clamp(ms,0,duration);for(I i=0;i<JointCount;i++)pose[i]=Pose{};
  constexpr Key lift[]={{0,0},{280,-3800},{660,11300},{1030,8500},{1450,-2400},{2000,0}};
  constexpr Key roll[]={{0,0},{210,4000},{580,-5300},{910,7100},{1420,-1700},{2000,0}};
  constexpr Key follow[]={{0,0},{360,-3000},{820,7000},{1190,4600},{1580,-3500},{2000,0}};
  I l=sample(lift,6,ms),r=sample(roll,6,ms),f=sample(follow,6,ms);
  pose[Chest].move={I(L(q(6))*r/10000),I(L(q(5))*f/10000)};
  pose[Chest].angle=r/12;pose[Pelvis].move={I(-L(q(5))*r/10000),I(L(q(7))*l/10000)};
  pose[Pelvis].angle=-r/10;
  pose[LShoulder].angle=-r/4;pose[LElbow].angle=-l/3;pose[LWrist].angle=r/2;
  pose[RShoulder].angle=l/5;pose[RElbow].angle=-r/3;pose[RWrist].angle=f/3;
  pose[LHip].angle=-r/6;pose[LKnee].angle=-l/3;pose[LAnkle].angle=f/3;
  pose[RHip].angle=r/5;pose[RKnee].angle=l/3;pose[RAnkle].angle=-f/3;
  pose[LWing].angle=-l/3;pose[LWingTip].angle=-f/5;
  pose[RWing].angle=l/3;pose[RWingTip].angle=f/5;
  pose[Tail].angle=-f/4;pose[TailTip].angle=r/3;
  pose[HairL].angle=f/6;pose[HairR].angle=-f/5;
  pose[ClothL].angle=f/3;pose[ClothR].angle=-r/3;
  for(I i=LShoulder;i<=RWrist;i++)pose[i].angle=pose[i].angle*190/100;
  for(I i=LHip;i<=RAnkle;i++)pose[i].angle=pose[i].angle*106/100;
  for(I i=LWing;i<=RWingTip;i++)pose[i].angle=pose[i].angle*130/100;
  for(I i=Tail;i<=TailTip;i++)pose[i].angle=pose[i].angle*190/100;
  for(I i=HairL;i<=ClothR;i++)pose[i].angle=pose[i].angle*180/100;
 }
 bool draw(const Surface& s,I ms,Stats& st){
  if(!ready||!s.pixels||s.stride<s.w||s.w<1||s.h<1||s.w>2048||s.h>2048||s.modelW!=modelW||s.modelH!=modelH)return false;
  evaluate(ms);
  if(!solve(bones,pose,JointCount,world,skin))return false;
  for(I y=0;y<s.h;y++)for(I x=0;x<s.w;x++)s.pixels[y*s.stride+x]=0;
  return render(s,&layer,1,skin,JointCount,scratch,vertexCap,order,st);
 }
};
}
