// The same command, mouse and presentation entry points as the shipping app.
// Only the external rectangle/foreground/visibility are simulated.
#include "capture.cpp"
static L localPt(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
static void tickAt(int dt){now=ticks+=dt;PetProc(pet,0x113,1,0);inspect(checks);}
int main(){
 initDemo(386);cfg.eco=cfg.quiet=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1000;draw();
 fakeExternal=&handles[99];fakeForeground=fakeExternal;window(fakeExternal).visible=1;
 fakeExternalRect={400,440,1350,960};Pt a=Perch::hip(frame);
 // Explicit menu command: capture previous foreground as popMenu does.
 perchMenuTarget=fakeForeground;act(PERCH_WINDOW);TEST(perch.target==fakeExternal);
 tickAt(350);TEST(displayAt.y+a.y==fakeExternalRect.t);
 int oldX=displayAt.x,oldY=displayAt.y;
 fakeForeground=nullptr; // follow the attached window, not whatever gains focus
 fakeExternalRect.l+=80;fakeExternalRect.r+=80;fakeExternalRect.t+=36;fakeExternalRect.b+=36;
 tickAt(32);
 TEST(displayAt.x==oldX+80&&displayAt.y==oldY+36);
 TEST(displayAt.y+a.y==fakeExternalRect.t);
 // Target minimizing releases it without moving the character again.
 Pt last=displayAt;fakeMinimized=true;tickAt(32);TEST(!perch.target&&displayAt.x==last.x&&displayAt.y==last.y);fakeMinimized=false;
 // No screen room above a maximized window; reject rather than clip.
 fakeForeground=fakeExternal;fakeExternalRect={0,0,1920,1040};
 TEST(!tryPerch(fakeForeground,false)&&!perch.target);
 // Actual mouse drag release with seat hip within snap threshold.
 fakeExternalRect={410,510,1310,960};
 cfg.x=750-a.x;cfg.y=fakeExternalRect.t-a.y-32;clampPet();movePet();draw();
 int x=frame.pad+frame.w*45/100,y=frame.pad+frame.h*20/100;
 Pt global{displayAt.x+x,displayAt.y+y};mouse=global;
 PetProc(pet,0x201,1,localPt(x,y));TEST(pressed);
 mouse={global.x+30,global.y+32};now=ticks+=60;PetProc(pet,0x200,0,localPt(x,y));TEST(dragging);
 now=ticks+=40;PetProc(pet,0x202,0,localPt(x,y));TEST(!pressed&&!dragging&&perch.target==fakeExternal);
 tickAt(330);TEST(displayAt.y+a.y==fakeExternalRect.t&&displayAt.x+a.x>=fakeExternalRect.l&&displayAt.x+a.x<=fakeExternalRect.r);
 // Moving window outside usable work area detaches, without alpha or edge problems.
 fakeExternalRect.t=3;tickAt(30);TEST(!perch.target);
 // Reattach, then drag away; a click alone does not detach.
 fakeExternalRect={410,510,1310,960};perchMenuTarget=fakeExternal;act(PERCH_WINDOW);tickAt(350);TEST(perch.target);
 global={displayAt.x+x,displayAt.y+y};mouse=global;PetProc(pet,0x201,1,localPt(x,y));TEST(perch.target&&pressed);
 mouse={global.x-145,global.y+90};now=ticks+=40;PetProc(pet,0x200,0,localPt(x,y));TEST(dragging&&!perch.target);
 now=ticks+=35;PetProc(pet,0x202,0,localPt(x,y));TEST(!perch.target&&!pressed);
 TEST(!empty&&!borders&&!violation&&!clipped);
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS P20 actual command, drag, window follow and release (%d checks)\n",checks);
}
