#pragma once
#include "fullrig_runtime.h"
// P21 seated release/reach: newly authored leading-arm plate only.
// Original face, classic seated body, opposite hand, legs, and hidden
// background remain the existing drawing. The authored K05 arm is
// a semantic layer, driven by P20's real shoulder/elbow/wrist rig.
// All resources/arenas supplied by caller. No image decoder or heap.
namespace reachrig {
using namespace fullrig;
struct Source {
 Texture tex{};I x{},y{}; // registered 1055x1491 source crop origin
 V shoulder{},elbow{},wrist{},palm{};
};
struct Plan {I nx{},ny{},vertices{},triangles{};};
inline Plan plan(const Source& s){
 I x=max(2,(s.tex.w+17)/18),y=max(2,(s.tex.h+17)/18);
 return {x,y,(x+1)*(y+1),2*x*y};
}
inline I absI(I x){return x<0?-x:x;}
inline I ramp(I x,I a,I b){return fullrig::ramp(x,a,b);}
inline I distanceAlong(V p,V o,V axis){
 V v=minus(p,o);I ax=absI(axis.x),ay=absI(axis.y);
 I length=max(ax,ay)+min(ax,ay)*3/8;
 if(!length)return 0;
 return I((L(v.x)*axis.x+L(v.y)*axis.y)/length);
}
inline Vertex weight(const Source& s,V p,V uv){
 V upper=minus(s.elbow,s.shoulder),hand=minus(s.palm,s.wrist);
 I up=ramp(distanceAlong(p,s.shoulder,upper),-q(16),q(58));
 I low=ramp(s.elbow.x-p.x,-q(39),q(48));
 I wrist=ramp(distanceAlong(p,s.wrist,hand),-q(16),q(16));
 I w3=times(times(up,low),wrist),w2=times(times(up,low),one-wrist),w1=times(up,one-low);
 Vertex v=rigid(p,uv,0);v.weights[0].weight=one-w1-w2-w3;
 v.weights[1]={1,w1};v.weights[2]={2,w2};v.weights[3]={3,w3};return v;
}
struct Beat {
 static constexpr I duration=3900;
 I shoulder{},elbow{},wrist{},visibility{};
 static Beat at(I t){
  t=clamp(t,0,duration);
  // Anticipation and upper arm first; lower arm follows; fingers
  // remain the original coherent generated illustration, no finger
  // sprites or hand crossfade. Exact authored reach at 1500ms.
  constexpr Key sh[]={{0,-17000},{230,-18000},{1160,0},{1500,0},{1900,2500},{2350,0},{2760,-3200},{3600,-17000},{3900,-17000}};
  constexpr Key el[]={{0,-51000},{270,-51000},{1250,0},{1500,0},{1850,2500},{2350,0},{2860,-10000},{3650,-51000},{3900,-51000}};
  constexpr Key wr[]={{0,9000},{350,10500},{1350,0},{1500,0},{1780,-4300},{2050,3600},{2400,0},{3320,6500},{3900,9000}};
  constexpr Key v[]={{0,0},{170,0},{620,one},{3050,one},{3650,0},{3900,0}};
  return {sample(sh,9,t),sample(el,9,t),sample(wr,9,t),sample(v,6,t)};
 }
};
struct Runtime {
 Source src{};Bone bones[4]{};fullrig::Pose poses[4]{};Affine world[4]{},skin[4]{};
 Layer layer{};ScreenVertex* scratch{};I cap{};bool ready{};
 bool init(const Source& s,Vertex* verts,I vn,Triangle* tris,I tn,ScreenVertex* ss,I sn){
  ready=false;if(!valid(s.tex)||!verts||!tris||!ss)return false;
  Plan g=plan(s);if(g.vertices>vn||g.triangles>tn||g.vertices>sn)return false;
  src=s;bones[0]={-1,s.shoulder};bones[1]={0,s.shoulder};
  bones[2]={1,s.elbow};bones[3]={2,s.wrist};
  I vi=0,ti=0;
  for(I y=0;y<=g.ny;y++)for(I x=0;x<=g.nx;x++){
   V uv{I(L(s.tex.w)*x*one/g.nx),I(L(s.tex.h)*y*one/g.ny)};
   verts[vi++]=weight(s,plus(point(s.x,s.y),uv),uv);
  }
  for(I y=0;y<g.ny;y++)for(I x=0;x<g.nx;x++){
   if(!occupied(s.tex,s.tex.w*x/g.nx,s.tex.h*y/g.ny,
       (s.tex.w*(x+1)+g.nx-1)/g.nx,(s.tex.h*(y+1)+g.ny-1)/g.ny))continue;
   I a=y*(g.nx+1)+x;tris[ti++]={a,a+1,a+g.nx+2};tris[ti++]={a,a+g.nx+2,a+g.nx+1};
  }
  if(!ti)return false;
  layer={s.tex,verts,vi,tris,ti,20,256,{},true};scratch=ss;cap=sn;ready=true;return true;
 }
 bool solveAt(I time,const Affine* body=nullptr){
  if(!ready)return false;
  Beat b=Beat::at(time);for(fullrig::Pose& p:poses)p=fullrig::Pose{};
  poses[1].angle=b.shoulder;poses[2].angle=b.elbow;poses[3].angle=b.wrist;
  if(!solve(bones,poses,4,world,skin))return false;
  // Optional parent attachment: caller may supply body posture
  // model-space affine (neutral is exact identity). All descendants
  // inherit it; the isolated arm does not rotate around the whole PNG.
  if(body)for(I i=0;i<4;i++){world[i]=Affine::multiply(*body,world[i]);skin[i]=Affine::multiply(*body,skin[i]);}
  return true;
 }
 V palm()const{return skin[3].map(src.palm);}
 static I lapTop(I x){
  // Same original foreground lap seam as the P17 registered arm.
  // Only the new arm behind this contour is suppressed.
  constexpr I knot[]={155,205,260,330,400,500,575,650,710};
  constexpr I ys[]={740,691,666,652,660,662,638,605,590};
  I i=0;while(i<7&&x>knot[i+1])i++;
  I t=clamp((x-knot[i])*one/(knot[i+1]-knot[i]),0,one);
  return ys[i]+times(ys[i+1]-ys[i],t);
 }
 // Arm temporary is a transparent surface with the same model viewport
 // as the real desktop destination. On failure we do not touch dst.
 bool drawArm(const Surface& dst,const Surface& temp,I time,Stats& stats,const Affine* body=nullptr){
  if(!ready||!dst.pixels||!temp.pixels||dst.pixels==temp.pixels||dst.w!=temp.w||dst.h!=temp.h||
     dst.w<1||dst.h<1||dst.w>2048||dst.h>2048||dst.stride<dst.w||temp.stride<temp.w||
     dst.modelW!=1055||dst.modelH!=1491||!MoonRuntime::sameView(dst,temp))return false;
  Beat b=Beat::at(time);if(!b.visibility)return true;
  if(!solveAt(time,body))return false;
  for(I y=0;y<temp.h;y++)for(I x=0;x<temp.w;x++)temp.pixels[y*temp.stride+x]=0;
  I ord=0;layer.opacity=256;
  if(!render(temp,&layer,1,skin,4,scratch,cap,&ord,stats))return false;
  I vw=dst.viewW?dst.viewW:dst.w,vh=dst.viewH?dst.viewH:dst.h;
  // Reveal the opaque new arm from behind the existing hair/upper
  // torso instead of fading the whole visible sleeve. The moving depth
  // boundary clears the shoulder last; the true foreground lap contour
  // is independent. Only the narrow occlusion edge is feathered.
  I edgeX=235+I(L(b.visibility)*255/one);
  for(I y=0;y<dst.h;y++){
   I sy=I(L(2*(y-dst.top)+1)*1491/(2*vh));
   for(I x=0;x<dst.w;x++){
    U p=temp.pixels[y*temp.stride+x];if(!(p>>24))continue;
    I sx=I(L(2*(x-dst.left)+1)*1055/(2*vw));
    I gate=I(L(clamp(lapTop(sx)-sy,0,18))*256/18);
    // The pin at the upper sleeve remains under the original hair,
    // while the near lap is a true foreground occluder.
    I hair=clamp((edgeX-sx)*256/18,0,256);
    I opacity=gate*hair/256;
    if(opacity){U& q=dst.pixels[y*dst.stride+x];q=fullrig::over(fullrig::mix(0,p,opacity),q);}
   }
  }
  return true;
 }
};
} // namespace reachrig
