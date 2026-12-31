#pragma once
// Original, dependency-free fixed-point 2D rig experiment. This is not
// a Cubism file parser or SDK. The pose, skinning and raster stages are
// independent and have no allocation or platform dependencies.
namespace fullrig {
using I=int;using U=unsigned int;using L=long long;
static_assert(sizeof(I)==4&&sizeof(U)==4&&sizeof(L)==8,"rig fixed point types");
constexpr I one=65536,half=32768,pi=205887,tau=411775;
inline I min(I a,I b){return a<b?a:b;}inline I max(I a,I b){return a>b?a:b;}
inline I clamp(I a,I b,I c){return min(max(a,b),c);}
constexpr I q(I a){return a*one;}
inline I times(I a,I b){return I(L(a)*b/one);}
inline I lerp(I a,I b,I t){return a+times(b-a,t);}
struct V {I x{},y{};};
inline V point(I x,I y){return {q(x),q(y)};}
inline V plus(V a,V b){return {a.x+b.x,a.y+b.y};}
inline V minus(V a,V b){return {a.x-b.x,a.y-b.y};}
// Fixed-point angle in radians; range reduction and a Taylor polynomial
// are evaluated only once per bone. Neutral angles are exact.
inline void sineCosine(I a,I& c,I& s){
 a%=tau;if(a>pi)a-=tau;if(a<-pi)a+=tau;
 I sign=1;
 if(a>pi/2){a=pi-a;sign=-1;}else if(a<-pi/2){a=-pi-a;sign=-1;}
 I aa=times(a,a),a4=times(aa,aa),a6=times(a4,aa),a8=times(a6,aa);
 c=sign*(one-aa/2+a4/24-a6/720+a8/40320);
 s=times(a,one-aa/6+a4/120-a6/5040+a8/362880);
}
struct Affine {
 I a{one},b{},c{},d{one},x{},y{};
 V map(V p)const{return {I((L(a)*p.x+L(b)*p.y)/one+x),I((L(c)*p.x+L(d)*p.y)/one+y)};}
 static Affine multiply(const Affine& p,const Affine& r){
  V t=p.map({r.x,r.y});
  return {I((L(p.a)*r.a+L(p.b)*r.c)/one),I((L(p.a)*r.b+L(p.b)*r.d)/one),
          I((L(p.c)*r.a+L(p.d)*r.c)/one),I((L(p.c)*r.b+L(p.d)*r.d)/one),t.x,t.y};
 }
 static Affine translation(V p){return {one,0,0,one,p.x,p.y};}
};
struct Bone {
 I parent{-1};V pivot{}; // pivot in canonical source art, not atlas texels
};
struct Pose {
 I angle{};V move{};I scaleX{one},scaleY{one};
};
constexpr I maxBones=96,maxLayers=96;
// Rest pivots are canonical model points. Parent transform propagates
// to children. Skin matrix includes inverse rest translation, so rest
// skinning is exactly the identity even along a deep joint chain.
inline bool solve(const Bone* bones,const Pose* pose,I n,Affine* world,Affine* skin){
 if(!bones||!pose||!world||!skin||n<1||n>maxBones)return false;
 for(I i=0;i<n;i++){
  I parent=bones[i].parent;const Pose& p=pose[i];
  if(parent>=i||parent<-1||p.scaleX<=0||p.scaleY<=0||p.scaleX>q(4)||p.scaleY>q(4))return false;
  V offset=parent>=0?minus(bones[i].pivot,bones[parent].pivot):bones[i].pivot;
  V t=plus(offset,p.move);I c,s;sineCosine(p.angle,c,s);
  Affine local{times(c,p.scaleX),-times(s,p.scaleY),times(s,p.scaleX),times(c,p.scaleY),t.x,t.y};
  world[i]=parent<0?local:Affine::multiply(world[parent],local);
  V pivot=bones[i].pivot;
  skin[i]=Affine::multiply(world[i],Affine::translation({-pivot.x,-pivot.y}));
 }
 return true;
}
// Cubic Hermite channels. Values and velocity (value units / second)
// are Q16; zero endpoint tangents are the deliberately eased default.
// Time is integer ms, independent of paint frequency.
struct Key {I ms,value,inVelocity{},outVelocity{};};
inline I sample(const Key* keys,I n,I ms){
 if(!keys||n<=0)return 0;
 if(ms<=keys[0].ms)return keys[0].value;
 if(ms>=keys[n-1].ms)return keys[n-1].value;
 I lo=0,hi=n-1;
 while(hi-lo>1){I m=(lo+hi)/2;if(keys[m].ms<=ms)lo=m;else hi=m;}
 const Key& a=keys[lo];const Key& b=keys[hi];I dt=b.ms-a.ms;
 if(dt<=0)return b.value;
 I t=I(L(ms-a.ms)*one/dt),t2=times(t,t),t3=times(t2,t);
 I h00=2*t3-3*t2+one,h10=t3-2*t2+t,h01=-2*t3+3*t2,h11=t3-t2;
 I m0=I(L(a.outVelocity)*dt/1000),m1=I(L(b.inVelocity)*dt/1000);
 return I((L(h00)*a.value+L(h10)*m0+L(h01)*b.value+L(h11)*m1)/one);
}
enum Channel {Angle,MoveX,MoveY,ScaleX,ScaleY};
struct Track {I bone;Channel channel;const Key* keys;I count;};
inline bool animate(Pose* pose,I n,const Track* tracks,I count,I ms){
 if(!pose||n<1||n>maxBones||count<0)return false;
 for(I i=0;i<n;i++)pose[i]=Pose{};
 for(I i=0;i<count;i++){
  const Track& t=tracks[i];
  if(t.bone<0||t.bone>=n||!t.keys||t.count<1)return false;
  I v=sample(t.keys,t.count,ms);Pose& p=pose[t.bone];
  switch(t.channel){
   case Angle:p.angle=v;break;case MoveX:p.move.x=v;break;
   case MoveY:p.move.y=v;break;case ScaleX:p.scaleX=v;break;case ScaleY:p.scaleY=v;break;
   default:return false;
  }
 }
 return true;
}
// A deterministic damped oscillator evaluated at a fixed 8 ms cadence.
// Advancing on dropped or irregular paint frames gives identical state
// at a shared clock time. Sample input at simulation time, not paint time.
struct Spring {
 I value{},velocity{},clock{};
 I stiffness{q(95)},damping{q(17)},limitValue{q(2)},limitVelocity{q(12)};
 void reset(I ms,I target){clock=ms;value=target;velocity=0;}
 template<class Target> void advance(I ms,const Target& target){
  if(ms<clock){reset(ms,target(ms));return;}
  // Long idle suspension is a new clock epoch rather than a huge catch-up.
  if(ms-clock>10000){reset(ms,target(ms));return;}
  while(clock+8<=ms){
   clock+=8;I accel=times(stiffness,target(clock)-value)-times(damping,velocity);
   velocity=clamp(velocity+I(L(accel)*8/1000),-limitVelocity,limitVelocity);
   value=clamp(value+I(L(velocity)*8/1000),-limitValue,limitValue);
  }
 }
};
struct Influence {I bone{-1},weight{};};
struct Vertex {
 V rest{},uv{}; // canonical source position, cropped atlas pixel-edge UV
 Influence weights[4]{};
};
inline Vertex rigid(V rest,V uv,I bone){Vertex v{};v.rest=rest;v.uv=uv;v.weights[0]={bone,one};return v;}
inline bool deform(const Vertex& v,const Affine* skin,I bones,V& out){
 L x=0,y=0;I sum=0;
 for(const Influence& in:v.weights){
  if(!in.weight)continue;
  if(in.bone<0||in.bone>=bones||in.weight<0||in.weight>one)return false;
  V p=skin[in.bone].map(v.rest);x+=L(p.x)*in.weight;y+=L(p.y)*in.weight;sum+=in.weight;
 }
 if(sum!=one)return false;
 out={I(x/one),I(y/one)};return true;
}
struct Triangle {I a,b,c;};
struct Texture {const U* pixels{};I w{},h{},stride{};};
struct Layer {
 Texture tex{};
 const Vertex* vertices{};I vertexCount{};
 const Triangle* triangles{};I triangleCount{};
 I drawOrder{},opacity{256};
 Texture clip{}; // Optional PM alpha mask, same UV coordinates.
 bool filter{true};
};
struct ScreenVertex {I x{},y{},u{},v{};}; // Q8 screen, Q16 UV
struct Surface {U* pixels;I w,h,stride;I modelW,modelH;I left{},top{},viewW{},viewH{};};
struct Stats {I layers{},triangles{},invalid{},inverted{},clipped{},pixels{};};
inline U mix(U a,U b,I w){
 U lo=(((a&0xff00ff)*(256-w)+(b&0xff00ff)*w+0x00800080u)>>8)&0xff00ff;
 U hi=(((a>>8&0xff00ff)*(256-w)+(b>>8&0xff00ff)*w+0x00800080u))&0xff00ff00;
 return lo|hi;
}
inline U over(U f,U b){
 I a=f>>24;if(!a)return b;if(a==255)return f;I inv=255-a;U v=0;
 for(I sh=0;sh<32;sh+=8)v|=U(I((f>>sh)&255)+(I((b>>sh)&255)*inv+127)/255)<<sh;
 return v;
}
inline bool valid(const Texture& t){return t.pixels&&t.w>0&&t.h>0&&t.stride>=t.w;}
inline U texel(const Texture& t,I x,I y){
 if(x<0||y<0||x>=t.w||y>=t.h)return 0;
 return t.pixels[y*t.stride+x];
}
inline I floorQ(I x){return x>=0?x/one:-I((-L(x)+one-1)/one);}
inline U bilinear(const Texture& t,I u,I v){
 if(!valid(t))return 0;
 u-=half;v-=half;I x=floorQ(u),y=floorQ(v);
 I a=(u-x*one)>>8,b=(v-y*one)>>8;
 if(x<-1||y<-1||x>=t.w||y>=t.h)return 0;
 return mix(mix(texel(t,x,y),texel(t,x+1,y),a),mix(texel(t,x,y+1),texel(t,x+1,y+1),a),b);
}
inline L edge(const ScreenVertex& a,const ScreenVertex& b,I x,I y){
 return L(b.x-a.x)*(y-a.y)-L(b.y-a.y)*(x-a.x);
}
inline bool topLeft(const ScreenVertex& a,const ScreenVertex& b){return b.y<a.y||(b.y==a.y&&b.x>a.x);}
inline I ceil256(I a){return a>=0?(a+255)/256:a/256;}
inline I floor256(I a){return a>=0?a/256:-I((-L(a)+255)/256);}
inline bool project(const Surface& f,const Vertex& v,const Affine* skin,I n,ScreenVertex& r){
 V p{};if(!deform(v,skin,n,p))return false;
 I vw=f.viewW?f.viewW:f.w,vh=f.viewH?f.viewH:f.h;
 r={f.left*256+I(L(p.x)*vw/(L(f.modelW)*256)),
    f.top*256+I(L(p.y)*vh/(L(f.modelH)*256)),v.uv.x,v.uv.y};
 // Limit screen coordinates before barycentric fixed-point multiplication.
 return r.x>-q(16)&&r.x<q(16)&&r.y>-q(16)&&r.y<q(16);
}
inline void triangle(const Surface& f,const Layer& l,const ScreenVertex& a,const ScreenVertex& b,const ScreenVertex& c,Stats& st){
 L area=edge(a,b,c.x,c.y);if(area<=0){st.inverted++;return;}st.triangles++;
 I left=ceil256(min(a.x,min(b.x,c.x))-128),right=floor256(max(a.x,max(b.x,c.x))-128);
 I top=ceil256(min(a.y,min(b.y,c.y))-128),bottom=floor256(max(a.y,max(b.y,c.y))-128);
 if(left<0||top<0||right>=f.w||bottom>=f.h)st.clipped++;
 left=max(0,left);right=min(f.w-1,right);top=max(0,top);bottom=min(f.h-1,bottom);
 if(left>right||top>bottom)return;
 const bool i0=topLeft(b,c),i1=topLeft(c,a),i2=topLeft(a,b);
 bool filter=l.filter&&(f.viewH?f.viewH:f.h)<700;
 // A four-point footprint follows this triangle's inverse affine map.
 // Gradients are computed once per triangle, not per sample.
 I ux=0,vx=0,uy=0,vy=0;
 if(filter){
  ux=I((-L(c.y-b.y)*a.u-L(a.y-c.y)*b.u-L(b.y-a.y)*c.u)*64/area);
  vx=I((-L(c.y-b.y)*a.v-L(a.y-c.y)*b.v-L(b.y-a.y)*c.v)*64/area);
  uy=I(( L(c.x-b.x)*a.u+L(a.x-c.x)*b.u+L(b.x-a.x)*c.u)*64/area);
  vy=I(( L(c.x-b.x)*a.v+L(a.x-c.x)*b.v+L(b.x-a.x)*c.v)*64/area);
 }
 // Use Q20 barycentric weights instead of multiplying area by Q16 UV;
 // the latter can overflow on a large triangle. Accepted screen bound
 // keeps edge*2^20 inside signed 64-bit on all supported canvases.
 constexpr L unit=1LL<<20;
 for(I y=top;y<=bottom;y++){
  for(I x=left;x<=right;x++){
   I px=x*256+128,py=y*256+128;
   L e0=edge(b,c,px,py),e1=edge(c,a,px,py),e2=edge(a,b,px,py);
   if(e0<0||e1<0||e2<0||(!e0&&!i0)||(!e1&&!i1)||(!e2&&!i2))continue;
   L w0=e0*unit/area,w1=e1*unit/area,w2=unit-w0-w1;
   I u=I((w0*a.u+w1*b.u+w2*c.u)/unit),v=I((w0*a.v+w1*b.v+w2*c.v)/unit);
   U p;
   if(filter){
    U p0=bilinear(l.tex,u-ux-uy,v-vx-vy),p1=bilinear(l.tex,u+ux-uy,v+vx-vy);
    U p2=bilinear(l.tex,u-ux+uy,v-vx+vy),p3=bilinear(l.tex,u+ux+uy,v+vx+vy);
    p=mix(mix(p0,p1,128),mix(p2,p3,128),128);
   }else p=bilinear(l.tex,u,v);
   if(valid(l.clip)){I opacity=bilinear(l.clip,u,v)>>24;p=mix(0,p,opacity+(opacity==255));}
   if(l.opacity!=256)p=mix(0,p,clamp(l.opacity,0,256));
   if(p>>24){U& d=f.pixels[y*f.stride+x];d=over(p,d);st.pixels++;}
  }
 }
}
// Stable z ordering. Caller provides scratch for the largest single
// layer, no per-frame allocation, no dependency on Win32 or OpenGL.
inline bool render(const Surface& f,const Layer* layers,I count,const Affine* skin,I bones,
                   ScreenVertex* scratch,I scratchCount,I* order,Stats& st){
 if(!f.pixels||f.w<1||f.h<1||f.stride<f.w||f.modelW<1||f.modelH<1||f.w>2048||f.h>2048||
    !layers||count<1||count>maxLayers||!skin||bones<1||bones>maxBones||!scratch||!order)return false;
 for(I i=0;i<count;i++){
  I j=i;while(j>0&&layers[order[j-1]].drawOrder>layers[i].drawOrder){order[j]=order[j-1];j--;}order[j]=i;
 }
 for(I index=0;index<count;index++){
  const Layer& l=layers[order[index]];
  if(!l.opacity)continue;
  if(!valid(l.tex)||!l.vertices||!l.triangles||l.vertexCount<3||l.vertexCount>scratchCount||l.triangleCount<1){st.invalid++;return false;}
  for(I i=0;i<l.vertexCount;i++)if(!project(f,l.vertices[i],skin,bones,scratch[i])){st.invalid++;return false;}
  for(I i=0;i<l.triangleCount;i++){
   const Triangle& t=l.triangles[i];
   if(t.a<0||t.b<0||t.c<0||t.a>=l.vertexCount||t.b>=l.vertexCount||t.c>=l.vertexCount){st.invalid++;return false;}
   triangle(f,l,scratch[t.a],scratch[t.b],scratch[t.c],st);
  }
  st.layers++;
 }
 return !st.invalid&&!st.inverted;
}
} // namespace fullrig
