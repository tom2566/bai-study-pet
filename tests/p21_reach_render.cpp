#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <fstream>
#include <chrono>
#include <algorithm>
#include "../src/reach_rig.h"
using namespace fullrig;
using cairo_surface_t=void;
extern "C"{
 cairo_surface_t* cairo_image_surface_create_from_png(const char*);
 cairo_surface_t* cairo_image_surface_create_for_data(unsigned char*,int,int,int,int);
 unsigned char* cairo_image_surface_get_data(cairo_surface_t*);
 int cairo_image_surface_get_width(cairo_surface_t*);
 int cairo_image_surface_get_height(cairo_surface_t*);
 int cairo_image_surface_get_stride(cairo_surface_t*);
 int cairo_surface_status(cairo_surface_t*);
 int cairo_surface_write_to_png(cairo_surface_t*,const char*);
 void cairo_surface_destroy(cairo_surface_t*);
}
int checks;
#define CHECK(c) do{++checks;if(!(c)){fprintf(stderr,"CHECK line %d: %s\n",__LINE__,#c);return 2;}}while(0)
static Texture texture(cairo_surface_t* i){return {reinterpret_cast<U*>(cairo_image_surface_get_data(i)),cairo_image_surface_get_width(i),cairo_image_surface_get_height(i),cairo_image_surface_get_stride(i)/4};}
static void png(const std::string& path,U* p,int w,int h){
 auto im=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(p),0,w,h,w*4);
 cairo_surface_write_to_png(im,path.c_str());cairo_surface_destroy(im);
}
int main(int argc,char**argv){
 CHECK(argc>=3);int h=atoi(argv[1]);bool film=argc>3&&!strcmp(argv[3],"film"),stills=argc>3&&!strcmp(argv[3],"stills");
 std::ifstream f(argv[2]);std::string path;I x,y,sx,sy,ex,ey,wx,wy,px,py;
 CHECK(bool(f>>path>>x>>y>>sx>>sy>>ex>>ey>>wx>>wy>>px>>py));
 auto arm=cairo_image_surface_create_from_png(path.c_str()),base=cairo_image_surface_create_from_png("assets/silver_idle.png");
 CHECK(!cairo_surface_status(arm)&&!cairo_surface_status(base));
 reachrig::Source source{texture(arm),x,y,{sx,sy},{ex,ey},{wx,wy},{px,py}};
 reachrig::Plan plan=reachrig::plan(source);
 std::vector<Vertex> v(plan.vertices);std::vector<Triangle> tr(plan.triangles);std::vector<ScreenVertex> s(plan.vertices);
 reachrig::Runtime rig{};CHECK(rig.init(source,v.data(),v.size(),tr.data(),tr.size(),s.data(),s.size()));
 int w=(h*1055+745)/1491,pad=std::max(9,h/30),W=w+2*pad,H=h+2*pad;
 std::vector<U> idle(W*H),output(W*H),temp(W*H);
 Surface target{output.data(),W,H,W,1055,1491,pad,pad,w,h},layerSurface{temp.data(),W,H,W,1055,1491,pad,pad,w,h};
 Surface idleSurface{idle.data(),W,H,W,1055,1491,pad,pad,w,h};
 Vertex bv[]={rigid(point(0,0),point(0,0),0),rigid(point(1055,0),point(1055,0),0),
              rigid(point(1055,1491),point(1055,1491),0),rigid(point(0,1491),point(0,1491),0)};
 Triangle bt[]={{0,1,2},{0,2,3}};Layer bl{texture(base),bv,4,bt,2,0,256,{},true};Affine identity{};ScreenVertex bs[4];I order=0;Stats bstat{};
 CHECK(fullrig::render(idleSurface,&bl,1,&identity,1,bs,4,&order,bstat));
 int active=0,maxAlpha=0;std::vector<float> times;
 for(int i=0;i<=132;i++){
  int ms=i*1000/30;std::copy(idle.begin(),idle.end(),output.begin());Stats st{};
  auto start=std::chrono::steady_clock::now();bool ok=rig.drawArm(target,layerSurface,ms,st);
  auto done=std::chrono::steady_clock::now();times.push_back(std::chrono::duration<float,std::milli>(done-start).count());
  if(!ok){fprintf(stderr,"frame %d ms%d inverted%d invalid%d\n",i,ms,st.inverted,st.invalid);return 2;}
  if(reachrig::Beat::at(ms).visibility)active++;
  int alpha=0;for(int j=0;j<H;j++)for(int k=0;k<W;k++){
   U p=output[j*W+k],a=p>>24;CHECK((p&255)<=a&&((p>>8)&255)<=a&&((p>>16)&255)<=a);
   if(a){alpha++;CHECK(j&&j!=H-1&&k&&k!=W-1);}
  }
  CHECK(alpha>W*H/8);maxAlpha=std::max(maxAlpha,alpha);
  if(i==0||i==132)CHECK(output==idle);
  if(film)fwrite(output.data(),4,output.size(),stdout);
  if(stills&&(i==0||i==8||i==14||i==20||i==28||i==36||i==45||i==60||i==75||i==90||i==108||i==132))png("obj/reach-"+std::to_string(h)+"-"+std::to_string(i)+".png",output.data(),W,H);
 }
 std::sort(times.begin(),times.end());fprintf(stderr,"P21 K05 reach actual %dx%d, %d tris, %d active frames, median %.2f p95 %.2fms, %d checks, exact neutral return\n",W,H,rig.layer.triangleCount,active,times[times.size()/2],times[times.size()*95/100],checks);
 cairo_surface_destroy(arm);cairo_surface_destroy(base);
}
