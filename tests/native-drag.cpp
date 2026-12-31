// Exercise shipping PetProc with a private pointer and an unshown test window.
// There are no desktop mouse events, global capture or profile reads/writes.
#include <stdio.h>
#include "../src/win.h"
static Pt qaPointer;
static H qaCapture;
static Rect mockArea{};
static int qaMonitor(H monitor,Monitor *info){
 if(!mockArea.r)return GetMonitorInfoW(monitor,info);
 info->work=info->screen=mockArea;info->flags=1;return 1;
}
#define GetMonitorInfoW qaMonitor
static int qaCursor(Pt* out){*out=qaPointer;return 1;}
static H qaGrab(H h){H old=qaCapture;qaCapture=h;return old;}
static int qaRelease(){qaCapture=nullptr;return 1;}
#define GetCursorPos qaCursor
#define SetCapture qaGrab
#define ReleaseCapture qaRelease
#include "../src/bai.cpp"
#undef GetCursorPos
#undef GetMonitorInfoW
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
 // At high DPI a small desktop may have less than 22 px above the
 // starting position. Require the exact reachable delta on each axis.
 int dx=small(36,big(0,bounds.r-frame.pitch-original.x));
 int dy=-small(22,big(0,original.y-bounds.t));
 CHECK(displayAt.x==original.x+dx&&displayAt.y==original.y+dy);
 CHECK(displayAt.x>=bounds.l&&displayAt.y>=bounds.t);
 CHECK(displayAt.x+frame.pitch<=bounds.r&&displayAt.y+frame.totalH()<=bounds.b);
 head=actor.head;point=(L(head.y)<<16)|head.x;
 PetProc(pet,0x201,1,point);PetProc(pet,0x202,0,point);
 CHECK(actor.stroke>0&&!pressed&&!dragging&&!qaCapture);
 printf("PASS work area %dx%d, DPI %d, %dx%d, dead zone, drag %d/%d, release, head tap\n",
         bounds.r-bounds.l,bounds.b-bounds.t,scale,frame.pitch,frame.totalH(),dx,dy);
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
 const Rect displays[]={{},{0,0,1024,728},{0,0,1280,680},{0,0,1920,1040}};
 for(Rect screen:displays){
  mockArea=screen;
  for(int scale:scales)if(runDrag(scale))return 1;
 }
 DestroyWindow(pet);GdiplusShutdown(gdipToken);CoUninitialize();return 0;
}
