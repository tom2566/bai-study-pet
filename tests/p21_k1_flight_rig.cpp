#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <string>
#include <chrono>
#include <algorithm>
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
#include "../src/k1_flight_rig.h"
using namespace fullrig;
#define CHECK(c) do{if(!(c)){fprintf(stderr,"CHECK %d %s\n",__LINE__,#c);exit(1);}}while(0)
static void png(const std::string& fn,std::vector<U>& buf,int w,int h){
 auto* im=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(buf.data()),0,w,h,w*4);
 CHECK(cairo_surface_write_to_png(im,fn.c_str())==0);cairo_surface_destroy(im);
}
int main(int argc,char** argv){
 CHECK(argc>=3);I nominal=atoi(argv[1]);auto* rt=new K1Runtime;
 auto* img=cairo_image_surface_create_from_png(argv[2]);CHECK(cairo_surface_status(img)==0);
 Texture tex{reinterpret_cast<U*>(cairo_image_surface_get_data(img)),cairo_image_surface_get_width(img),cairo_image_surface_get_height(img),cairo_image_surface_get_stride(img)/4};
 CHECK(rt->init(tex));I w=rt->viewW(nominal),h=rt->viewH(nominal),pad=rt->pad(nominal),W=w+2*pad,H=h+2*pad;
 std::vector<U> buf(W*H),base(W*H);Surface s{buf.data(),W,H,W,rt->modelW,rt->modelH,pad,pad,w,h};
 bool raw=argc>3&&std::string(argv[3])=="raw";
 double sum=0;std::vector<double> times;I minAlpha=W*H,maxMoved=0;long long guarded=0;
 for(I i=0;i<=60;i++){
  auto t0=std::chrono::steady_clock::now();Stats st{};bool ok=rt->draw(s,i*1000/30,st);
  auto t1=std::chrono::steady_clock::now();times.push_back(std::chrono::duration<double,std::milli>(t1-t0).count());
  if(!ok||st.clipped){fprintf(stderr,"frame%d, inv=%d clip=%d invalid=%d\n",i,st.inverted,st.clipped,st.invalid);for(I j=0;j<rt->layer.triangleCount;j++){
 const Triangle& q=rt->tris[j];auto a=rt->scratch[q.a],b=rt->scratch[q.b],c=rt->scratch[q.c];
 if(edge(a,b,c.x,c.y)<=0){auto v=rt->vertices[q.a];auto r=rt->raw(v.rest);
  fprintf(stderr,"inverted at raw %d,%d canvas %d,%d\n",r.x,r.y,v.rest.x/one,v.rest.y/one);
  for(I k:{q.a,q.b,q.c}){fprintf(stderr,"vertex ");for(auto ww:rt->vertices[k].weights)fprintf(stderr,"%d=%d ",ww.bone,ww.weight);fprintf(stderr,"\n");}
 }}
 png("/tmp/p21-k1-fail.png",buf,W,H);return 2;}
  I n=0,changed=0;if(i==0)base=buf;
  for(I y=0;y<H;y++)for(I x=0;x<W;x++){
   U p=buf[y*W+x],a=p>>24;CHECK((p&255)<=a&&((p>>8)&255)<=a&&((p>>16)&255)<=a);
   if(a){n++;CHECK(x&&y&&x<W-1&&y<H-1);}if(p!=base[y*W+x])changed++;
   // Pixel-exact guard region, not merely eye anchoring.
   I cx=(x-pad)*rt->modelW/w,cy=(y-pad)*rt->modelH/h;
   if(cx>=322&&cx<=850&&cy>=68&&cy<=562){CHECK(p==base[y*W+x]);guarded++;}
  }
  minAlpha=min(minAlpha,n);maxMoved=max(maxMoved,changed);
  if(i==60)CHECK(buf==base);
  if(raw)fwrite(buf.data(),4,buf.size(),stdout);
  if(i==0||i==10||i==20||i==30||i==40||i==50||i==60)png("/tmp/p21-k1-"+std::to_string(nominal)+"-"+std::to_string(i)+".png",buf,W,H);
 }
 sort(times.begin(),times.end());
 fprintf(stderr,"PASS nominal=%d size=%dx%d mesh=%d tris=%d guardPixelsChecked=%lld changedMax=%d coverageMin=%d median=%.3f P95=%.3f max=%.3f\n",nominal,W,H,rt->layer.vertexCount,rt->layer.triangleCount,guarded,maxMoved,minAlpha,times[times.size()/2],times[times.size()*95/100],times.back());
 delete rt;cairo_surface_destroy(img);
}
