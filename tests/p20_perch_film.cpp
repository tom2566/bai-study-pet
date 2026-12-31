// Offscreen simulation of window geometry, using shipping mouse, command,
// actual presentation buffer and desktop position. No desktop pixels read.
#include "capture.cpp"
static L at(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
int main(){
 workRect={0,0,1150,720};initDemo(386);cfg.eco=cfg.quiet=0;book.follow=1;act(SILVER);act(VIEW_BODY);dismiss();
 fakeExternal=&handles[99];fakeForeground=fakeExternal;window(fakeExternal).visible=1;
 fakeExternalRect={315,385,940,660};
 Pt a=Perch::hip(frame);cfg.x=100;cfg.y=40;clampPet();movePet();mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;Q zero=now;
 int cx=frame.pad+frame.w*45/100,cy=frame.pad+frame.h*20/100;
 Pt start{displayAt.x+cx,displayAt.y+cy};
 Pt end{520-a.x+cx,fakeExternalRect.t-a.y+cy};
 int footX=frame.pad+frame.w*380/1000,footY=frame.pad+frame.h*898/1000;
 constexpr int frames=270;
 for(int i=0;i<frames;i++){
  now=ticks=zero+i*1000/30;
  if(i==15){mouse=start;PetProc(pet,0x201,1,at(cx,cy));TEST(pressed);}
  if(i>15&&i<48){
   int t=ease(i-15,32);mouse={start.x+(end.x-start.x)*t/1024,start.y+(end.y-start.y)*t/1024};
   PetProc(pet,0x200,0,at(cx,cy));
  }
  if(i==48){mouse=end;PetProc(pet,0x202,0,at(cx,cy));TEST(perch.target);}
  // An actual change of the target window rectangle, independent of pet.
  if(i>=65&&i<=130){
   int t=ease(i-65,65);int dx=155*t/1024,dy=-55*t/1024;
   fakeExternalRect={315+dx,385+dy,940+dx,660+dy};
  }
  if(i==140){mouse={displayAt.x+footX,displayAt.y+footY};PetProc(pet,0x201,1,at(footX,footY));}
  if(i==143){PetProc(pet,0x202,0,at(footX,footY));mouse={9000,9000};TEST(fx.stepping(now)&&perch.target);}
  if(i==250){fakeMinimized=true;window(fakeExternal).visible=0;}
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==60||i==130||i==200){TEST(perch.target);TEST(displayAt.y+a.y==fakeExternalRect.t);}
  if(i==255)TEST(!perch.target);
  int head[]={i*1000/30,displayAt.x,displayAt.y,frame.pitch,frame.totalH(),opacity,fakeExternalRect.l,fakeExternalRect.t,fakeExternalRect.r,fakeExternalRect.b,int(window(fakeExternal).visible),int(perch.target!=nullptr),mouse.x,mouse.y};
  std::fwrite(head,4,14,stdout);std::fwrite(bits,4,frame.pitch*frame.totalH(),stdout);
 }
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS P20 desktop-geometry real app film: %d frames @30Hz, %d checks\n",frames,checks);
}
