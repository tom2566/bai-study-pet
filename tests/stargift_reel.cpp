// Build like tests/stargift.cpp. Pass "compare" to write the review sheet.
// Otherwise pipe BGRA at 1000x1000, 30 fps to ffmpeg. No frame interpolation.
#include "capture.cpp"
#include "reel_paint.h"
namespace starlight {
using reel::ink;using reel::text;using reel::line;using reel::paint;using reel::cr;using reel::glow;
static void track(float x,float y){
 mouse={displayAt.x+int(x*frame.pitch),displayAt.y+int(y*frame.totalH())};
}
static void setup(int h){
 initDemo(h);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();act(STARGIFT);
}
static void backdrop(int w,int h,bool day=false){
 H p=cairo_pattern_create_linear(0,0,0,h);
 if(day){
  cairo_pattern_add_color_stop_rgba(p,0,.97,.965,.995,1);
  cairo_pattern_add_color_stop_rgba(p,1,.82,.85,.93,1);
 }else{
  cairo_pattern_add_color_stop_rgba(p,0,.055,.057,.126,1);
  cairo_pattern_add_color_stop_rgba(p,1,.125,.125,.246,1);
 }
 cairo_set_source(cr,p);cairo_paint(cr);cairo_pattern_destroy(p);
 if(!day)glow(w/2,h/2,720);
}
static void sheet(int height,bool day){
 setup(height);
 int width=frame.pitch,dim=frame.totalH(),w=width*2+64,h=dim+185;
 H pic=cairo_image_surface_create(0,w,h);cr=cairo_create(pic);
 backdrop(w,h,day);
 U first=day?0x342a55:0xfaf4ff,second=day?0x554e70:0xd0cbeb,accent=day?0x864f23:0xffda9b;
 text(36,54,28,"小白   /   藏在心口的星星",first,1);
 char label[90];std::snprintf(label,sizeof(label),"同尺寸      ·      %d px      ·      程序离屏渲染",height);
 text(w-335,52,17,label,second);
 line(36,84,w-36,84,second,.28);
 line(w/2,118,w/2,h-92,second,.21);
 // Same nominal size, viewport and rest clock, same local input.
 for(int ver=0;ver<2;ver++){
  mouse={9000,9000};
  act(ver?STARGIFT:MOONLIGHT);
  Q begin=ticks;
  for(int i=0;i<=92;++i){
   ticks=begin+5480+i*1000/30;
   if(i==21)track(.273f,.29f);
   PetProc(pet,0x113,1,0);inspect(i);
  }
  TEST(frame.pitch==width&&frame.totalH()==dim);
  int offset=16+ver*(width+32);
  paint(offset,95);
  text(offset+width/2-102,h-38,22,ver?"P25     藏在心口的星星":"P23     掌心星航",ver?accent:second,1);
 }
 TEST(!empty&&!borders&&!violation&&!clipped);
 char file[80];std::snprintf(file,sizeof(file),"obj/compare-%d.png",height);
 TEST(cairo_surface_write_to_png(pic,file)==0);
 cairo_destroy(cr);cairo_surface_destroy(pic);freeFrame();
}
static void cursor(int x,int y,float click){
 cairo_save(cr);cairo_translate(cr,x,y);
 if(click>=0&&click<1){
  ink(0xffdb9d,.95*(1-click));cairo_set_line_width(cr,2);
  cairo_arc(cr,0,0,10+click*33,0,6.29);cairo_stroke(cr);
 }
 for(int i=0;i<2;i++){
  ink(i?0xfffcf9:0x191626);cairo_move_to(cr,0,0);
  cairo_line_to(cr,2,26);cairo_line_to(cr,8,20);cairo_line_to(cr,14,31);
  cairo_line_to(cr,19,28);cairo_line_to(cr,13,17);cairo_line_to(cr,23,16);
  cairo_close_path(cr);
  if(i)cairo_fill(cr);else{cairo_set_line_width(cr,4);cairo_stroke(cr);}
 }
 cairo_restore(cr);
}
static void show(){
 const int dim=1000,frames=267;
 setup(736);int x=(dim-frame.pitch)/2,y=(dim-frame.totalH())/2;
 H film=cairo_image_surface_create(0,dim,dim),bg=cairo_image_surface_create(0,dim,dim);
 cr=cairo_create(bg);backdrop(dim,dim);
 text(42,62,34,"藏在心口的星星",0xfff8ff,1);
 text(770,58,21,"小白     /     P25",0xffdda6,1);
 line(42,91,958,91,0xdad3ff,.28);line(42,915,958,915,0xdad3ff,.28);
 cairo_destroy(cr);cr=cairo_create(film);
 Q begin=ticks,got=0;
 float gx=0,gy=0;
 for(int i=0;i<frames;++i){
  ticks=begin+i*1000/30;
  float a=moon::fade(float(i),9,43),b=moon::fade(float(i),61,80);
  float u=-.11f+.28f*a,v=.46f-.105f*a;
  if(i<=80){gx=float(moonlight.gem.x)/frame.pitch;gy=float(moonlight.gem.y)/frame.totalH();}
  u+=(gx-u)*b;v+=(gy-v)*b;
  float exit=moon::fade(float(i),88,113);
  u+=(-.12f-u)*exit;v+=(.45f-v)*exit;
  if(i>152){
   float notice=moon::fade(float(i),153,180)*(1-moon::fade(float(i),194,212));
   u=-.12f+.39f*notice;v=.45f-.175f*notice;
  }
  track(u,v);
  PetProc(pet,0x113,1,0);
  if(i==81||i==83){
   Pt p{mouse.x-displayAt.x,mouse.y-displayAt.y};L loc=L(U(p.y)<<16|U(p.x));
   TEST(hitAt(p.x,p.y));PetProc(pet,i==81?0x201:0x202,i==81,loc);
   if(i==83){got=ticks;TEST(moonlight.gift.motion.contact==got);}
  }
  if(i==149)TEST(moonlight.gift.motion.age==0);
  if(i==194)TEST(moonlight.gift.motion.age>585&&moonlight.gift.motion.age<1450);
  if(i==260)TEST(moonlight.gift.motion.age==0&&moonlight.gift.motion.contact==got);
  inspect(i);
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);paint(x,y);
  cursor(mouse.x-displayAt.x+x,mouse.y-displayAt.y+y,(i-81)/16.f);
  const char* cue=i<25?"01    等你靠近":i<61?"02    看过来，递出星星":i<86?"03    点击星星":i<150?"04    收到啦":i<197?"05    再靠近一次":i<235?"06    中途移开鼠标":"07    回到待机";
  text(42,967,24,cue,0xfaf6ff,1);
  text(629,964,18,"程序离屏渲染    /    1×    /    30 FPS",0xd4ceec);
  line(42,915,42+i*916/(frames-1),915,0xffdc9a,1,3);
  cairo_surface_flush(film);TEST(std::fwrite(cairo_image_surface_get_data(film),4,dim*dim,stdout)==dim*dim);
 }
 TEST(!empty&&!borders&&!violation&&!clipped);
 cairo_destroy(cr);cairo_surface_destroy(film);cairo_surface_destroy(bg);freeFrame();TEST(!liveBytes);
}
}
int main(int argc,char** argv){
 if(argc>1){int h=std::atoi(argv[1]);starlight::sheet(h?h:386,argc>2);}
 else starlight::show();
 return 0;
}
