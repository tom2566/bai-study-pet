// P18/P19 route-B common replay: actual menu FLY command, unchanged route,
// original timestamps and window origin/size/opacity. Raw record format:
// six int32 (ms,x,y,w,h,opacity), followed by w*h PM BGRA pixels.
#include "capture.cpp"
#include <algorithm>
#include <vector>
int main(int argc,char**argv){
 TEST(argc==4);int h=std::atoi(argv[1]),suit=std::atoi(argv[2]);
 bool film=!std::strcmp(argv[3],"film");TEST(h>=130&&h<=960&&suit>=0&&suit<=2&&(film||!std::strcmp(argv[3],"check")));
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1400;draw();nextBlink=~0ULL;
 Q zero=now;int anchorX=cfg.x,anchorY=cfg.y;Pt chair=displayAt;int seatWidth=frame.pitch,seatHeight=frame.totalH();
 std::vector<double> active;double command=0;int flightFrames=0,loX=displayAt.x,loY=displayAt.y,hiX=loX+frame.pitch,hiY=loY+frame.totalH();
 for(int i=0;i<240;i++){
  now=ticks=zero+i*1000/30;
  if(i==15){std::clock_t t=std::clock();act(FLY);command=(std::clock()-t)*1000./CLOCKS_PER_SEC;TEST(dir.route.active);}
  std::clock_t t=std::clock();PetProc(pet,0x113,1,0);double cpu=(std::clock()-t)*1000./CLOCKS_PER_SEC;
  bool flying=i>=15&&now<zero+500+lapTime;
  TEST(dir.route.active==flying);
#ifdef BAI_P20_FLIGHT_SPACE
  TEST(stage==(flying&&dir.route.airborne(now)?Airborne:Seated));
  if(flying){flightFrames++;active.push_back(cpu);if(stage==Airborne)TEST(flightImages);}
#else
  TEST(stage==(flying?Airborne:Seated));
  if(flying){flightFrames++;active.push_back(cpu);TEST(flightImages);}
#endif
  else TEST(frame.pitch==seatWidth&&frame.totalH()==seatHeight);
  TEST(cfg.x==anchorX&&cfg.y==anchorY);inspect(i);
  loX=small(loX,displayAt.x);loY=small(loY,displayAt.y);hiX=big(hiX,displayAt.x+frame.pitch);hiY=big(hiY,displayAt.y+frame.totalH());
  if(film){int head[]={i*1000/30,displayAt.x,displayAt.y,frame.pitch,frame.totalH(),opacity};TEST(std::fwrite(head,4,6,stdout)==6);TEST(std::fwrite(bits,4,frame.pitch*frame.totalH(),stdout)==size_t(frame.pitch*frame.totalH()));}
 }
 TEST(flightFrames>=lapTime*30/1000-1&&displayAt.x==chair.x&&displayAt.y==chair.y);
 TEST(!empty&&!borders&&!violation&&!clipped);
 std::sort(active.begin(),active.end());
 std::fprintf(stderr,"Flight same input FLY f15, 240 frames@30Hz, suit %d, nominal %d; %d active frames, motion bounds %d,%d..%d,%d; command CPU %.3fms, warm median %.3fms p95 %.3fms max %.3fms, tracked peak %llu B\n",suit,h,flightFrames,loX,loY,hiX,hiY,command,active[active.size()/2],active[active.size()*95/100],active.back(),peakBytes);
 if(!film){act(FLY);TEST(dir.route.active);now=ticks+=700;draw();act(FLY);TEST(!dir.route.active&&stage==Seated&&cfg.x==anchorX&&cfg.y==anchorY);}
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS P19 flight comparison (%d checks)\n",checks);
}
