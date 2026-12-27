#include "capture.cpp"
static L localPoint(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
int main(int argc,char** argv){
 int height=argc>1?std::atoi(argv[1]):386,suit=argc>2?std::atoi(argv[2]):0;
 bool film=argc>3;
 initDemo(height);cfg.quiet=cfg.eco=0;book.follow=1;
 act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();
 mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 int hitX=0,hitY=0,best=10000000;
 int tx=frame.pad+frame.w*140/1000,ty=frame.pad+frame.h*335/1000;
 for(int y=frame.pad;y<frame.pad+frame.h;y++)for(int x=frame.pad;x<frame.pad+frame.w;x++){
  if((bits[y*frame.pitch+x]>>24)<210||zone(stage,(x-frame.pad)*1000/frame.w,(y-frame.pad)*1000/frame.h,current)!=Wing)continue;
  int dx=x-tx,dy=y-ty,d=dx*dx+dy*dy;if(d<best){best=d;hitX=x;hitY=y;}
 }
 TEST(best<10000000);Q zero=now;int area=frame.pitch*frame.totalH();
 std::fprintf(stderr,"Stretch clip: %dx%d 150 frames at 30 Hz, wing down f15/up f20\n",frame.pitch,frame.totalH());
 for(int i=0;i<150;i++){
  now=ticks=zero+i*1000/30;
  if(i>=15&&i<=20)mouse={displayAt.x+hitX,displayAt.y+hitY};
  else mouse={9000,9000};
  if(i==15){PetProc(pet,0x201,1,localPoint(hitX,hitY));TEST(pressed&&downSpot==Wing);}
  if(i==20){PetProc(pet,0x202,0,localPoint(hitX,hitY));TEST(!pressed&&fx.stretching(now)&&current==Idle);}
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==28){auto p=fx.stretch(now);TEST(p.wing[0].fold>p.wing[1].fold);}
  if(i==60){auto p=fx.stretch(now);TEST(p.reach>=900&&p.wing[0].root>450&&p.wing[1].root>450&&p.lids>0);}
  if(i==123)TEST(!fx.stretching(now));
  if(film)std::fwrite(bits,4,area,stdout);
 }
 // Cooldown and every important cancellation path.
 TEST(!fx.beginStretch(now,1,suit));
 now=ticks+=11000;TEST(fx.beginStretch(now,1,suit));now=ticks+=230;draw();
 TEST(fx.stretching(now)&&fx.stretch(now).wing[1].fold>fx.stretch(now).wing[0].fold);
 cfg.quiet=1;draw();TEST(!fx.stretching(now));cfg.quiet=0;
 now=ticks+=11000;TEST(fx.beginStretch(now,0,suit));cfg.eco=1;draw();TEST(!fx.stretching(now));cfg.eco=0;
 now=ticks+=11000;TEST(fx.beginStretch(now,0,suit));dir.pref.reduce=1;draw();TEST(!fx.stretching(now));dir.pref.reduce=0;
 now=ticks+=11000;TEST(fx.beginStretch(now,0,suit));dragging=true;draw();TEST(!fx.stretching(now));dragging=false;
 now=ticks+=11000;TEST(fx.beginStretch(now,0,suit));act(BOOK);draw();TEST(!fx.stretching(now));act(TEMP_IDLE);draw();
 now=ticks+=2000;draw();now=ticks+=11000;TEST(fx.beginStretch(now,0,suit));act(suit==0?KNIT:SILVER);draw();TEST(!fx.stretching(now));
 now=ticks+=11000;TEST(fx.beginStretch(now,0,cfg.outfit));showPet(false);TEST(!fx.stretching(now));showPet(true);
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS stretch %d suit %d (%d checks)\n",height,suit,checks);
}
