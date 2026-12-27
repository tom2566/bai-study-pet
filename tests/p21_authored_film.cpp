// Actual app entry: authored new reach then authored K1 window roundtrip.
// External window geometry is simulated, all character pixels native code.
#include "capture.cpp"
int main(int argc,char**argv){
 bool old=argc>1;
 workRect={0,0,1600,900};initDemo(386);cfg.eco=cfg.quiet=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 fakeExternal=&handles[99];fakeForeground=fakeExternal;window(fakeExternal).visible=1;
 fakeExternalRect={350,475,1250,835};Pt a=Perch::hip(frame);cfg.x=850-a.x;cfg.y=fakeExternalRect.t-a.y;clampPet();movePet();draw();
 perchMenuTarget=fakeExternal;act(PERCH_WINDOW);TEST(perch.target==fakeExternal);
 Q zero=now;constexpr int frames=335;int active=0;
 for(int i=0;i<frames;i++){
  now=ticks=zero+i*1000/30;
  if(i==15&&!old)act(AUTHORED_REACH);
  if(i==142)act(old?FLY:AUTHORED_FLIGHT);
  if(i>=171&&i<=191){int t=ease(i-171,20);int dx=-160*t/1024,dy=55*t/1024;fakeExternalRect={350+dx,475+dy,1250+dx,835+dy};}
  PetProc(pet,0x113,1,0);inspect(i);
  if(authoredFlight&&stage==Airborne)active++;
  int head[]={i*1000/30,displayAt.x,displayAt.y,frame.pitch,frame.totalH(),opacity,fakeExternalRect.l,fakeExternalRect.t,fakeExternalRect.r,fakeExternalRect.b,int(window(fakeExternal).visible),int(perch.target!=nullptr),mouse.x,mouse.y};
  std::fwrite(head,4,14,stdout);std::fwrite(bits,4,frame.pitch*frame.totalH(),stdout);
 }
 TEST(old||active>100);TEST(!empty&&!borders&&!violation&&!clipped);
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS actual authored window roundtrip %d frames @30Hz, active K1=%d, %d checks\n",frames,active,checks);
}
