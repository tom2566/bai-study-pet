// Native parity / timing harness. Uses production resource IDs, rig, vertex
// placement, expression update, PM-alpha readback, hit mask and light pass.
// No dependency on an interactive desktop, no application data or settings.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#define BAI_STAR_GPU
#include "../src/bai.cpp"
extern "C" int QueryPerformanceFrequency(L*);
extern "C" int QueryPerformanceCounter(L*);
static L clockQ(){L q=0;QueryPerformanceCounter(&q);return q;}
static double median(double* a,int n){
 for(int i=1;i<n;i++){
  double v=a[i];int j=i;
  while(j>0&&a[j-1]>v){a[j]=a[j-1];--j;}a[j]=v;
 }
 return a[n/2];
}
static int checkRaster(int height,bool warpOnly){
 Frame f{};f.setup(height);f.w=height*116/100;f.pitch=f.w+2*f.pad;
 int n=f.pitch*f.totalH();
 U* ref=(U*)alloc(Q(n)*4);U* out=(U*)alloc(Q(n)*4);
 B* mask=(B*)alloc(n);B* mask2=(B*)alloc(n);
 auto& m=moonlight;
 m.enter(1000,true);if(!ref||!out||!mask||!mask2||!m.prepare(height))return 2;
 L freq=0;if(!QueryPerformanceFrequency(&freq))return 3;
 // WARP is a deterministic software validation target. Hardware is tried
 // separately and a missing adapter is explicitly reported.
 for(int driver=2;driver>=(warpOnly?2:1);--driver){
  constexpr int samples=29;
  double cpu[samples]{},dx[samples]{},worst=0;
  int frames=0,maxDiff=0,edges=0;bool available=true;
  for(int i=-2;i<samples;++i){
   Q t=Q(5000+80*i);
   m.gift.motion.age=float(limit(i*150,0,1480));
   m.gift.motion.contact=i>=12?5000+12*80:0;
   m.lookX=-.5f;m.lookY=.25f;
   m.driver=0;L a=clockQ();m.offer(f,ref,t,{},true,mask);L b=clockQ();
   m.driver=driver;m.offer(f,out,t,{},true,mask2);L end=clockQ();
   if(!m.renderedD3D){
    if(driver==2||frames){std::printf("D3D failed on %d / frame %d\n",driver,i);return 4;}
    std::printf("SKIP %d px hardware adapter unavailable or creation failed\n",height);available=false;break;
   }
   if(i==-1){
    unsigned vendor=0,id=0;bool software=false;
    if(!star_gpu::adapter(vendor,id,software))return 9;
    std::printf("D3D adapter request=%s vendor=%04x device=%04x software=%d\n",
      driver==2?"WARP":"default",vendor,id,int(software));
   }
   if(i<0)continue;
   ++frames;cpu[i]=(b-a)*1000./freq;dx[i]=(end-b)*1000./freq;
   int active=0,changed=0;Q err=0;
   for(int j=0;j<n;++j){
    if(!(ref[j]|out[j]))continue;
    ++active;
    int alpha=int(out[j]>>24);
    if(j<f.pitch||j>=n-f.pitch||j%f.pitch==0||j%f.pitch==f.pitch-1)return 5;
    if((mask[j]>40)!=(mask2[j]>40))++changed;
    for(int k=0;k<4;k++){
     int u=int(ref[j]>>(8*k)&255),v=int(out[j]>>(8*k)&255);
     if(v>alpha)return 6;
     int delta=u>v?u-v:v-u;err+=delta;if(delta>maxDiff)maxDiff=delta;
    }
   }
   if(active<n/12)return 7;
   worst=big(worst,err/(4.*active));edges=big(edges,changed);
   if(err>Q(active)*4*2||changed>active/200+2){
    std::printf("Mismatch frame %d: %.3f, hit pixels %d / %d\n",i,worst,changed,active);return 8;
   }
  }
  if(available)std::printf("PASS D3D11 %s %d px %d frames, CPU %.3f ms D3D+readback %.3f ms, max active MAE %.4f, peak channel %d, max hit delta %d\n",
     driver==2?"WARP":"default",height,frames,median(cpu,samples),median(dx,samples),worst,maxDiff,edges);
  star_gpu::clear();
 }
 m.stop();release(ref);release(out);release(mask);release(mask2);return 0;
}
int main(int argc,char** argv){
 bool warpOnly=argc==2&&std::strcmp(argv[1],"--warp-only")==0;
 if(argc>1&&!warpOnly)return 10;
 instance=GetModuleHandleW(nullptr);CoInitializeEx(nullptr,2);
 GdiInit g{1};if(GdiplusStartup(&gdipToken,&g,nullptr))return 1;
 int r=checkRaster(386,warpOnly);if(!r)r=checkRaster(960,warpOnly);
 GdiplusShutdown(gdipToken);CoUninitialize();
 return r;
}
