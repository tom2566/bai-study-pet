// One continuous shot. Pipe BGRA frames to ffmpeg. No title, retiming or effects.
// Run the same file against c235ba95f5d529a15892ea13536326d4d8a66a22 for baseline.
#include "capture.cpp"
#include "reel_paint.h"
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):386;
 bool cursor=argc>2,day=argc>3;
 initDemo(h);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();act(STARGIFT);
 int w=frame.pitch,Ht=frame.totalH();
 int dim=h<400?492:((w+39)/2)*2;
 H film=cairo_image_surface_create(0,dim,dim);reel::cr=cairo_create(film);
 int x=(dim-w)/2,y=(dim-Ht)/2;
 Q begin=ticks;Pt at=displayAt;
 std::fprintf(stderr,"%d square, viewport %d x %d\n",dim,w,Ht);
 for(int i=0;i<342;i++){
  ticks=begin+i*1000/30;
  auto f=[&](int a,int b){return moon::fade(float(i),float(a),float(b));};
  // Approach once and withdraw. Then return, look up and accept the star.
  float near=f(10,36)-f(61,77)+f(122,150)-f(211,246);
  float high=f(146,172)-f(176,201);
  float u=-.09f+.366f*near+.21f*high,v=.46f-.193f*near-.03f*high;
  Pt p={int(w*u+.5f),int(Ht*v+.5f)};
  mouse={displayAt.x+p.x,displayAt.y+p.y};
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==208||i==210){
   L loc=L(U(p.y)<<16|U(p.x));
   TEST(hitAt(p.x,p.y));PetProc(pet,i==208?0x201:0x202,i==208,loc);
   if(i==210)TEST(moonlight.gift.motion.contact==ticks);
  }
  if(i==120||i==295)TEST(!moonlight.gift.motion.age);
  if(i==305){Pt pt=moonlight.head;L loc=L(U(pt.y)<<16|U(pt.x));
   TEST(hitAt(pt.x,pt.y));PetProc(pet,0x201,1,loc);PetProc(pet,0x202,0,loc);TEST(moonlight.stroke==ticks);}
  if(i%6==0)std::fprintf(stderr,"%d %d gem %d %d head %d %d\n",i,int(moonlight.gift.motion.age),moonlight.gem.x,moonlight.gem.y,moonlight.head.x,moonlight.head.y);
  TEST(at.x==displayAt.x&&at.y==displayAt.y);
  reel::ink(day?0xeaeaf3:0x17172b);cairo_paint(reel::cr);reel::paint(x,y);
  if(cursor){
   if(i>=296){
    float s=f(296,304)-f(307,323);
    p.x+=int(s*(moonlight.head.x-p.x));p.y+=int(s*(moonlight.head.y-p.y));
   }
   H cr=reel::cr;cairo_save(cr);cairo_translate(cr,x+p.x,y+p.y);
   for(int k=0;k<2;k++){
    bool down=(i>=208&&i<=210)||i==305;
    reel::ink(k?(down?0xffbe74:0xffffff):0x282033);
    cairo_move_to(cr,0,0);cairo_line_to(cr,1,18);cairo_line_to(cr,5,14);
    cairo_line_to(cr,9,22);cairo_line_to(cr,13,20);cairo_line_to(cr,9,12);
    cairo_line_to(cr,16,11);cairo_close_path(cr);
    if(k)cairo_fill(cr);else{cairo_set_line_width(cr,3);cairo_stroke(cr);}
   }
   cairo_restore(cr);
  }
  cairo_surface_flush(film);
  TEST(std::fwrite(cairo_image_surface_get_data(film),4,dim*dim,stdout)==dim*dim);
 }
 TEST(!empty&&!violation&&!clipped&&!borders);
 cairo_destroy(reel::cr);cairo_surface_destroy(film);freeFrame();TEST(!liveBytes);
}
