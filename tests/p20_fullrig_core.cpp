#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <algorithm>
#include "../src/fullrig.h"
using namespace fullrig;
int checks=0;
#define CHECK(c) do{++checks;if(!(c)){std::fprintf(stderr,"CHECK line %d: %s\n",__LINE__,#c);std::exit(2);}}while(0)
static int delta(int a,int b){return a>b?a-b:b-a;}
int main(){
 Bone bones[]={{-1,point(40,50)},{0,point(55,65)},{1,point(80,65)},{2,point(100,80)}};
 Pose poses[4]{};Affine world[4],skin[4];
 CHECK(solve(bones,poses,4,world,skin));
 for(int i=0;i<4;i++)for(int y=0;y<150;y+=11)for(int x=0;x<120;x+=7){
  V p=skin[i].map(point(x,y));CHECK(p.x==q(x)&&p.y==q(y));
 }
 poses[0].angle=pi/2;poses[1].angle=-pi/2;
 CHECK(solve(bones,poses,4,world,skin));
 V anchor=world[1].map({0,0});CHECK(delta(anchor.x,q(25))<256&&delta(anchor.y,q(65))<256);
 V end=world[2].map({0,0});CHECK(delta(end.x,q(50))<512&&delta(end.y,q(65))<512);
 V mapped=skin[3].map(bones[3].pivot),expected=world[3].map({});
 CHECK(delta(mapped.x,expected.x)<4&&delta(mapped.y,expected.y)<4);
 // One parent translation and weighted local deformation.
 poses[0]=Pose{};poses[1]=Pose{};poses[2]=Pose{};poses[3]=Pose{};
 poses[0].move=point(4,5);poses[2].move=point(10,0);
 CHECK(solve(bones,poses,4,world,skin));Vertex v=rigid(point(85,80),point(0,0),0);
 v.weights[0].weight=half;v.weights[1]={2,half};V p{};
 CHECK(deform(v,skin,4,p)&&p.x==q(94)&&p.y==q(85));
 v.weights[1].weight=half-1;CHECK(!deform(v,skin,4,p));
 Bone invalid[2]={{1,{}},{0,{}}};CHECK(!solve(invalid,poses,2,world,skin));
 Key keys[]={{0,0},{1000,q(1)},{2000,0}};
 CHECK(sample(keys,3,0)==0&&sample(keys,3,500)==half&&sample(keys,3,1000)==one&&sample(keys,3,2000)==0);
 // Analytic target sampled at fixed simulation time, under different paints.
 auto target=[&](I t){return sample(keys,3,t);};
 Spring a,b,c;a.reset(0,0);b=a;c=a;
 for(int ms=17;ms<2000;ms+=17)a.advance(ms,target);
 for(int ms=33;ms<2000;ms+=33)b.advance(ms,target);
 for(int ms=8;ms<2000;ms+=8)c.advance(ms,target);
 a.advance(2000,target);b.advance(2000,target);c.advance(2000,target);
 CHECK(a.value==b.value&&b.value==c.value&&a.velocity==b.velocity&&b.velocity==c.velocity);
 CHECK(a.value>0&&a.value<one/2);
 // PM compositor: identity mesh and top-left rule must not double alpha.
 constexpr int W=48,H=40;std::vector<U> tex(W*H),dst(W*H),other(W*H);
 for(int i=0;i<W*H;i++){U A=U(70+i%180),R=A/2,G=A/3,B=A/4;tex[i]=(A<<24)|(R<<16)|(G<<8)|B;}
 Vertex vertices[]={rigid(point(0,0),point(0,0),0),rigid(point(W,0),point(W,0),0),
                    rigid(point(W,H),point(W,H),0),rigid(point(0,H),point(0,H),0)};
 Triangle tris[]={{0,1,2},{0,2,3}};
 Layer layer{{tex.data(),W,H,W},vertices,4,tris,2,0,256,{},false};
 poses[0]=Pose{};CHECK(solve(bones,poses,1,world,skin));
 ScreenVertex scratch[4];I order[4];Stats stats{};Surface screen{dst.data(),W,H,W,W,H};
 CHECK(render(screen,&layer,1,skin,1,scratch,4,order,stats));CHECK(stats.triangles==2&&stats.pixels==W*H);
 int maxErr=0;
 for(int i=0;i<W*H;i++)for(int k=0;k<4;k++)maxErr=max(maxErr,delta((dst[i]>>(8*k))&255,(tex[i]>>(8*k))&255));
 CHECK(maxErr<=1);
 // Stable z ordering across reversed input submission.
 std::fill(dst.begin(),dst.end(),0);std::fill(other.begin(),other.end(),0);
 std::vector<U> blue(W*H,0xff0000ff),red(W*H,0x80800000);
 Layer two[2]={layer,layer};two[0].tex.pixels=red.data();two[0].drawOrder=9;two[1].tex.pixels=blue.data();two[1].drawOrder=-1;
 stats={};CHECK(render(screen,two,2,skin,1,scratch,4,order,stats));CHECK(dst[W+W/2]==0xff80007f);
 Triangle bad[]={{0,2,1}};layer.triangles=bad;layer.triangleCount=1;stats={};
 CHECK(!render(screen,&layer,1,skin,1,scratch,4,order,stats)&&stats.inverted==1);
 std::printf("P20 fullrig core PASS %d checks, rest max channel error %d, deterministic spring %d\n",checks,maxErr,a.value);
}
