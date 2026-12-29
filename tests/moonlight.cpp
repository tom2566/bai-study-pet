#include "capture.cpp"
static void clickMoon(Pt p){
 mouse={displayAt.x+p.x,displayAt.y+p.y};
 L pt=L((U(p.y)&65535)<<16|(U(p.x)&65535));
 TEST(hitAt(p.x,p.y));
 PetProc(pet,0x201,1,pt);TEST(pressed);
 PetProc(pet,0x202,0,pt);TEST(!pressed);mouse={9000,9000};
}
static void savePose(const char* name){
 H s=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
 TEST(!cairo_surface_write_to_png(s,name));cairo_surface_destroy(s);
}
int main(int argc,char**argv){
 int size=argc>1?std::atoi(argv[1]):386;
 initDemo(size);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();
 if(argc>2)savePose("obj/old.png");
 int oldW=frame.pitch;Pt chair{cfg.x,cfg.y};
 act(MOONLIGHT);TEST(moonlight.on&&moonWide&&moonlight.portrait.p&&moonlight.dragon.p);
 Q begin=ticks;int w=frame.pitch,h=frame.totalH();
 Pt rest=displayAt;
 std::fprintf(stderr,"P23 %dx%d home %d %d time %llu\n",w,h,rest.x,rest.y,begin);
 for(int i=0;i<=186;i++){
  ticks=begin+i*1000/30;PetProc(pet,0x113,1,0);inspect(i);
  TEST(moonlight.on&&moonWide&&cfg.x==chair.x&&cfg.y==chair.y);
  if(argc>2&&(i%10==0||i==8)){
   char path[80];std::snprintf(path,sizeof(path),"obj/new%03d.png",i);savePose(path);
  }
  if(i==30)TEST(moonlight.lookX<-.6f);
  if(i==70)TEST(moonlight.lookX>.65f&&moonlight.lookY<-.5f);
  if(i==162){TEST(rest.x==displayAt.x&&rest.y==displayAt.y);}
  if(i==164)clickMoon(moonlight.head);
  if(i==171)TEST(moonlight.stroke!=0);
 }
 book.follow=1;
 mouse={displayAt.x+moonlight.head.x+size/2,displayAt.y+moonlight.head.y};
 for(int n=0;n<10;n++){ticks+=44;PetProc(pet,0x113,1,0);}
 TEST(moonlight.lookX>.8f);
 book.follow=0;
 for(int n=0;n<16;n++){ticks+=44;PetProc(pet,0x113,1,0);}
 TEST(moonlight.lookX<.02f);
 clickMoon(moonlight.palm);TEST(moonlight.launch==ticks);
 act(MOONLIGHT);TEST(!moonlight.on&&!moonWide&&!moonlight.portrait.p&&frame.pitch==oldW);
 act(MOONLIGHT);act(ATELIER_MODE);TEST(!moonlight.on&&artStage.active());act(ATELIER_MODE);
 TEST(!empty&&!borders&&!violation&&!clipped);
 freeFrame();TEST(!liveBytes);
 std::printf("PASS P23 route, tap, release and Atelier return | %d checks | %llu peak bytes\n",checks,peakBytes);
}
