#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <fstream>
#include <string>
#include "../src/reach_rig.h"
using namespace fullrig;
using cairo_surface_t=void;
extern "C"{
 cairo_surface_t* cairo_image_surface_create_from_png(const char*);
 unsigned char* cairo_image_surface_get_data(cairo_surface_t*);
 int cairo_image_surface_get_width(cairo_surface_t*);int cairo_image_surface_get_height(cairo_surface_t*);
 int cairo_image_surface_get_stride(cairo_surface_t*);int cairo_surface_status(cairo_surface_t*);void cairo_surface_destroy(cairo_surface_t*);
}
int main(int argc,char** argv){
 if(argc<2)return 2;std::ifstream f(argv[1]);std::string file;I x,y,sx,sy,ex,ey,wx,wy,px,py;
 if(!(f>>file>>x>>y>>sx>>sy>>ex>>ey>>wx>>wy>>px>>py))return 2;
 auto im=cairo_image_surface_create_from_png(file.c_str());if(cairo_surface_status(im))return 2;
 Texture tex{reinterpret_cast<U*>(cairo_image_surface_get_data(im)),cairo_image_surface_get_width(im),cairo_image_surface_get_height(im),cairo_image_surface_get_stride(im)/4};
 reachrig::Source a{tex,x,y,{sx,sy},{ex,ey},{wx,wy},{px,py}};
 auto plan=reachrig::plan(a);std::vector<Vertex> v(plan.vertices);std::vector<Triangle> t(plan.triangles);std::vector<ScreenVertex> s(plan.vertices);reachrig::Runtime rig{};
 if(!rig.init(a,v.data(),v.size(),t.data(),t.size(),s.data(),s.size()))return 2;
 auto area=[](V a,V b,V c){return L(b.x-a.x)*(c.y-a.y)-L(b.y-a.y)*(c.x-a.x);};
 std::vector<V> pos(rig.layer.vertexCount);
 double minimum=1e9;int bad=0,n=0;
 for(int ms=0;ms<=reachrig::Beat::duration;ms+=10){
  if(!rig.solveAt(ms))return 2;
  for(int i=0;i<rig.layer.vertexCount;i++)if(!deform(v[i],rig.skin,4,pos[i]))return 2;
  for(int i=0;i<rig.layer.triangleCount;i++){
   auto z=rig.layer.triangles[i];double orig=area(v[z.a].rest,v[z.b].rest,v[z.c].rest);
   double ratio=area(pos[z.a],pos[z.b],pos[z.c])/orig;minimum=std::min(minimum,ratio);n++;if(ratio<=0)bad++;
  }
 }
 printf("P21 K05 geometry %d cells across every 10ms pose; min area ratio %.6f, inverted %d\n",n,minimum,bad);
 cairo_surface_destroy(im);return bad?2:0;
}
