#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "../src/posebridge.h"
using namespace fullrig;
int checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"CHECK %d %s\n",__LINE__,#x);return 2;}}while(0)
int main(){
 constexpr int W=64,H=64;
 std::vector<U> a(W*H),b(W*H),out(W*H),ref(W*H);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
  U r=U(60+x*2),g=U(40+y*2),bl=U(70+(x+y)/2);
  a[y*W+x]=0xff000000u|(r<<16)|(g<<8)|bl;
  b[y*W+x]=0xff000000u|(g<<16)|(bl<<8)|r;
 }
 bridge::PairVertex v[]={
  bridge::rigidPair(point(0,0),point(0,0),point(0,0),point(0,0),0),
  bridge::rigidPair(point(W,0),point(W,0),point(W,0),point(W,0),0),
  bridge::rigidPair(point(W,H),point(W,H),point(W,H),point(W,H),0),
  bridge::rigidPair(point(0,H),point(0,H),point(0,H),point(0,H),0)};
 Triangle tris[]={{0,1,2},{0,2,3}};Affine skin[1]{};bridge::PairScreen scratch[4];I order[2];Surface surface{out.data(),W,H,W,W,H};
 bridge::LayerPair l{{a.data(),W,H,W},{b.data(),W,H,W},v,4,tris,2,0,256,256,bridge::RegisteredSurface,0,false};
 for(int k=0;k<=4;k++){
  bridge::Quality st{};CHECK(bridge::clearRender(surface,&l,1,k*one/4,skin,1,scratch,4,order,st));
  CHECK(!st.coverageMismatch&&st.coverageCompared==W*H&&st.pixels==W*H);
  for(int i=0;i<W*H;i++)for(int sh=0;sh<32;sh+=8){
   int expected=(mix(a[i],b[i],64*k)>>sh)&255,actual=(out[i]>>sh)&255;
   CHECK(std::abs(actual-expected)<=1);
  }
 }
 // Same shared geometric surface, but independent UV maps. Reverse
 // texture's horizontal axis while maintaining positive geometry.
 for(auto& p:v)p.uvB.x=q(W)-p.uvB.x;
 bridge::Quality st{};CHECK(bridge::clearRender(surface,&l,1,one,skin,1,scratch,4,order,st));
 for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int sh=0;sh<32;sh+=8)
  CHECK(std::abs(int((out[y*W+x]>>sh)&255)-int((b[y*W+W-1-x]>>sh)&255))<=1);
 // Genuine missing material is a rejected shared surface rather than
 // ghosts. KeepFirst remains available for the original guarded face.
 std::fill(b.begin(),b.end(),0);st={};CHECK(!bridge::clearRender(surface,&l,1,half,skin,1,scratch,4,order,st));
 CHECK(st.rejectedLayers==1&&st.maxMismatchPermille==1000);
 l.mode=bridge::KeepFirst;for(auto& p:v)p.b=plus(p.a,point(5,2));
 st={};CHECK(bridge::clearRender(surface,&l,1,half,skin,1,scratch,4,order,st));
 CHECK(st.coverageCompared==0&&st.pixels>W*H/2);
 // Collapse at a midpoint is detected; cannot silently crossfade a
 // triangle with incompatible topology.
 for(auto& p:v)p.b={q(W)-p.a.x,q(H)-p.a.y};
 st={};CHECK(!bridge::clearRender(surface,&l,1,half,skin,1,scratch,4,order,st));CHECK(st.inverted>0);
 // Anchor travels independently from texture changes and retains the
 // intended physical scale, not independent square scaling.
 bridge::Registration r{point(480,330),point(520,310),1055,1491};
 Surface s{out.data(),W,H,W,64,64};
 CHECK(r.fit(s,386,20,25,half));CHECK(s.viewW==273&&s.viewH==386);
 V face=r.anchor(half);
 CHECK(std::abs(s.left+I(L(face.x)*s.viewW/(L(1055)*one))-20)<=1);
 CHECK(std::abs(s.top+I(L(face.y)*s.viewH/(L(1491)*one))-25)<=1);
 fprintf(stderr,"P21 pose bridge core PASS %d checks\n",checks);
}
