// Direct Windows take. Only the pointer is synthetic. No desktop, profile
// or window is touched. Output is premultiplied BGRA at 30 Hz.
#include <stdio.h>
#include <stdlib.h>
#include "../src/win.h"
static Pt pointerAt;
static int syntheticPointer(Pt* p){*p=pointerAt;return 1;}
#define GetCursorPos syntheticPointer
#include "../src/bai.cpp"
#undef GetCursorPos
#ifdef BAI_CRADLE_CHECK
#include "cradle_rig.h"
#endif
int main(int argc,char** argv){
#ifdef BAI_CRADLE_CHECK
 if(!sleeveCheck())return 9;
#endif
 if(argc<3)return 1;
 int height=atoi(argv[1]);
 Frame f{};f.setup(height);f.w=f.h*116/100;f.pitch=f.w+2*f.pad;
 int w=f.pitch,h=f.totalH(),n=w*h;
 instance=GetModuleHandleW(nullptr);CoInitializeEx(nullptr,2);
 GdiInit g{1};if(GdiplusStartup(&gdipToken,&g,nullptr))return 2;
 U* out=(U*)alloc(Q(n)*4);B* mask=(B*)alloc(n);
 auto& m=moonlight;book.follow=1;m.enter(1000,true);
 if(!out||!mask||!m.prepare(f.h))return 3;
 FILE* file=fopen(argv[2],"wb");if(!file)return 4;
 fprintf(stderr,"%d %d\n",w,h);
 for(int i=0;i<368;i++){
  Q t=1000+i*1000/30;
  auto ramp=[&](int a,int b){return moon::fade(float(i),float(a),float(b));};
  float near=ramp(10,36)-ramp(61,77)+ramp(122,150)-ramp(211,246);
  float high=ramp(146,172)-ramp(176,201);
  pointerAt={int(w*(-.09f+.366f*near+.21f*high)+.5f),int(h*(.46f-.193f*near-.03f*high)+.5f)};
  Pt p=pointerAt;
  if(i>=296){
   float s=ramp(296,304)-ramp(307,323);
   p.x+=int(s*(m.head.x-p.x));p.y+=int(s*(m.head.y-p.y));pointerAt=p;
  }
  m.offer(f,out,t,{},false,mask);
  if(i==210||i==305){
   #ifndef BAI_CRADLE_UNLIT
   if(p.x<0||p.x>=w||p.y<0||p.y>=h||!mask[p.y*w+p.x])return 5;
#endif
   m.tap(p,f.h,t);
   if((i==210?m.gift.motion.contact:m.stroke)!=t)return 6;
  }
  if((i==120||i==295||i==367)&&m.gift.motion.age)return 7;
  fprintf(stderr,"%d %d %d %d %d %d %d %d %d %d\n",i,p.x,p.y,m.palm.x,m.palm.y,m.gem.x,m.gem.y,m.head.x,m.head.y,int(m.gift.motion.age));
  if(argc<=3&&fwrite(out,4,n,file)!=size_t(n))return 8;
  for(int j=0;j<n;++j){
   U q=out[j];if(!q)continue;
   U a=q>>24;
   if((q&255)>a||((q>>8)&255)>a||((q>>16)&255)>a)return 10;
   if(j<w||j>=n-w||j%w==0||j%w==w-1)return 11;
  }
 }
 fclose(file);m.stop();release(mask);release(out);
 GdiplusShutdown(gdipToken);CoUninitialize();return 0;
}
