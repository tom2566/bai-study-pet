#pragma once
#include "fullrig.h"
// Experimental key-art bridge. One geometric surface, two independently
// registered texture coordinate sets. No whole-picture fade/transparency
// interpolation: registration is per semantic layer, root/head may keep
// the original texture, and topology/coverage failures reject the frame.
// Resource allocation and art correspondence are deliberately external.
namespace bridge {
using namespace fullrig;
enum TextureMode {RegisteredSurface,KeepFirst,KeepSecond};
struct PairVertex {
 V a{},b{},uvA{},uvB{};  // key-local canonical positions, atlas-pixel UV
 Influence weights[4]{};
};
inline PairVertex rigidPair(V a,V b,V ua,V ub,I bone){
 PairVertex v{};v.a=a;v.b=b;v.uvA=ua;v.uvB=ub;v.weights[0]={bone,one};return v;
}
struct LayerPair {
 Texture first{},second{};
 const PairVertex* verts{};I vertices{};
 const Triangle* tris{};I triangles{};
 I order{},opacityA{256},opacityB{256};
 TextureMode mode{RegisteredSurface};
 // Authoring rejection limit for substantial coverage mismatches of
 // a supposedly shared surface. This is measured after geometry
 // registration at normal/large render size, not just mask dimensions.
 I maxMismatchPermille{60};bool filter{true};
 Texture clipA{},clipB{}; // explicit known UV alpha masks, optional
};
struct PairScreen {I x{},y{},u0{},v0{},u1{},v1{};};
struct Quality {
 I layers{},triangles{},badIndex{},inverted{},clipped{},pixels{};
 I coverageCompared{},coverageMismatch{},rejectedLayers{};
 I maxMismatchPermille{};
 // Strict candidate gate: no unknown topology / flipped triangles.
 bool accepted()const{return !badIndex&&!inverted&&!rejectedLayers;}
};
inline I eased(I phase){I t=clamp(phase,0,one);return times(times(t,t),3*one-2*t);}
inline V blendPoint(V a,V b,I u){return {lerp(a.x,b.x,u),lerp(a.y,b.y,u)};}
inline bool pointAt(const PairVertex& p,I phase,const Affine* skin,I bones,V& out){
 if(!skin||bones<1||bones>maxBones)return false;
 Vertex v{};v.rest=blendPoint(p.a,p.b,phase);
 for(I i=0;i<4;i++)v.weights[i]=p.weights[i];
 return deform(v,skin,bones,out);
}
inline bool projectPair(const Surface& f,const PairVertex& p,I phase,const Affine* skin,I bones,PairScreen& s){
 V k{};if(!pointAt(p,phase,skin,bones,k)||f.modelW<1||f.modelH<1)return false;
 I w=f.viewW?f.viewW:f.w,h=f.viewH?f.viewH:f.h;
 s={f.left*256+I(L(k.x)*w/(L(f.modelW)*256)),
    f.top*256+I(L(k.y)*h/(L(f.modelH)*256)),p.uvA.x,p.uvA.y,p.uvB.x,p.uvB.y};
 return s.x>-q(16)&&s.x<q(16)&&s.y>-q(16)&&s.y<q(16);
}
inline L edge(const PairScreen& a,const PairScreen& b,I x,I y){
 return L(b.x-a.x)*(y-a.y)-L(b.y-a.y)*(x-a.x);
}
inline bool topLeft(const PairScreen& a,const PairScreen& b){return b.y<a.y||(b.y==a.y&&b.x>a.x);}
struct Grad{I ux{},uy{},vx{},vy{};};
inline Grad deriv(const PairScreen& a,const PairScreen& b,const PairScreen& c,L area,bool second){
 I u0=second?a.u1:a.u0,u1=second?b.u1:b.u0,u2=second?c.u1:c.u0;
 I v0=second?a.v1:a.v0,v1=second?b.v1:b.v0,v2=second?c.v1:c.v0;
 return {I((-L(c.y-b.y)*u0-L(a.y-c.y)*u1-L(b.y-a.y)*u2)*64/area),
         I(( L(c.x-b.x)*u0+L(a.x-c.x)*u1+L(b.x-a.x)*u2)*64/area),
         I((-L(c.y-b.y)*v0-L(a.y-c.y)*v1-L(b.y-a.y)*v2)*64/area),
         I(( L(c.x-b.x)*v0+L(a.x-c.x)*v1+L(b.x-a.x)*v2)*64/area)};
}
inline U sample(const Texture& t,I u,I v,const Grad& g,bool filter){
 if(!filter)return bilinear(t,u,v);
 U a=bilinear(t,u-g.ux-g.uy,v-g.vx-g.vy),b=bilinear(t,u+g.ux-g.uy,v+g.vx-g.vy);
 U c=bilinear(t,u-g.ux+g.uy,v-g.vx+g.vy),d=bilinear(t,u+g.ux+g.uy,v+g.vx+g.vy);
 return mix(mix(a,b,128),mix(c,d,128),128);
}
inline U clipped(U p,const Texture& mask,I u,I v){
 if(!valid(mask))return p;
 I a=bilinear(mask,u,v)>>24;return mix(0,p,a+(a==255));
}
inline void drawTriangle(const Surface& f,const LayerPair& l,const PairScreen& a,const PairScreen& b,
                         const PairScreen& c,I phase,Quality& st,I& compared,I& mismatch){
 L ar=edge(a,b,c.x,c.y);if(ar<=0){st.inverted++;return;}st.triangles++;
 I x0=ceil256(min(a.x,min(b.x,c.x))-128),x1=floor256(max(a.x,max(b.x,c.x))-128);
 I y0=ceil256(min(a.y,min(b.y,c.y))-128),y1=floor256(max(a.y,max(b.y,c.y))-128);
 if(x0<0||y0<0||x1>=f.w||y1>=f.h)st.clipped++;
 x0=max(0,x0);x1=min(f.w-1,x1);y0=max(0,y0);y1=min(f.h-1,y1);
 if(x0>x1||y0>y1)return;
 bool i0=topLeft(b,c),i1=topLeft(c,a),i2=topLeft(a,b);
 bool filter=l.filter&&(f.viewH?f.viewH:f.h)<700;
 // A and B share the exact same geometric triangle but not necessarily
 // the same UV derivative. The original art remains premultiplied.
 Grad ga=filter?deriv(a,b,c,ar,false):Grad{},gb=filter?deriv(a,b,c,ar,true):Grad{};
 constexpr L unit=1LL<<20;
 I k=clamp((phase+128)>>8,0,256),op=clamp(l.opacityA+(l.opacityB-l.opacityA)*phase/one,0,256);
 for(I y=y0;y<=y1;y++)for(I x=x0;x<=x1;x++){
  I px=x*256+128,py=y*256+128;L e0=edge(b,c,px,py),e1=edge(c,a,px,py),e2=edge(a,b,px,py);
  if(e0<0||e1<0||e2<0||(!e0&&!i0)||(!e1&&!i1)||(!e2&&!i2))continue;
  L w0=e0*unit/ar,w1=e1*unit/ar,w2=unit-w0-w1;
  auto value=[&](I aa,I bb,I cc){return I((w0*aa+w1*bb+w2*cc)/unit);};
  U p=0;
  if(l.mode!=KeepSecond){
   I u=value(a.u0,b.u0,c.u0),v=value(a.v0,b.v0,c.v0);
   p=clipped(sample(l.first,u,v,ga,filter),l.clipA,u,v);
  }
  if(l.mode!=KeepFirst){
   I u=value(a.u1,b.u1,c.u1),v=value(a.v1,b.v1,c.v1);
   U q=clipped(sample(l.second,u,v,gb,filter),l.clipB,u,v);
   if(l.mode==KeepSecond)p=q;
   else{
    I aa=p>>24,ab=q>>24;
    // Low-alpha edge AA does not fail a material match. A whole
    // visible hand/boot with no counterpart does, even if the
    // numerical triangle map happens to remain nonfolding.
    if(max(aa,ab)>96){compared++;if(min(aa,ab)<24)mismatch++;}
    p=mix(p,q,k);
   }
  }
  if(op!=256)p=mix(0,p,op);
  if(p>>24){U& d=f.pixels[y*f.stride+x];d=over(p,d);st.pixels++;}
 }
}
inline bool validLayer(const LayerPair& l,I scratchCount){
 return l.vertices>=3&&l.vertices<=scratchCount&&l.verts&&l.tris&&l.triangles>0&&
        (l.mode==RegisteredSurface||l.mode==KeepFirst||l.mode==KeepSecond)&&
        (l.mode==KeepSecond||valid(l.first))&&(l.mode==KeepFirst||valid(l.second))&&
        l.maxMismatchPermille>=0&&l.maxMismatchPermille<=1000;
}
// Render into caller-owned TEMPORARY PM storage. Caller may present it
// only if quality.accepted() and its geometry was already approved at
// supported sizes. Incomplete generated art therefore never causes a
// half-drawn visible desktop frame; caller retains the prior safe path.
inline bool render(const Surface& f,const LayerPair* layers,I n,I phase,const Affine* skin,I bones,
                   PairScreen* scratch,I scratchCount,I* order,Quality& quality){
 if(!f.pixels||f.w<1||f.h<1||f.stride<f.w||f.w>2048||f.h>2048||f.modelW<1||f.modelH<1||
    !layers||n<1||n>maxLayers||!skin||bones<1||bones>maxBones||!scratch||!order)return false;
 phase=clamp(phase,0,one);
 for(I i=0;i<n;i++){
  I j=i;while(j>0&&layers[order[j-1]].order>layers[i].order){order[j]=order[j-1];j--;}order[j]=i;
 }
 for(I k=0;k<n;k++){
  const LayerPair& l=layers[order[k]];
  if(!validLayer(l,scratchCount)){quality.badIndex++;return false;}
  if(!l.opacityA&&!l.opacityB)continue;
  for(I i=0;i<l.vertices;i++)if(!projectPair(f,l.verts[i],phase,skin,bones,scratch[i])){quality.badIndex++;return false;}
  I seen=0,different=0;
  for(I i=0;i<l.triangles;i++){
   Triangle t=l.tris[i];
   if(t.a<0||t.b<0||t.c<0||t.a>=l.vertices||t.b>=l.vertices||t.c>=l.vertices){quality.badIndex++;return false;}
   drawTriangle(f,l,scratch[t.a],scratch[t.b],scratch[t.c],phase,quality,seen,different);
  }
  quality.coverageCompared+=seen;quality.coverageMismatch+=different;quality.layers++;
  I rate=seen?I(L(different)*1000/seen):0;
  quality.maxMismatchPermille=max(quality.maxMismatchPermille,rate);
  if(l.mode==RegisteredSurface&&rate>l.maxMismatchPermille){quality.rejectedLayers++;return false;}
  if(quality.inverted)return false;
 }
 return quality.accepted();
}
inline bool clearRender(const Surface& f,const LayerPair* layers,I n,I phase,const Affine* skin,I bones,
                        PairScreen* scratch,I cap,I* order,Quality& st){
 if(!f.pixels||f.w<1||f.h<1||f.w>2048||f.h>2048||f.stride<f.w)return false;
 for(I y=0;y<f.h;y++)for(I x=0;x<f.w;x++)f.pixels[y*f.stride+x]=0;
 return render(f,layers,n,phase,skin,bones,scratch,cap,order,st);
}
// World-sized face anchor. The canvas remains uniformly scaled; x/y
// viewport size is chosen from one physical scale. If resulting art
// exceeds the available window, caller must choose a larger bounded
// canvas or reject, never distort the face into the square flight cell.
struct Registration {
 V faceA{},faceB{};I modelW{},modelH{};
 V anchor(I phase)const{return blendPoint(faceA,faceB,clamp(phase,0,one));}
 bool fit(Surface& s,I displayHeight,I anchorX,I anchorY,I phase)const{
  if(modelW<1||modelH<1||displayHeight<1||displayHeight>2048)return false;
  s.modelW=modelW;s.modelH=modelH;s.viewH=displayHeight;s.viewW=I((L(modelW)*displayHeight+modelH/2)/modelH);
  V p=anchor(phase);
  s.left=anchorX-I((L(p.x)*s.viewW+L(modelW)*half)/(L(modelW)*one));
  s.top=anchorY-I((L(p.y)*s.viewH+L(modelH)*half)/(L(modelH)*one));
  return true;
 }
};
} // namespace bridge
