#pragma once
// Real new original art + reusable shoulder/elbow/wrist runtime. Allocation
// on first activation/viewport resize only, using native premultiplied PNG.
#include "reach_rig.h"
struct AppReach {
 reachrig::Runtime rig{};
 U* art{};U* temp{};
 fullrig::Vertex* vertices{};fullrig::Triangle* triangles{};fullrig::ScreenVertex* scratch{};
 Q capacity{};
 bool load(){
  if(rig.ready)return true;
  if(!art)art=decodeAt(135,295,202);
  if(!art)return false;normalizeAlpha(art,295*202);
  reachrig::Source s{{art,295,202,295},165,457,{26642191,30578494},{24185872,40041247},{19820409,37359468},{16911096,36751839}};
  auto p=reachrig::plan(s);
  vertices=(fullrig::Vertex*)alloc(Q(p.vertices)*sizeof(fullrig::Vertex));
  triangles=(fullrig::Triangle*)alloc(Q(p.triangles)*sizeof(fullrig::Triangle));
  scratch=(fullrig::ScreenVertex*)alloc(Q(p.vertices)*sizeof(fullrig::ScreenVertex));
  if(!vertices||!triangles||!scratch||!rig.init(s,vertices,p.vertices,triangles,p.triangles,scratch,p.vertices)){clear();return false;}
  return true;
 }
 void viewportClear(){release(temp);temp=nullptr;capacity=0;}
 void clear(){viewportClear();release(art);release(vertices);release(triangles);release(scratch);art=nullptr;vertices=nullptr;triangles=nullptr;scratch=nullptr;rig.ready=false;rig.scratch=nullptr;}
 bool draw(const Frame& f,U* dst,int age){
  if(age<0||age>=reachrig::Beat::duration)return false;
  if(!load())return false;
  Q n=Q(f.pitch)*f.totalH();
  if(n!=capacity){viewportClear();temp=(U*)alloc(n*4);if(!temp)return false;capacity=n;}
  fullrig::Surface view{dst,f.pitch,f.totalH(),f.pitch,1055,1491,f.pad,f.pad,f.w,f.h};
  auto layer=view;layer.pixels=temp;fullrig::Stats stats{};
  return rig.drawArm(view,layer,age,stats);
 }
};
AppReach authoredReach;
