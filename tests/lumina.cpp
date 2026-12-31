// Regression for P10 coverage, independent light clock and shape-only hits.
#include "capture.cpp"
int main(){
 for(int a=0;a<256;a++)for(int b=0;b<256;b++){
  U front=U(a)*0x01010101u,back=U(b)*0x01010101u;
  U c=overPM(front,back);
  TEST(c==U(a+(b*(255-a)+127)/255)*0x01010101u);
  U mix1=mix(front,back,167);
  TEST(mix1==U((a*89+b*167+128)/256)*0x01010101u);
  if(a%16==0&&b%16==0){
   U x=U(a)<<24|U(a/2)<<16|U(a/3)<<8|U(a/4);
   reflected(x,0xffa8d8ff,b);
   TEST(x>>24==U(a)&&(x&255)<=U(a)&&(x>>8&255)<=U(a)&&(x>>16&255)<=U(a));
  }
 }
 GiftPath held=GiftPath::at(1040,1000),still=GiftPath::at(1040,8000);
 TEST(!held.flight&&!still.flight&&held.light==1024&&still.light==1024);
 TEST(magnitude(held.x-still.x)<10*256&&magnitude(held.y-still.y)<13*256);
 for(int t=1200;t<=2200;t+=10){
  auto p=GiftPath::at(t,1234),q=GiftPath::at(t+10,1234);
  TEST(q.flight>=p.flight&&q.x<=p.x&&p.r>=q.r&&q.light<=p.light);
 }
 for(int size:{160,386,960}){
  initDemo(size);cfg.quiet=cfg.eco=0;book.follow=1;act(VIEW_BODY);act(NIGHT);
  now=ticks+=650;dismiss();draw();nextBlink=~0ULL;
  int x=frame.pad+frame.w*262/1000,y=frame.pad+frame.h*458/1000;
  TEST(hitShape&&hitAt(x,y));
  // Passive hover wakes the fast timer but does not render on every event.
  mouse={displayAt.x+x,displayAt.y+y};
  now=ticks+=80;PetProc(pet,0x200,0,0);
  TEST(fx.trackingUntil>=now&&animMs==(frame.h>=700?30:15));
  Q step=fx.lastStep;
  for(int i=0;i<4;i++)PetProc(pet,0x200,0,0);
  TEST(fx.lastStep==step);TEST(!hitAt(-1,0)&&!hitAt(0,frame.totalH()));
  auto point=[](int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));};
  mouse={displayAt.x+x,displayAt.y+y};
  PetProc(pet,0x201,1,point(x,y));now=ticks+=135;draw();
  TEST(fx.offering);
  int pass=0;
  for(int t=0;t<=1600;t+=32){
   now=ticks+=32;draw();inspect(t);
   for(int i=0;i<frame.pitch*frame.totalH();++i){
    if(hitShape[i]>=22||bits[i]>>24<22)continue;
    int xx=i%frame.pitch,yy=i/frame.pitch;
    TEST(PetProc(pet,0x84,0,point(displayAt.x+xx,displayAt.y+yy))==-1);pass++;
    break;
   }
  }
  TEST(pass>10&&fx.progress(now)==fx.apex);
  PetProc(pet,0x202,0,point(x,y));
  now=ticks+=1420;draw();TEST(!fx.snowAt);
  freeFrame();TEST(!hitShape&&!liveBytes);
  fx.reset();dir.route.finish();
 }
 TEST(!empty&&!borders&&!violation&&!clipped);
 std::printf("PASS P10: %d coverage, trajectory and decorative hit assertions.\n",checks);
}
