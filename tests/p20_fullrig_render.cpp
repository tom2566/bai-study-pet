#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <chrono>
#include <algorithm>
// Linux offscreen harness links the same Cairo runtime used by
// existing project tests; development headers are not a prerequisite.
using cairo_surface_t=void;
extern "C" {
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
constexpr int CAIRO_FORMAT_ARGB32=0,CAIRO_STATUS_SUCCESS=0;
#include "../src/fullrig_runtime.h"
using namespace fullrig;
int checks=0;
#define CHECK(c) do{++checks;if(!(c)){std::fprintf(stderr,"CHECK line %d: %s\n",__LINE__,#c);std::exit(2);}}while(0)
struct Art {
 std::string name,path;Part part;int x,y,z;int w,h;
 cairo_surface_t* image{};
 std::vector<unsigned char> pin;
 MoonLayerSource source{};
};
static Part lookup(std::string s){
 if(s=="wingL"||s=="left-wing"||s=="wing_left"||s=="wing_left_distal")return LWing;
 if(s=="wingR"||s=="right-wing"||s=="wing_right"||s=="wing_right_distal")return RWing;
 if(s=="tail"||s=="tail_distal")return Tail;
 if(s=="ahoge")return Ahoge;
 if(s=="hairL"||s=="left-hair"||s=="hair_left")return LHair;
 if(s=="hairR"||s=="right-hair"||s=="hair_right")return RHair;
 return Base;
}
static void source(Art& a,const std::string& pinPath){
 a.source={a.part,{reinterpret_cast<U*>(cairo_image_surface_get_data(a.image)),a.w,a.h,cairo_image_surface_get_stride(a.image)/4},
           a.x,a.y,a.z,{}};
 if(pinPath.empty()||pinPath=="-")return;
 cairo_surface_t* im=cairo_image_surface_create_from_png(pinPath.c_str());CHECK(cairo_surface_status(im)==CAIRO_STATUS_SUCCESS);
 CHECK(cairo_image_surface_get_width(im)==a.w&&cairo_image_surface_get_height(im)==a.h);
 int stride=cairo_image_surface_get_stride(im);unsigned char* p=cairo_image_surface_get_data(im);
 a.pin.resize(a.w*a.h);for(int y=0;y<a.h;y++)for(int x=0;x<a.w;x++)a.pin[y*a.w+x]=p[y*stride+x*4];
 a.source.pin={a.pin.data(),a.w,a.h,a.w};cairo_surface_destroy(im);
}
static void filePng(std::string output,U* ptr,int w,int h){
 cairo_surface_t* im=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(ptr),CAIRO_FORMAT_ARGB32,w,h,4*w);
 CHECK(cairo_surface_write_to_png(im,output.c_str())==CAIRO_STATUS_SUCCESS);cairo_surface_destroy(im);
}
// TSV: partName path x y drawOrder. Crop pixel dimensions come from PNG.
// This is a diagnostic importer only; shipped C++ consumes immutable
// resource-backed Texture views and the same Layer/Vertex descriptors.
int main(int argc,char** argv){
 CHECK(argc>=3);int h=std::atoi(argv[1]);bool film=argc>3&&std::string(argv[3])=="film";
 bool stills=argc>3&&std::string(argv[3])=="stills";
 bool cache=argc>4&&std::string(argv[4])=="cache";
 int w=(h*1055+745)/1491,pad=std::max(9,h/30),W=w+2*pad,H=h+2*pad;
 std::ifstream f(argv[2]);CHECK(bool(f));std::vector<Art> art;std::string line,name,path,pinPath;int x,y,z;
 while(std::getline(f,line)){
  std::istringstream row(line);if(!(row>>name>>path>>x>>y>>z))continue;
  pinPath.clear();row>>pinPath;
  art.push_back({name,path,lookup(name),x,y,z});
  Art& a=art.back();a.image=cairo_image_surface_create_from_png(path.c_str());
  CHECK(cairo_surface_status(a.image)==CAIRO_STATUS_SUCCESS);
  a.w=cairo_image_surface_get_width(a.image);a.h=cairo_image_surface_get_height(a.image);
  CHECK(a.x>=0&&a.y>=0&&a.x+a.w<=1055&&a.y+a.h<=1491);source(a,pinPath);
 }
 CHECK(art.size()>=2);std::vector<MoonLayerSource> sources;int mx=0,triangles=0,vertices=0;
 for(auto& a:art){sources.push_back(a.source);GridPlan p=plan(a.source);mx=std::max(mx,p.vertices);triangles+=p.triangles;vertices+=p.vertices;}
 std::vector<Vertex> arena(vertices);std::vector<Triangle> tris(triangles);
 std::vector<ScreenVertex> scratch(mx);std::vector<U> buf(W*H),rest(W*H);
 auto rig=new MoonRuntime;CHECK(rig->init(sources.data(),sources.size(),arena.data(),arena.size(),tris.data(),tris.size(),scratch.data(),scratch.size()));
 Surface surface{buf.data(),W,H,W,1055,1491,pad,pad,w,h};
 std::vector<U> cached(W*H);if(cache)CHECK(rig->bakeBase(surface,cached.data(),cached.size()));
  std::vector<float> times;
 long long total=0;int invalid=0,maxClipped=0;
 for(int i=0;i<=150;i++){
  auto begin=std::chrono::steady_clock::now();
  int ms=i*1000/30;Stats s{};
  bool good=rig->draw(surface,ms,s);
  auto rendered=std::chrono::steady_clock::now();times.push_back(std::chrono::duration<float,std::milli>(rendered-begin).count());
  if(!good){std::fprintf(stderr,"frame %d inverted %d invalid %d\n",i,s.inverted,s.invalid);invalid+=s.inverted+s.invalid;
   for(int k=0;k<rig->count;k++){Stats one{};I single=0;
    render(surface,&rig->layers[k],1,rig->skin,MoonBoneCount,rig->scratch,rig->scratchCount,&single,one);
    if(one.inverted){fprintf(stderr,"layer %s inverted %d\n",art[k].name.c_str(),one.inverted);
     const Layer& l=rig->layers[k];for(int ii=0;ii<l.vertexCount;ii++)project(surface,l.vertices[ii],rig->skin,MoonBoneCount,rig->scratch[ii]);
     for(int ii=0;ii<l.triangleCount;ii++){auto t=l.triangles[ii];auto a=rig->scratch[t.a],b=rig->scratch[t.b],c=rig->scratch[t.c];if(edge(a,b,c.x,c.y)<=0)fprintf(stderr,"tri %d rest %.1f,%.1f / %.1f,%.1f / %.1f,%.1f\n",ii,l.vertices[t.a].rest.x/double(fullrig::one),l.vertices[t.a].rest.y/double(fullrig::one),l.vertices[t.b].rest.x/double(fullrig::one),l.vertices[t.b].rest.y/double(fullrig::one),l.vertices[t.c].rest.x/double(fullrig::one),l.vertices[t.c].rest.y/double(fullrig::one));}
    }
   }
  }
  CHECK(good);CHECK(s.layers==int(sources.size()));
  maxClipped=std::max(maxClipped,s.clipped);
  int alpha=0;for(int j=0;j<H;j++)for(int k=0;k<W;k++){
   U p=buf[j*W+k];U a=p>>24;CHECK((p&255)<=a&&((p>>8)&255)<=a&&((p>>16)&255)<=a);
   if(a){alpha++;if(j==0||j==H-1||k==0||k==W-1){fprintf(stderr,"border frame %d at %d,%d alpha%u\n",i,k,j,a);filePng("obj/border.png",buf.data(),W,H);}CHECK(j!=0&&j!=H-1&&k!=0&&k!=W-1);}
  }
  CHECK(alpha>W*H/8);
  if(i==0)rest=buf;
  if(i==150)CHECK(buf==rest);
  
  if(film)std::fwrite(buf.data(),4,buf.size(),stdout);
  if(stills&&(i==0||i==12||i==24||i==39||i==50||i==68||i==84||i==104||i==126||i==150))filePng("obj/fullrig-"+std::to_string(h)+"-"+std::to_string(i)+".png",buf.data(),W,H);
 }
 std::sort(times.begin(),times.end());
 fprintf(stderr,"FullRig actual %dx%d at %dpx, layers %zu, source nodes %d, triangles %d, pure draw median %.3fms p95 %.3fms, clipped tris %d; exact rest return PASS, %d checks\n",
 W,H,h,sources.size(),MoonBoneCount,rig->meshTriangles,times[times.size()/2],times[times.size()*95/100],maxClipped,checks);
 delete rig;for(auto& a:art)cairo_surface_destroy(a.image);
}
