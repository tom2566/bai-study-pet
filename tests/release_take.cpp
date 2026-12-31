// Windows layered-window recording. Only paintPet's own committed pixels are read.
// Run with: ReleaseTake.exe height scene file.raw [fast]. 0 flight, 1 outfits,
// 2 study. The star scene uses window_take.cpp for identical P27/P28/P29 input.
#include <stdio.h>
#include <stdlib.h>
#include "../src/win.h"
extern "C" int PeekMessageW(Msg*,H,U,U,U);
extern "C" int SleepEx(U,int);
extern "C" U timeBeginPeriod(U);
extern "C" U timeEndPeriod(U);
extern "C" int SetProcessDPIAware();
static Pt samplePoint;
static int sampleCursor(Pt *p){*p=samplePoint;return 1;}
#define GetCursorPos sampleCursor
#include "../src/bai.cpp"
#undef GetCursorPos
int main(int argc,char** argv){
 if(argc<4)return 1;
 SetProcessDPIAware();instance=GetModuleHandleW(nullptr);CoInitializeEx(nullptr,2);
 GdiInit g{1};if(GdiplusStartup(&gdipToken,&g,nullptr))return 2;
 defaults(cfg);book.init();dir.pref.reset();book.follow=1;cfg.height=atoi(argv[1]);
 int scene=atoi(argv[2]);auto& m=moonlight;
 now=10000;nextBlink=now+810;seed=24;
 samplePoint={-10000,-10000};
 if(scene==0)m.enter(now,false);
 dir.pref.view=scene==1?CloseUp:Classic;
 if(!makeFrame(scene==1?WindowSeat:Seated))return 3;
 Rect a=workAt(1,1);
 int w=frame.pitch,h=frame.totalH();
 cfg.x=a.l+24+(w-homeWidth())/2;cfg.y=a.b-h-12;
 displayAt=chairToWindow(a);
 if(!registerClass(L"Bai.Take.4",DefWindowProcW,ID(32512)))return 4;
 pet=CreateWindowExW(EX_LAYER|EX_NOACT|8|0x20,L"Bai.Take.4",TITLE,STYLE_POP,
    displayAt.x,displayAt.y,w,h,nullptr,nullptr,instance,nullptr);
 if(!pet)return 5;
 FILE* out=fopen(argv[3],"wb");if(!out)return 6;
 fprintf(stderr,"%d %d\n",w,h);
 timeBeginPeriod(1);
 if(!paintPet())return 7;
 Q startMs=GetTickCount64();
 for(int i=0;i<(scene==0?216:180);i++){
  Msg msg;
  while(PeekMessageW(&msg,nullptr,0,0,1)){
   TranslateMessage(&msg);DispatchMessageW(&msg);
  }
  now=10000+i*1000/30;
  if(scene==1){
   int s=i%60;
   if(!s){cfg.outfit=i<60?Moon:i<120?Homewear:Star;nextBlink=now+410;}
   expression=Happy;expressionUntil=(s>=29&&s<50)?now+55:0;
  }
  if(scene==2){
   expression=(i<20||i>=152)?Idle:i<106?Read:Coffee;
   expressionUntil=now+55;
  }
  if(argc==4)while(GetTickCount64()-startMs<now-10000)SleepEx(1,0);
  if(!paintPet()||frame.pitch!=w||frame.totalH()!=h)return 8;
  if(!i)ShowWindow(pet,4);
  if(!IsWindowVisible(pet))return 9;
  if(!scene&&i==169){
   if(!hitAt(m.head.x,m.head.y))return 10;
   m.tap(m.head,frame.h,now);if(m.stroke!=now)return 11;
  }
  fprintf(stderr,"%d %d %d %d %d %d %d %d %d %d %llu\n",i,displayAt.x,displayAt.y,m.palm.x,m.palm.y,
          cfg.outfit,presentedId,m.head.x,m.head.y,int(stage),GetTickCount64()-startMs);
  if(fwrite(bits,4,w*h,out)!=size_t(w*h))return 12;
 }
 fclose(out);timeEndPeriod(1);DestroyWindow(pet);
 freeFrame();GdiplusShutdown(gdipToken);CoUninitialize();return 0;
}
