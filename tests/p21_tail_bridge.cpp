#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <fstream>
#include <string>
#include <algorithm>
#include "../src/posebridge.h"
using namespace fullrig;
using H=void*;
extern "C" {
 H cairo_image_surface_create_from_png(const char*);
 H cairo_image_surface_create_for_data(unsigned char*,int,int,int,int);
 unsigned char* cairo_image_surface_get_data(H);
 int cairo_image_surface_get_width(H);int cairo_image_surface_get_height(H);
 int cairo_image_surface_get_stride(H);int cairo_surface_status(H);
 int cairo_surface_write_to_png(H,const char*);void cairo_surface_destroy(H);
}
Texture tex(H im){return {reinterpret_cast<U*>(cairo_image_surface_get_data(im)),cairo_image_surface_get_width(im),cairo_image_surface_get_height(im),cairo_image_surface_get_stride(im)/4};}
int main(int argc,char**argv){
 if(argc<2)return 2;std::ifstream f(argv[1]);std::string a,b;int n,mw,mh;
 if(!(f>>a>>b>>n>>mw>>mh)||n<3||n>2000||mw<1||mh<1||mw>2048||mh>2048)return 2;
 std::vector<bridge::PairVertex> v(n);
 for(auto& z:v){if(!(f>>z.a.x>>z.a.y>>z.b.x>>z.b.y>>z.uvA.x>>z.uvA.y>>z.uvB.x>>z.uvB.y))return 2;z.weights[0]={0,one};}
 int m;if(!(f>>m)||m<1||m>8000)return 2;std::vector<Triangle> tr(m);
 for(auto& t:tr)if(!(f>>t.a>>t.b>>t.c))return 2;
 H ia=cairo_image_surface_create_from_png(a.c_str()),ib=cairo_image_surface_create_from_png(b.c_str());if(cairo_surface_status(ia)||cairo_surface_status(ib))return 2;
 bridge::LayerPair l{tex(ia),tex(ib),v.data(),n,tr.data(),m,0,256,256,bridge::RegisteredSurface,60,true};
 int hh=argc>2?atoi(argv[2]):386,w=(mw*hh+mh/2)/mh;
 if(w<1||hh<1||w>2048||hh>2048)return 2;
 std::vector<U> img(w*hh);std::vector<bridge::PairScreen> tmp(n);I order=0;Affine skin{};
 Surface output{img.data(),w,hh,w,mw,mh};int max=0;bool film=argc>3&&!strcmp(argv[3],"film"),stills=argc>3&&!strcmp(argv[3],"stills");
 for(int i=0;i<=60;i++){
  bridge::Quality st{};int phase=bridge::eased(i*one/60);
  bool ok=bridge::clearRender(output,&l,1,phase,&skin,1,tmp.data(),tmp.size(),&order,st);
  max=std::max(max,st.maxMismatchPermille);
  if(!ok||st.clipped){fprintf(stderr,"reject f%d mismatch=%d inverted=%d clipped=%d\n",i,st.maxMismatchPermille,st.inverted,st.clipped);return 2;}
  for(int y=0;y<hh;y++)for(int x=0;x<w;x++){
   U p=img[y*w+x],a=p>>24;
   if((p&255)>a||((p>>8)&255)>a||((p>>16)&255)>a||(a&&(!x||!y||x==w-1||y==hh-1)))return 2;
  }
  if(film)fwrite(img.data(),4,img.size(),stdout);
  if(stills&&i%15==0){std::string path="obj/tail-bridge-"+std::to_string(hh)+"-"+std::to_string(i)+".png";H p=cairo_image_surface_create_for_data(reinterpret_cast<unsigned char*>(img.data()),0,w,hh,w*4);cairo_surface_write_to_png(p,path.c_str());cairo_surface_destroy(p);}
 }
 fprintf(stderr,"P21 actual tail dual-UV bridge %dx%d 61 frames PASS, %d triangles, max substantial alpha mismatch %d permille\n",w,hh,m,max);
 cairo_surface_destroy(ia);cairo_surface_destroy(ib);
}
