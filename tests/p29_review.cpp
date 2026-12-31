// Offscreen regression using the production entry points. Supply output directory.
#include "capture.cpp"
static void snap(const char* dirName,const char* name, int i){
 inspect(i);
 char path[512];std::snprintf(path,sizeof path,"%s/%s-%03d.png",dirName,name,i);
 H img=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
 TEST(cairo_surface_write_to_png(img,path)==0);cairo_surface_destroy(img);
}
int main(int argc,char**argv){
 if(argc<2)return 1;
 initDemo(argc>2?std::atoi(argv[2]):800);
 cfg.quiet=cfg.eco=0;act(VIEW_PEEK);dismiss();
 auto tick=[](int ms){ticks+=ms;PetProc(pet,0x113,1,0);};
 for(int k=0;k<3;++k){
  act(k==0?NIGHT:k==1?SILVER:KNIT);act(TEMP_IDLE);
  for(int i=0;i<6;i++)tick(80);
  TEST(stage==WindowSeat);TEST(presentedId==(k==0?129:k==1?120:128));
  snap(argv[1],"hand",k);
  act(TEMP_HAPPY);tick(210);snap(argv[1],"smile",k);
 }
 act(TEMP_IDLE);act(VIEW_BODY);dismiss();act(STARGIFT);auto& m=moonlight;
 Q startTick=ticks;
 for(int i=0;i<=185;i++){
  if(i==30)mouse={displayAt.x+frame.pitch/4,displayAt.y+frame.h/3};
  if(i==82)mouse={9000,9000};
  tick(int(startTick+(i+1)*1000/30-ticks));
  TEST(m.on&&m.gift.enabled);
  if(i==81||i==143){
    Pt p=i==81?m.gem:m.head;TEST(hitAt(p.x,p.y));m.tap(p,frame.h,ticks);
    TEST((i==81?m.gift.motion.contact:m.stroke)==ticks);
  }
  if(i%6==0||i==81)snap(argv[1],"star",i);else inspect(i);
 }
 act(MOONLIGHT);
 for(int i=0;i<=60;i++){
  tick(95);TEST(m.on&&!m.gift.enabled);
  if(i%6==0)snap(argv[1],"flight",i);else inspect(i);
 }
 act(MOONLIGHT); freeFrame();TEST(!empty&&!violation&&!borders&&!clipped);TEST(!liveBytes);
 std::printf("PASS %d checks, 253 frames, all outfits, star, touch, flight\n",checks);
}
