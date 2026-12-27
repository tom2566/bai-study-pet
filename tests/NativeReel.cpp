// Separate MSVC test entry point. Production build.cmd compiles src/bai.cpp
// directly and therefore contains neither this recorder nor its output path.
#include "../src/win.h"
#define BAI_NATIVE_REEL 1
extern "C" int QueryPerformanceFrequency(L*);
extern "C" int QueryPerformanceCounter(L*);
// Separate high-resolution presentation timeline. The image sampler below
// intentionally skips frames, so its frame count cannot be used as an FPS.
static void stamp(bool end){
 static L base,freq;static U elapsed[8192],n;
 L q=0;if(!QueryPerformanceCounter(&q))return;
 if(!n){base=q;if(!QueryPerformanceFrequency(&freq)||freq<=0)return;}
 if(n<8192)elapsed[n++]=U((q-base)*1000000/freq);
 if(!end)return;
 H h=CreateFileW(L"windows-present.bin",0x40000000,0,nullptr,1,0x80,nullptr);
 if(h&&h!=INVALID){U done=0;WriteFile(h,elapsed,n*4,&done,nullptr);CloseHandle(h);}
}
// Successful submissions only. Each bit covers one quarter of the
// book timeline. Keep it separate from the five legacy reel cues.
static void recordPickup(int direction,int phase,int duration){
 static U phases=0;
 if(!direction)return;
 int step=phase*4/duration;
 if(step>3)step=3;
 U bit=1u<<(step+(direction<0?4:0));
 if(phases&bit)return;
 phases|=bit;
 H h=CreateFileW(L"windows-book.bin",0x40000000,0,nullptr,2,0x80,nullptr);
 if(h&&h!=INVALID){U done=0;WriteFile(h,&phases,sizeof(phases),&done,nullptr);CloseHandle(h);}
}
// One-shot native test rendezvous. Export the first actually visible
// Moon palm after 1.45s so the PowerShell script can hit the right geometry
// without guessing DPI/position. A separate marker confirms the application's
// own accepted contact, not just that the test posted input.
static bool writeWaveMarker(S path,int age,int x,int y,int radius){
 int values[4]={age,x,y,radius};
 H h=CreateFileW(path,0x40000000,0,nullptr,2,0x80,nullptr);
 if(!h||h==INVALID)return false;
 U done=0;bool ok=WriteFile(h,values,sizeof(values),&done,nullptr)&&done==sizeof(values);
 CloseHandle(h);return ok;
}
static void recordWaveInput(int age,int x,int y,int radius,int contactAge){
 static bool ready=false,contact=false;
 if(!ready&&age>=1450&&radius>0)
  ready=writeWaveMarker(L"windows-wave-input.bin",age,x,y,radius);
 if(ready&&!contact&&contactAge>=0&&radius>0)
  contact=writeWaveMarker(L"windows-wave-contact.bin",contactAge,x,y,radius);
}
// New manual actions use real accepted frame timestamps. Keep the original
// P18 cue ABI: the test-only markers are separate and finalize on return.
static Q nativeStart;
struct NativeMotionMarker {U values[3]{};bool written=false;};
static void recordMotion(NativeMotionMarker& marker,S path,int age,int duration){
 if(!nativeStart||marker.written)return;
 U ms=U(GetTickCount64()-nativeStart);
 if(age>=0&&age<duration){
  int phase=age*4/duration;
  if(!marker.values[0])marker.values[1]=ms;
  marker.values[0]|=1u<<phase;marker.values[2]=ms;return;
 }
 if(!marker.values[0])return;
 H h=CreateFileW(path,0x40000000,0,nullptr,2,0x80,nullptr);
 if(!h||h==INVALID)return;
 U done=0;marker.written=WriteFile(h,marker.values,sizeof(marker.values),&done,nullptr)&&done==sizeof(marker.values);
 CloseHandle(h);
}
static void recordStep(int age,int duration){static NativeMotionMarker step;recordMotion(step,L"windows-step.bin",age,duration);}
static void recordFlight(int age,int duration){static NativeMotionMarker flight;recordMotion(flight,L"windows-flight.bin",age,duration);}
static void recordAuthoredPlan(int ok,int directed,int aw,int ah,int x,int y,int h,int x0,int y0,int x1,int y1){
 int vals[]={ok,directed,aw,ah,x,y,h,x0,y0,x1,y1};
 H f=CreateFileW(L"windows-authored-plan.bin",0x40000000,0,nullptr,2,0x80,nullptr);
 if(f&&f!=INVALID){U done=0;WriteFile(f,vals,sizeof(vals),&done,nullptr);CloseHandle(f);}
}
static void recordAuthoredReach(int age,int duration){static NativeMotionMarker reach;recordMotion(reach,L"windows-authored-reach.bin",age,duration);}
static void recordAuthoredFlight(int age,int duration){static NativeMotionMarker body;recordMotion(body,L"windows-authored-flight.bin",age,duration);}
// Separate actual layered-window marker for the optional artwork stage.
// Records the current letter hit center and accepted invitation/direction,
// not a script's intention. Original native cue ABI stays intact.
static void recordAtelier(int phase,int frame,int direction,bool paused,int state,int x,int y,int invites){
 static int oldPhase=-1,oldDirection=99,oldInvites=-1,oldPaused=-1;static U mask{};
 if(phase<0)return;
 int bit=phase/2000;if(bit<0)bit=0;if(bit>7)bit=7;mask|=1u<<bit;
 if(oldDirection==direction&&oldInvites==invites&&oldPaused==int(paused)&&oldPhase/1000==phase/1000)return;
 oldPhase=phase;oldDirection=direction;oldInvites=invites;oldPaused=paused;
 int vals[]={phase,frame,direction,int(paused),state,x,y,invites,int(mask)};
 H f=CreateFileW(L"windows-atelier.bin",0x40000000,0,nullptr,2,0x80,nullptr);
 if(f&&f!=INVALID){U done=0;WriteFile(f,vals,sizeof(vals),&done,nullptr);CloseHandle(f);}
}
void recordPresented(Q start,int outfit,bool holding,bool raised,bool waving,int bookDir,int stretchQuarter,int lifeQuarter,Pt pos,Pt size,const U* pixels,B opacity){
 static H file;static Q last;static U times[7];U* cues=times+2;
 if(!nativeStart){
  if(bookDir<=0)return;
  nativeStart=GetTickCount64(); // Seated reading precedes the built-in reel.
  file=CreateFileW(L"windows-reel.raw",0x40000000,0,nullptr,1,0x80,nullptr);
 }
 if(file==INVALID||!file)return;
 Q time=GetTickCount64();
 bool take=!last||time-last>=30;
 // Save actual event positions for captions. Values originate in the UI
 // thread after a successful layered-window submission, never the script.
 U ms=U(time-nativeStart);
 // Standalone marker; keep the seven established cue positions intact
 // for older replay decoders. Count only successfully presented phases.
 static U stretch[2]{};
 if(stretchQuarter>=0&&stretchQuarter<4){
  U bit=1u<<stretchQuarter;
  if(!(stretch[0]&bit)){
   if(!stretch[0])stretch[1]=ms;
   stretch[0]|=bit;
   H marker=CreateFileW(L"windows-stretch.bin",0x40000000,0,nullptr,2,0x80,nullptr);
   if(marker&&marker!=INVALID){U done=0;WriteFile(marker,stretch,sizeof(stretch),&done,nullptr);CloseHandle(marker);}
  }
 }
 // Four successful render phases of the experimental life interaction.
 static U life[2]{};
 if(lifeQuarter>=0&&lifeQuarter<4){
  U bit=1u<<lifeQuarter;
  if(!(life[0]&bit)){
   if(!life[0])life[1]=ms;
   life[0]|=bit;
   H marker=CreateFileW(L"windows-life.bin",0x40000000,0,nullptr,2,0x80,nullptr);
   if(marker&&marker!=INVALID){U done=0;WriteFile(marker,life,sizeof(life),&done,nullptr);CloseHandle(marker);}
  }
 }
 // P18 Moon greeting: use real successful presentations. The isolated
 // native script waits for completion instead of interrupting it at P17's
 // short duration. No changes to the production recorder call or prior cues.
 static U wave[3]{};
 static bool waveWritten=false;
 if(!waveWritten&&waving&&outfit==0&&times[1]){
  if(!wave[0])wave[1]=ms;
  wave[2]=ms;
  U phase=(ms-wave[1])*4/4100;
  if(phase>3)phase=3;
  wave[0]|=1u<<phase;
 }
 if(!waveWritten&&wave[0]&&!waving){
  waveWritten=true;
  H marker=CreateFileW(L"windows-wave.bin",0x40000000,0,nullptr,2,0x80,nullptr);
  if(marker&&marker!=INVALID){U done=0;WriteFile(marker,wave,sizeof(wave),&done,nullptr);CloseHandle(marker);}
 }
 if(bookDir<0&&!times[0])times[0]=ms;
 if(holding&&outfit==2&&!times[1])times[1]=ms;
 if(times[1]&&!holding&&outfit==2&&raised&&!cues[0])cues[0]=ms;
 if(times[1]&&outfit==1&&!cues[1])cues[1]=ms;
 if(times[1]&&outfit==1&&raised&&!cues[2])cues[2]=ms;
 if(times[1]&&waving&&!cues[3])cues[3]=ms;
 if(start&&!cues[4])cues[4]=ms;
 bool end=take&&cues[4]&&ms>=cues[4]+24100;
 if(end){
  H h=CreateFileW(L"windows-cues.bin",0x40000000,0,nullptr,1,0x80,nullptr);
  if(h&&h!=INVALID){U done=0;WriteFile(h,times,sizeof(times),&done,nullptr);CloseHandle(h);}
 }
 stamp(end);
 if(!take)return;
 last=time;
 int head[6]={int(time-nativeStart),pos.x,pos.y,size.x,size.y,opacity};
 U length=U(size.x*size.y*4),done=0;
 if(!WriteFile(file,head,sizeof(head),&done,nullptr)||done!=sizeof(head)||
    !WriteFile(file,pixels,length,&done,nullptr)||done!=length||end){
  CloseHandle(file);file=nullptr;
 }
}
#include "../src/bai.cpp"
