#include "capture.cpp"
static void snap(int suit,int size,int i){
 H art=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),frame.pitch*4);
 char file[96];std::snprintf(file,sizeof(file),"obj/greet-%d-%d-%03d.png",suit,size,i);
 TEST(!cairo_surface_write_to_png(art,file));cairo_surface_destroy(art);
}
int main(int argc,char**argv){
 int size=argc>1?std::atoi(argv[1]):580,suit=argc>2?std::atoi(argv[2]):0;
 // Sweep every millisecond to include phases skipped at 30 or 60 Hz.
 ResponseMotion motion{};
 motion.waveHello(1000,suit);motion.greetContact=2000;
 int lastX=0,lastY=0,lo=0,hi=0;
 for(int ms=0;ms<2840;ms++){
  GreetingPose hand{};hand.start(nullptr,nullptr,size,suit,ms,motion.greetingImpact(1000+ms));
  Posture pose{};pose.set(1000+ms,motion,nullptr,&hand);
  Posture::Arm arm{};arm.bind(pose,hand);
  Pt palm=hand.palm(),out=arm.screen(palm),back=arm.local(out.x,out.y);
  TEST(std::abs(palm.x-back.x)<256&&std::abs(palm.y-back.y)<256);
  int x=0,y=0;pose.at(790,1491,1055).map(-230,x,y);TEST(!x&&!y);
  pose.at(300,1491,1055).map(0,x,y);
  if(ms)TEST(std::abs(x-lastX)<3*256&&std::abs(y-lastY)<3*256);
  lo=small(lo,x);hi=big(hi,x);lastX=x;lastY=y;
 }
 TEST(hi-lo>25*256);
 initDemo(size);cfg.quiet=cfg.eco=0;book.follow=1;
 act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();now=ticks+=700;draw();nextBlink=~0ULL;
 mouse={9000,9000};
 act(HELLO_WAVE);Q start=now;
 TEST(fx.greetAt);
 TEST(suit==0?waveArt!=nullptr:(greetingSleeve&&greetingHand&&greetingSuit==suit));
 TEST(animMs==(frame.h>=700?30:15));
 int frames=(fx.greetingLength()+150)*60/1000;
 for(int i=0;i<=frames;i++){
  now=ticks=start+i*1000/60;PetProc(pet,0x113,1,0);inspect(i);
  if(fx.greetRadius){
   TEST(hitAt(fx.greetX,fx.greetY));
   TEST(fx.greetingHit(now,fx.greetX,fx.greetY));
  }
  if(i==(suit==0?96:60)){
   int hx=fx.greetX,hy=fx.greetY;
   // The two-joint palm centre is registered before the same body draw.
   // Find an actual anatomy pixel away from the edge of the hand at small sizes.
   bool found=false;
   for(int dy=-fx.greetRadius/2;dy<=fx.greetRadius/2&&!found;dy++)
    for(int dx=-fx.greetRadius/2;dx<=fx.greetRadius/2&&!found;dx++)
     if(hitAt(hx+dx,hy+dy)&&fx.greetingHit(now,hx+dx,hy+dy)){hx+=dx;hy+=dy;found=true;}
   TEST(found);
   int xp=cfg.xp,clicks=clickCounts[Body]+clickCounts[Head]+clickCounts[Wing]+clickCounts[Horn]+clickCounts[Tail];
   auto at=L((U(hy)&65535)<<16|(U(hx)&65535));
   mouse={displayAt.x+hx,displayAt.y+hy};
   PetProc(pet,0x201,1,at);TEST(pressed&&fx.greetPress&&fx.greetContact==now);
   PetProc(pet,0x202,0,at);TEST(!pressed&&!fx.greetPress&&fx.greeting(now));
   TEST(cfg.xp==xp&&clicks==clickCounts[Body]+clickCounts[Head]+clickCounts[Wing]+clickCounts[Horn]+clickCounts[Tail]);
   mouse={9000,9000};
  }
  if((argc<=3&&i%8==0)||(argc>3&&argv[3][0]!='q'))snap(suit,size,i);
 }
 TEST(!fx.greetAt&&current==Idle&&!fx.snowAt);
 act(HELLO_WAVE);now=ticks+=900;draw();
 TEST(fx.greetAt);
 act(VIEW_PEEK);TEST(!fx.greetAt&&!greetingSleeve&&!greetingHand&&!waveArt);
 act(VIEW_BODY);dismiss();now=ticks+=650;draw();act(HELLO_WAVE);TEST(fx.greetAt);
 mouse={displayAt.x+frame.pad+frame.w*45/100,displayAt.y+frame.pad+frame.h*20/100};
 int x=mouse.x-displayAt.x,y=mouse.y-displayAt.y;
 PetProc(pet,0x201,1,L((U(y)&65535)<<16|(U(x)&65535)));TEST(!fx.greetAt);
 PetProc(pet,0x215,0,0);TEST(!pressed);
 ResponseMotion q{};
 TEST(!q.returnGreeting(1000,false,true));
 TEST(!q.returnGreeting(40000,true,true));
 TEST(!q.returnGreeting(42000,false,true));
 TEST(q.returnGreeting(92000,true,true));q.waveHello(92000,suit);
 TEST(!q.returnGreeting(94000,false,true));TEST(!q.returnGreeting(150000,true,true));
 TEST(!q.greeting(92000+q.greetingLength()+1));
 freeFrame();TEST(!liveBytes&&!greetingSleeve&&!greetingHand&&!waveArt);
 TEST(!empty&&!borders&&!violation&&!clipped);
 std::printf("PASS greeting size=%d suit=%d (%d checks)\n",size,suit,checks);
}
