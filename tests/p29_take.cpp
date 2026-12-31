// Same input and time base for P28 and P29. Stream BGRA at 30 fps.
#include "capture.cpp"
#include "reel_paint.h"
int main(){
 constexpr int w=704,h=704;
 initDemo(560);cfg.quiet=cfg.eco=0;
 act(VIEW_PEEK);dismiss();act(NIGHT);act(TEMP_IDLE);
 H film=cairo_image_surface_create(0,w,h);reel::cr=cairo_create(film);
 Q startTime=ticks;
 for(int i=-15;i<360;++i){
  if(i==26)act(TEMP_HAPPY);
  if(i==90){act(TEMP_IDLE);act(VIEW_BODY);dismiss();act(MOONLIGHT);}
  if(i==250){act(STARGIFT);mouse={displayAt.x+frame.pitch/4,displayAt.y+frame.h/3};}
  ticks=startTime+(i+16)*1000/30;
  PetProc(pet,0x113,1,0);if(i<0)continue;
  inspect(i);
  if(i==315)moonlight.tap(moonlight.gem,frame.h,ticks);
  TEST(frame.pitch<=w&&frame.totalH()<=h-64);
  reel::ink(0x19192e);cairo_paint(reel::cr);
  reel::text(36,48,26,BAI_VERSION_PREVIEW==29?"P29   /   修改后":"P28   /   修改前",BAI_VERSION_PREVIEW==29?0xffd498:0xc2b9df,1);
  reel::text(540,48,22,i<90?"星轨夜航":i<250?"掌心星航":"掌心接星",0xe1defa);
  reel::line(36,70,w-36,70,0xc0baef,.24);
  reel::paint((w-frame.pitch)/2,68+(h-68-frame.totalH())/2);
  cairo_surface_flush(film);
  TEST(std::fwrite(cairo_image_surface_get_data(film),4,w*h,stdout)==w*h);
 }
 TEST(!empty&&!violation&&!borders&&!clipped);
 cairo_destroy(reel::cr);cairo_surface_destroy(film);freeFrame();TEST(!liveBytes);
}
