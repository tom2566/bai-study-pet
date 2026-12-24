// Separate MSVC test entry point. Production build.cmd compiles src/bai.cpp
// directly and therefore contains neither this recorder nor its output path.
#include "../src/win.h"
#define BAI_NATIVE_REEL 1
void recordPresented(Q start,Pt pos,Pt size,const U* pixels,B opacity){
 static H file;static Q begin,last;
 if(!begin){
  if(!start)return;
  begin=start;
  file=CreateFileW(L"windows-reel.raw",0x40000000,0,nullptr,1,0x80,nullptr);
 }
 if(file==INVALID||!file)return;
 Q time=GetTickCount64();
 if(last&&time-last<33)return;
 last=time;
 int head[6]={int(time-begin),pos.x,pos.y,size.x,size.y,opacity};
 U length=U(size.x*size.y*4),done=0;
 if(!WriteFile(file,head,sizeof(head),&done,nullptr)||done!=sizeof(head)||
    !WriteFile(file,pixels,length,&done,nullptr)||done!=length||head[0]>=24100){
  CloseHandle(file);file=nullptr;
 }
}
#include "../src/bai.cpp"
