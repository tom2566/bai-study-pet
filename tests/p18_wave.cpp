// Common P17/P18 comparison: identical simulated input, no frame interpolation.
// Usage: p18_wave height suit old|new film|contact|contactfilm
// Film emits raw premultiplied BGRA at 30 Hz (180 frames). Timing uses process
// CPU on the Linux mock, not the actual Windows presentation rate.
#include "capture.cpp"
#include <algorithm>
#include <vector>
static L localPt(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
int main(int argc,char** argv){
 TEST(argc==5);
 int h=std::atoi(argv[1]),suit=std::atoi(argv[2]);
 TEST(h>=130&&h<=960&&suit>=0&&suit<=2);
 bool upgraded=std::strcmp(argv[3],"new")==0;
 TEST(upgraded||std::strcmp(argv[3],"old")==0);
 bool contactFilm=std::strcmp(argv[4],"contactfilm")==0;
 bool film=std::strcmp(argv[4],"film")==0||contactFilm;
 bool tap=std::strcmp(argv[4],"contact")==0||contactFilm;
 TEST(film||tap);
 int length=upgraded&&suit==0?4100:2840;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();
 mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 Q zero=now;int width=frame.pitch,height=frame.totalH();
 int area=width*height;
 std::vector<double> activeCPU;int presented=0,palmFrames=0;
 bool contact=false;
 double triggerCPU=0,firstPaintCPU=0;
 std::fprintf(stderr,"Wave comparison: %dx%d, 180 frames, 30 Hz, HELLO_WAVE f15; mode %s, suit %d, expected %dms\n",width,height,argv[4],suit,length);
 for(int i=0;i<180;i++){
  now=ticks=zero+i*1000/30;
  if(i==15){
   std::clock_t begin=std::clock();
   act(HELLO_WAVE);
   triggerCPU=(std::clock()-begin)*1000./CLOCKS_PER_SEC;
   TEST(fx.greetAt&&fx.greeting(now));
  }
  std::clock_t begin=std::clock();
  PetProc(pet,0x113,1,0);
  double cpu=(std::clock()-begin)*1000./CLOCKS_PER_SEC;
  TEST(frame.pitch==width&&frame.totalH()==height);
  inspect(i);
  if(i>=15&&i<15+length*30/1000){
   TEST(fx.greeting(now));presented++;
   if(i==15)firstPaintCPU=cpu;else activeCPU.push_back(cpu);
   if(fx.greetRadius){
    TEST(hitAt(fx.greetX,fx.greetY));
    TEST(fx.greetingHit(now,fx.greetX,fx.greetY));palmFrames++;
   }
  }
  // Same event semantics (a high-five at 1.60s), using the actual rendered
  // palm centre in each version rather than obsolete fixed screen coords.
  if(tap&&i==63){
   int hx=fx.greetX,hy=fx.greetY;bool found=false;
   for(int dy=-fx.greetRadius/2;dy<=fx.greetRadius/2&&!found;dy++)
    for(int dx=-fx.greetRadius/2;dx<=fx.greetRadius/2&&!found;dx++)
     if(hitAt(hx+dx,hy+dy)&&fx.greetingHit(now,hx+dx,hy+dy)){hx+=dx;hy+=dy;found=true;}
   TEST(found);
   std::fprintf(stderr,"High-five frame %d, palm centre x=%d y=%d radius=%d, actual hit x=%d y=%d\n",i,fx.greetX,fx.greetY,fx.greetRadius,hx,hy);
   int xp=cfg.xp,clicks=clickCounts[Body]+clickCounts[Head]+clickCounts[Wing]+clickCounts[Horn]+clickCounts[Tail];
   mouse={displayAt.x+hx,displayAt.y+hy};
   PetProc(pet,0x201,1,localPt(hx,hy));TEST(pressed&&fx.greetPress&&fx.greetContact==now);
   PetProc(pet,0x202,0,localPt(hx,hy));TEST(!pressed&&!fx.greetPress&&fx.greeting(now));
   TEST(cfg.xp==xp&&clicks==clickCounts[Body]+clickCounts[Head]+clickCounts[Wing]+clickCounts[Horn]+clickCounts[Tail]);
   contact=true;mouse={9000,9000};
  }
  if(i>=15+(length+100)*30/1000)TEST(!fx.greetAt&&current==Idle);
  if(film)TEST(std::fwrite(bits,4,area,stdout)==size_t(area));
 }
 TEST(presented>=length*30/1000-1&&palmFrames>=10&&(!tap||contact));
 TEST(!empty&&!borders&&!violation&&!clipped);
 std::sort(activeCPU.begin(),activeCPU.end());
 std::fprintf(stderr,"Wave active %d paints, %d palm-hotspot frames, command CPU %.3fms, first timer CPU %.3fms, warm median %.3fms p95 %.3fms max %.3fms, tracked allocation peak %llu B\n",
  presented,palmFrames,triggerCPU,firstPaintCPU,activeCPU[activeCPU.size()/2],activeCPU[activeCPU.size()*95/100],activeCPU.back(),peakBytes);
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS P18 comparison (%d checks)\n",checks);
}
