// Windows preview capture. Feed a local cursor to the scene only.
// Save the exact DIB after each successful layered-window presentation.
#include <stdio.h>
#include <stdlib.h>
#include "../src/win.h"
extern "C" int PeekMessageW(Msg*,H,U,U,U);
extern "C" int SleepEx(U,int);
extern "C" U timeBeginPeriod(U);
extern "C" U timeEndPeriod(U);
extern "C" int SetProcessDPIAware();
static Pt takePoint;
static int previewCursor(Pt *p){ *p=takePoint;return 1; }
#define GetCursorPos previewCursor
#include "../src/bai.cpp"
#undef GetCursorPos
int main(int argc,char **argv){
 if(argc<3)return 1;
 SetProcessDPIAware();
 instance=GetModuleHandleW(nullptr);CoInitializeEx(nullptr,2);
 GdiInit g{1};if(GdiplusStartup(&gdipToken,&g,nullptr))return 2;
 defaults(cfg);book.init();dir.pref.reset();book.follow=1;cfg.height=atoi(argv[1]);
 now=1000;auto& m=moonlight;m.enter(now,true);
 if(!makeFrame()||!m.prepare(frame.h))return 3;
 Rect a=workAt(1,1);
 int w=frame.pitch,h=frame.totalH();
 cfg.x=a.l+24+(w-homeWidth())/2;cfg.y=a.b-h-12;
 displayAt=chairToWindow(a);
 if(!registerClass(L"Bai.Visual.Take",DefWindowProcW,ID(32512)))return 4;
 pet=CreateWindowExW(EX_LAYER|EX_NOACT|8|0x20,L"Bai.Visual.Take",TITLE,STYLE_POP,
    displayAt.x,displayAt.y,w,h,nullptr,nullptr,instance,nullptr);
 if(!pet)return 5;
 FILE *out=fopen(argv[2],"wb");if(!out)return 6;
 fprintf(stderr,"%d %d\n",w,h);
 timeBeginPeriod(1);
 Q startMs=GetTickCount64();
 for(int frameNo=0;frameNo<461;frameNo++){
  Msg msg;
  while(PeekMessageW(&msg,nullptr,0,0,1)){
   TranslateMessage(&msg);DispatchMessageW(&msg);
  }
  int i=frameNo-93;
  auto ramp=[&](int x,int y){return moon::fade(float(i),float(x),float(y));};
  float near=ramp(10,36)-ramp(61,77)+ramp(122,150)-ramp(211,246);
  float high=ramp(146,172)-ramp(176,201);
  Pt p{int(w*(-.09f+.366f*near+.21f*high)+.5f),int(h*(.46f-.193f*near-.03f*high)+.5f)};
  if(i>=296){
   float s=ramp(296,304)-ramp(307,323);
   p.x+=int(s*(m.head.x-p.x));p.y+=int(s*(m.head.y-p.y));
  }
  takePoint={p.x+displayAt.x,p.y+displayAt.y};
  now=1000+frameNo*1000/30;
  if(argc==3)while(GetTickCount64()-startMs<now-1000)SleepEx(1,0);
  if(!paintPet()||!m.on)return 7;
  if(!frameNo)ShowWindow(pet,4);
  if(!IsWindowVisible(pet))return 8;
  Q elapsed=GetTickCount64()-startMs;
  if(i==210||i==305){
   if(!hitAt(p.x,p.y))return 9;
   m.tap(p,frame.h,now);
   if((i==210?m.gift.motion.contact:m.stroke)!=now)return 10;
  }
  fprintf(stderr,"%d %d %d %d %d %d %d %d %d %d %llu\n",frameNo,p.x,p.y,m.palm.x,m.palm.y,
    m.gem.x,m.gem.y,m.head.x,m.head.y,int(m.gift.motion.age),elapsed);
  if(fwrite(bits,4,w*h,out)!=size_t(w*h))return 11;
 }
 fclose(out);timeEndPeriod(1);DestroyWindow(pet);
 m.stop();freeFrame();GdiplusShutdown(gdipToken);CoUninitialize();return 0;
}
