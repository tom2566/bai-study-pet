// Same actual boot input against P18 and route-A P19. No interpolated frames.
// Build P18 normally; add -DBAI_P19_STEP for the actual new StepBeat assertions.
// Args: height suit film|check. Film emits 210 premultiplied BGRA frames at 30Hz.
#include "capture.cpp"
#include <algorithm>
#include <vector>
static L localPoint(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
static void bootInput(bool down){
 int x=frame.pad+frame.w*380/1000,y=frame.pad+frame.h*898/1000;
 if(down)TEST(hitAt(x,y));
 mouse={displayAt.x+x,displayAt.y+y};PetProc(pet,down?0x201:0x202,down?1:0,localPoint(x,y));
 if(!down)mouse={9000,9000};
}
int main(int argc,char**argv){
 TEST(argc==4);int h=std::atoi(argv[1]),suit=std::atoi(argv[2]);
 bool film=!std::strcmp(argv[3],"film");TEST(h>=130&&h<=960&&suit>=0&&suit<=2&&(film||!std::strcmp(argv[3],"check")));
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1400;draw();nextBlink=~0ULL;
 Q zero=now;int w=frame.pitch,z=frame.totalH(),n=w*z;
 std::vector<double> active;double command=0;int activeFrames=0;
 int xp=cfg.xp,clicks=clickCounts[Body]+clickCounts[Head]+clickCounts[Wing]+clickCounts[Horn]+clickCounts[Tail];
 std::fprintf(stderr,"Boot same input: %dx%d, 210 frames @30Hz, down f15/up f18, suit %d, local click %d,%d\n",w,z,suit,frame.pad+frame.w*380/1000,frame.pad+frame.h*898/1000);
 for(int i=0;i<210;i++){
  now=ticks=zero+i*1000/30;
  if(i==15){bootInput(true);TEST(pressed);}
  if(i==18){std::clock_t t=std::clock();bootInput(false);command=(std::clock()-t)*1000./CLOCKS_PER_SEC;TEST(!pressed&&!dragging);}
  std::clock_t t=std::clock();PetProc(pet,0x113,1,0);
  double cpu=(std::clock()-t)*1000./CLOCKS_PER_SEC;
#ifdef BAI_P19_STEP
  if(suit==0){
   if(i==18)TEST(cfg.xp==xp&&clicks==clickCounts[Body]+clickCounts[Head]+clickCounts[Wing]+clickCounts[Horn]+clickCounts[Tail]);
   bool expected=i>=18&&now<zero+18*1000/30+StepBeat::duration;
   TEST(fx.stepping(now)==expected);
   if(expected)activeFrames++;
  }else TEST(!fx.stepping(now));
#endif
  if(i>=18&&i<18+4600*30/1000)active.push_back(cpu);
  TEST(frame.pitch==w&&frame.totalH()==z);inspect(i);
  if(film)TEST(std::fwrite(bits,4,n,stdout)==size_t(n));
 }
 TEST(!empty&&!borders&&!violation&&!clipped);
 std::sort(active.begin(),active.end());
 std::fprintf(stderr,"Boot action %d active frames, up command CPU %.3fms, warm median %.3fms, p95 %.3fms, max %.3fms, peak tracked %llu B\n",activeFrames,command,active[active.size()/2],active[active.size()*95/100],active.back(),peakBytes);
#ifdef BAI_P19_STEP
 if(suit==0&&!film){
  TEST(activeFrames==StepBeat::duration*30/1000);
  // Second tap during cooldown must not launch a repetitive animation.
  bootInput(true);now=ticks+=100;bootInput(false);TEST(!fx.stepping(now));
  // After cooldown, real foot input starts the action again; changing stage
  // interrupts it instead of leaking an animation into another viewport.
  dismiss();mouse={9000,9000};now=ticks=zero+18000;draw();bootInput(true);now=ticks+=100;bootInput(false);TEST(fx.stepping(now));
  act(VIEW_PEEK);TEST(!fx.stepping(now));
 }
#endif
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS P19 boot comparison (%d checks)\n",checks);
}
