// Same P20/P21 input, actual app size, pixel buffers and desktop coordinates.
// External window is a simulated rectangle only; no external pixels read.
#include "capture.cpp"
int main(){
 workRect={0,0,1600,900};initDemo(386);cfg.eco=cfg.quiet=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 fakeExternal=&handles[99];fakeForeground=fakeExternal;window(fakeExternal).visible=1;
 fakeExternalRect={520,470,1360,850};Pt a=Perch::hip(frame);cfg.x=850-a.x;cfg.y=fakeExternalRect.t-a.y;clampPet();movePet();draw();
 perchMenuTarget=fakeExternal;act(PERCH_WINDOW);TEST(perch.target==fakeExternal);
 Q zero=now;constexpr int frames=250;
 for(int i=0;i<frames;i++){
  now=ticks=zero+i*1000/30;
  if(i==20)act(FLY);
  // During departure, target window glides elsewhere; the pet can observe
  // rectangle movement without tracking its contents or drawing it.
  if(i>=47&&i<=67){int t=ease(i-47,20);int dx=-200*t/1024,dy=92*t/1024;fakeExternalRect={520+dx,470+dy,1360+dx,850+dy};}
  PetProc(pet,0x113,1,0);inspect(i);
  int head[]={i*1000/30,displayAt.x,displayAt.y,frame.pitch,frame.totalH(),opacity,fakeExternalRect.l,fakeExternalRect.t,fakeExternalRect.r,fakeExternalRect.b,int(window(fakeExternal).visible),int(perch.target!=nullptr),mouse.x,mouse.y};
  std::fwrite(head,4,14,stdout);std::fwrite(bits,4,frame.pitch*frame.totalH(),stdout);
 }
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS actual dock-flight film %d frames @30Hz, %d checks\n",frames,checks);
}
