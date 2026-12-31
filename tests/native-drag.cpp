// Exercise shipping PetProc with a private pointer and an unshown test window.
// There are no desktop mouse events, global capture or profile reads/writes.
#include <stdio.h>
#include "../src/win.h"
static Pt qaPointer;
static H qaCapture;
static int qaCursor(Pt* out){*out=qaPointer;return 1;}
static H qaGrab(H h){H old=qaCapture;qaCapture=h;return old;}
static int qaRelease(){qaCapture=nullptr;return 1;}
#define GetCursorPos qaCursor
#define SetCapture qaGrab
#define ReleaseCapture qaRelease
#include "../src/bai.cpp"
#undef GetCursorPos
#undef SetCapture
#undef ReleaseCapture
#define CHECK(expr) do {if(!(expr)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr);return 1;}}while(0)
static int runDrag(int scale){
 defaults(cfg);book.init();dir.pref.reset();dpi=scale;
 auto& actor=moonlight;
 now=GetTickCount64();actor.enter(now,true);
 CHECK(makeFrame()&&actor.prepare(frame.h));
 Rect bounds=workAt(1,1);
 cfg.x=(bounds.l+bounds.r-homeWidth())/2;
 cfg.y=(bounds.t+bounds.b-homeHeight())/2;
 displayAt=chairToWindow(bounds);qaPointer={bounds.l-1000,bounds.t-1000};
 CHECK(paintPet()&&actor.on);
 Pt original=displayAt,head=actor.head;
 CHECK(hitAt(head.x,head.y));
 L point=(L(head.y)<<16)|head.x;
 qaPointer={head.x+displayAt.x,head.y+displayAt.y};
 PetProc(pet,0x201,1,point); CHECK(pressed&&qaCapture==pet);
 qaPointer.x+=2;PetProc(pet,0x200,1,point);CHECK(!dragging);
 qaPointer.x+=34;qaPointer.y-=22;
 PetProc(pet,0x200,1,point);CHECK(dragging);
 PetProc(pet,0x202,0,point);
 CHECK(!pressed&&!dragging&&!qaCapture&&needWrite);
 CHECK(!actor.stroke&&!actor.gift.motion.contact);
 CHECK(displayAt.x==original.x+36&&displayAt.y==original.y-22);
 head=actor.head;point=(L(head.y)<<16)|head.x;
 PetProc(pet,0x201,1,point);PetProc(pet,0x202,0,point);
 CHECK(actor.stroke>0&&!pressed&&!dragging&&!qaCapture);
 printf("PASS layout DPI %d, %dx%d, dead zone, drag +36/-22, release, head tap\n",
         scale,frame.pitch,frame.totalH());
 actor.stop();freeFrame();needWrite=false;KillTimer(pet,1);animMs=0;
 return 0;
}
int main(){
 instance=GetModuleHandleW(nullptr);CoInitializeEx(nullptr,2);
 GdiInit g{1};CHECK(GdiplusStartup(&gdipToken,&g,nullptr)==0);
 CHECK(registerClass(L"Bai.Drag.Check",DefWindowProcW,ID(32512)));
 pet=CreateWindowExW(EX_LAYER|EX_NOACT|EX_TOOL,L"Bai.Drag.Check",TITLE,STYLE_POP,
                     0,0,100,100,nullptr,nullptr,instance,nullptr);
 CHECK(pet);
 const int scales[]={96,120,144,192};
 for(int scale:scales)if(runDrag(scale))return 1;
 DestroyWindow(pet);GdiplusShutdown(gdipToken);CoUninitialize();return 0;
}
