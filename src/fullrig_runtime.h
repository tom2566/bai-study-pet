#pragma once
#include "fullrig_scene.h"
// Optional resource-loader-independent adapter for Win32 Frame::draw.
// Caller retains ownership of source texture/pin planes and allocates a
// mesh arena once. No STL, CRT math, file I/O or allocation in this code.
namespace fullrig {
struct PinView {const unsigned char* pixels{};I w{},h{},stride{};};
struct MoonLayerSource {
 Part part{Base};Texture tex{};I x{},y{},drawOrder{};
 PinView pin{}; // 0 = fixed parent; 255 = normal weighted deformation
};
struct GridPlan {I nx{},ny{},vertices{},triangles{};};
inline GridPlan plan(const MoonLayerSource& a){
 I spacing=a.pin.pixels?20:39;
 I nx=a.part==Base?1:max(2,(a.tex.w+spacing-1)/spacing);
 I ny=a.part==Base?1:max(2,(a.tex.h+spacing-1)/spacing);
 return {nx,ny,(nx+1)*(ny+1),2*nx*ny};
}
inline I pinSample(const PinView& t,V uv){
 if(!t.pixels||t.w<1||t.h<1||t.stride<t.w)return one;
 I u=clamp(uv.x-half,0,q(t.w-1)),v=clamp(uv.y-half,0,q(t.h-1));
 I x=u/one,y=v/one,xx=min(x+1,t.w-1),yy=min(y+1,t.h-1);
 I ax=u-x*one,ay=v-y*one;
 I a=lerp(I(t.pixels[y*t.stride+x])*257,I(t.pixels[y*t.stride+xx])*257,ax);
 I b=lerp(I(t.pixels[yy*t.stride+x])*257,I(t.pixels[yy*t.stride+xx])*257,ax);
 return clamp(lerp(a,b,ay),0,one);
}
inline I fixedParent(Part p){
 switch(p){
 case LWing:case RWing:return Chest;
 case Tail:return Pelvis;
 case LHair:case RHair:case Ahoge:return Head;
 default:return Root;
 }
}
inline Vertex pinVertex(Vertex v,I factor,I parent){
 I sum=0,index=-1;
 for(I i=0;i<4;i++){
  if(v.weights[i].bone==parent){index=i;continue;}
  v.weights[i].weight=times(v.weights[i].weight,factor);sum+=v.weights[i].weight;
 }
 if(index<0){for(I i=0;i<4;i++)if(!v.weights[i].weight){index=i;break;}}
 if(index>=0)v.weights[index]={parent,one-sum};
 return v;
}
// Conservative source alpha occupancy. Transparent atlas cells need no
// triangles; include an eight-texel margin for the smallest supported
// display and four-point filter, so no visible edge can be discarded.
inline bool occupied(const Texture& tex,I x0,I y0,I x1,I y1){
 x0=max(0,x0-8);y0=max(0,y0-8);x1=min(tex.w-1,x1+8);y1=min(tex.h-1,y1+8);
 for(I y=y0;y<=y1;y++)for(I x=x0;x<=x1;x++)if(tex.pixels[y*tex.stride+x]>>24)return true;
 return false;
}
inline bool makeGrid(const MoonLayerSource& source,Layer& layer,
 Vertex* verts,I vertCapacity,Triangle* tris,I triCapacity){
 if(!valid(source.tex)||source.x<0||source.y<0||source.x+source.tex.w>1055||source.y+source.tex.h>1491)return false;
 GridPlan g=plan(source);if(!verts||!tris||g.vertices>vertCapacity||g.triangles>triCapacity)return false;
 if(source.pin.pixels&&(source.pin.w!=source.tex.w||source.pin.h!=source.tex.h||source.pin.stride<source.pin.w))return false;
 I vi=0,ti=0;
 for(I y=0;y<=g.ny;y++)for(I x=0;x<=g.nx;x++){
  V uv{I(L(source.tex.w)*x*one/g.nx),I(L(source.tex.h)*y*one/g.ny)};
  Vertex v=moonVertex(source.part,plus(point(source.x,source.y),uv),uv);
  if(source.pin.pixels)v=pinVertex(v,pinSample(source.pin,uv),fixedParent(source.part));
  verts[vi++]=v;
 }
 for(I y=0;y<g.ny;y++)for(I x=0;x<g.nx;x++){
  if(!occupied(source.tex,source.tex.w*x/g.nx,source.tex.h*y/g.ny,
    (source.tex.w*(x+1)+g.nx-1)/g.nx,(source.tex.h*(y+1)+g.ny-1)/g.ny))continue;
  I b=y*(g.nx+1)+x;
  tris[ti++]={b,b+1,b+g.nx+2};tris[ti++]={b,b+g.nx+2,b+g.nx+1};
 }
 if(!ti)return false;
 layer={source.tex,verts,g.vertices,tris,ti,source.drawOrder,256,{},true};
 return true;
}
struct MoonRuntime {
 Layer layers[maxLayers]{};I count{},lastTime{},meshVertices{},meshTriangles{},largestLayer{};
 Pose poses[MoonBoneCount]{};Affine world[MoonBoneCount]{},skin[MoonBoneCount]{};
 I order[maxLayers]{};MoonMotion motion{};
 ScreenVertex* scratch{};I scratchCount{};
 I baseIndex{-1};Surface cached{};Stats cachedStats{};
 bool init(const MoonLayerSource* src,I n,Vertex* va,I vc,Triangle* ta,I tc,ScreenVertex* sa,I sc){
  count=0;meshVertices=meshTriangles=largestLayer=0;baseIndex=-1;cached={};cachedStats={};
  I baseCount=0;
  if(!src||n<1||n>maxLayers||!va||!ta||!sa)return false;
  for(I i=0;i<n;i++){
   GridPlan p=plan(src[i]);
   if(!makeGrid(src[i],layers[i],va+meshVertices,vc-meshVertices,ta+meshTriangles,tc-meshTriangles))return false;
   meshVertices+=p.vertices;meshTriangles+=layers[i].triangleCount;largestLayer=max(largestLayer,p.vertices);
   if(src[i].part==Base){baseIndex=i;baseCount++;}
   I j=i;while(j>0&&layers[order[j-1]].drawOrder>layers[i].drawOrder){order[j]=order[j-1];j--;}order[j]=i;
  }
  if(baseCount!=1)baseIndex=-1;
  if(sc<largestLayer)return false;
  count=n;scratch=sa;scratchCount=sc;restart();return true;
 }
 void restart(){motion.reset();lastTime=0;}
 // Bake the one already source-composited stationary base plane at
 // the current view size. Its PM texels are exactly the same as those
 // produced by the direct triangle rasterizer. Rebuild on resize.
 bool bakeBase(Surface frame,U* pixels,I capacity){
  cached={};cachedStats={};
  if(baseIndex<0||!pixels||frame.w<1||frame.h<1||frame.stride<frame.w||
     L(frame.stride)*frame.h>capacity||frame.w>2048||frame.h>2048)return false;
  for(I i=0;i<MoonBoneCount;i++)poses[i]=Pose{};
  if(!solve(moonBones,poses,MoonBoneCount,world,skin))return false;
  frame.pixels=pixels;
  for(I y=0;y<frame.h;y++)for(I x=0;x<frame.w;x++)pixels[y*frame.stride+x]=0;
  I single=0;
  if(!render(frame,&layers[baseIndex],1,skin,MoonBoneCount,scratch,scratchCount,&single,cachedStats))return false;
  cached=frame;return true;
 }
 static bool sameView(const Surface& a,const Surface& b){
  return a.w==b.w&&a.h==b.h&&a.modelW==b.modelW&&a.modelH==b.modelH&&
         a.left==b.left&&a.top==b.top&&a.viewW==b.viewW&&a.viewH==b.viewH;
 }
 static bool neutral(const Affine& a){return a.a==one&&a.b==0&&a.c==0&&a.d==one&&!a.x&&!a.y;}
 // A decreasing seek restarts simulation from neutral. Dropped renders
 // or variable cadence use the same fixed-step track samples.
 bool draw(const Surface& frame,I ms,Stats& stats,bool clear=true){
  if(!count||!frame.pixels||frame.w<1||frame.h<1||frame.w>2048||frame.h>2048||frame.stride<frame.w)return false;
  ms=clamp(ms,0,MoonMotion::duration);
  if(ms<lastTime)restart();lastTime=ms;
  motion.evaluate(ms,poses);
  if(!solve(moonBones,poses,MoonBoneCount,world,skin))return false;
  if(clear)for(I y=0;y<frame.h;y++)for(I x=0;x<frame.w;x++)frame.pixels[y*frame.stride+x]=0;
  if(cached.pixels&&sameView(frame,cached)&&baseIndex>=0&&neutral(skin[Root])){
   // Draw-order guard: moving wings/tail behind cached body, ahoge
   // above it. Over cached PM is byte-exact with direct base raster.
   for(I i=0;i<count;i++){
    I l=order[i];
    if(l==baseIndex){
     for(I y=0;y<frame.h;y++)for(I x=0;x<frame.w;x++){
      U p=cached.pixels[y*cached.stride+x];if(p>>24){U& d=frame.pixels[y*frame.stride+x];d=over(p,d);}
     }
     stats.layers+=cachedStats.layers;stats.triangles+=cachedStats.triangles;
     stats.pixels+=cachedStats.pixels;stats.clipped+=cachedStats.clipped;
    }else{
     I single=0;
     if(!render(frame,&layers[l],1,skin,MoonBoneCount,scratch,scratchCount,&single,stats))return false;
    }
   }
   return !stats.invalid&&!stats.inverted;
  }
  return render(frame,layers,count,skin,MoonBoneCount,scratch,scratchCount,order,stats);
 }
};
} // namespace fullrig
