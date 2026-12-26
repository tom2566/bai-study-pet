// Separate MSVC test entry point. Production build.cmd compiles src/bai.cpp
// directly and therefore contains neither this recorder nor its output path.
#include "../src/win.h"
#define BAI_NATIVE_REEL 1
extern "C" int QueryPerformanceFrequency(L*);
extern "C" int QueryPerformanceCounter(L*);
// Separate high-resolution presentation timeline. The image sampler below
// intentionally skips frames, so its frame count cannot be used as an FPS.
static void stamp(bool end){
 static L base,freq;static U elapsed[4096],n;
 L q=0;if(!QueryPerformanceCounter(&q))return;
 if(!n){base=q;if(!QueryPerformanceFrequency(&freq)||freq<=0)return;}
 if(n<4096)elapsed[n++]=U((q-base)*1000000/freq);
 if(!end)return;
 H h=CreateFileW(L"windows-present.bin",0x40000000,0,nullptr,1,0x80,nullptr);
 if(h&&h!=INVALID){U done=0;WriteFile(h,elapsed,n*4,&done,nullptr);CloseHandle(h);}
}
void recordPresented(Q start,Pt pos,Pt size,const U* pixels,B opacity){
 static H file;static Q begin,last;
 if(!begin){
  if(!start)return;
  begin=start;
  file=CreateFileW(L"windows-reel.raw",0x40000000,0,nullptr,1,0x80,nullptr);
 }
 if(file==INVALID||!file)return;
 Q time=GetTickCount64();
 bool take=!last||time-last>=30;
 stamp(take&&time-begin>=24100);
 if(!take)return;
 last=time;
 int head[6]={int(time-begin),pos.x,pos.y,size.x,size.y,opacity};
 U length=U(size.x*size.y*4),done=0;
 if(!WriteFile(file,head,sizeof(head),&done,nullptr)||done!=sizeof(head)||
    !WriteFile(file,pixels,length,&done,nullptr)||done!=length||head[0]>=24100){
  CloseHandle(file);file=nullptr;
 }
}
#include "../src/bai.cpp"
