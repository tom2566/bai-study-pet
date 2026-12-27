#pragma once
// One decoder, one in-flight result, at most three prepared textures. Only the
// UI thread changes the cache. The worker owns its input and output until the
// thread handle is signalled. It never touches the window, frame or controls.
// This derived plate is independent of viewport size. Its builder is
// identical to the original synchronous greeting path.
inline U* buildWavePlate(){
 U* original=decodeArt(resourceBase(Moon)+Happy,1055,1491);
 U* palm=decodeArt(GreetingPose::handResource,180,298);
 U* plate=nullptr;
 if(original&&palm){
  plate=(U*)alloc(4ULL*(LifeArt::n+LifeArt::fn));
  if(plate)LifeArt::extract(plate,original,palm,180,298);
 }
 release(original);release(palm);return plate;
}
extern U* waveArt;
struct ReadyArt {
 int id,w,h;
 U* image;
 bool matches(int key,int width,int height)const{return id==key&&w==width&&h==height;}
};
struct PreviewCache {
 static constexpr int waveKey=-1;
 ReadyArt slots[3],job;
 U* wavePlate;Q waveRetryAt;int waveAttempts;
 H thread;bool obsolete;
 int victim;
 static U run(H data){
  ReadyArt* a=(ReadyArt*)data;
  int com=CoInitializeEx(nullptr,0);
  a->image=a->id==waveKey?buildWavePlate():raster(a->id,a->w,a->h);
  if(com>=0)CoUninitialize();
  return 0;
 }
 void accept(){
  if(job.id==waveKey){
   if(job.image&&!obsolete&&!waveArt){release(wavePlate);wavePlate=job.image;}
   else {if(!job.image&&!obsolete)waveRetryAt=now+10000;release(job.image);}
  }else if(job.image&&!obsolete){
   int use=victim;
   for(int i=0;i<3;++i)if(!slots[i].image){use=i;break;}
   release(slots[use].image);slots[use]=job;
   victim=(use+1)%3;
  }else release(job.image);
  job={};obsolete=false;
 }
 void collect(bool closing=false){
  if(!thread||WaitForSingleObject(thread,closing?0xffffffffu:0u)!=0)return;
  CloseHandle(thread);thread=nullptr;accept();
 }
 void clear(bool closing=false){
  if(thread){obsolete=true;collect(closing);}
  for(auto& a:slots){release(a.image);a={};}
  release(wavePlate);wavePlate=nullptr;waveRetryAt=0;waveAttempts=0;
  victim=0;
 }
 // Discard only the derived plate; never wait on UI. Worker owns its job
 // until the existing signalled-handle collection path.
 void dropWave(){
  if(thread&&job.id==waveKey){obsolete=true;collect();}
  release(wavePlate);wavePlate=nullptr;waveRetryAt=0;waveAttempts=0;
 }
 // Consume a completed job; if still running, the UI uses old synchronous
 // fallback and the background result is marked obsolete (no use after free).
 U* takeWave(){
  collect();
  if(thread&&job.id==waveKey)obsolete=true;
  U* p=wavePlate;wavePlate=nullptr;return p;
 }
 bool requestWave(){
  if(waveArt||wavePlate||waveAttempts>=2||now<waveRetryAt)return false;
  if(thread)return true;
  ++waveAttempts;job={waveKey,0,0,nullptr};
#ifdef BAI_CAPTURE
  job.image=buildWavePlate();accept();
#else
  thread=CreateThread(nullptr,0,run,&job,0,nullptr);
  if(!thread){job={};waveRetryAt=now+10000;}
#endif
  return true;
 }
 U* take(int id,int w,int h){
  for(auto& a:slots)if(a.matches(id,w,h)){
   U* p=a.image;a={};return p;
  }
  return nullptr;
 }
 // Return true if the decoder is occupied, false if we can consider another id.
 bool request(int id,int w,int h){
  if(thread)return true;
  if(!id)return false;
  if(w==frame.w&&h==frame.h)for(auto& a:textures)if(a.id==id&&a.pixel)return false;
  for(auto& a:slots)if(a.matches(id,w,h))return false;
  job={id,w,h,nullptr};
#ifdef BAI_CAPTURE
  // The test adapter's resource map is single threaded. Test identical
  // cache ownership and eviction with a deterministic completion here.
  job.image=raster(id,w,h);accept();
#else
  thread=CreateThread(nullptr,0,run,&job,0,nullptr);
  if(!thread)job={};
#endif
  return true;
 }
} prepared;

// Compute footprints without allocating a DIB or changing the current pose.
extern U* snowCells;
extern int sleeveId;
void preloadNext(){
 if(hidden||cfg.eco||dir.pref.reduce||cfg.outfit!=Moon||cfg.quiet||stage!=Seated)prepared.dropWave();
 if(hidden||cfg.eco||dir.pref.reduce||pressed)return;
 // Consume the otherwise-visible anticipation while decoding the next
 // source atlas. The same viewport dimensions are used by makeFrame.
 if(dir.route.directed&&dir.route.running(now)){
  Frame future;
  if(dir.route.age(now)<FlightSpace::takeoff){
   future.fit(Airborne,nominalHeight,displayArea.r-displayArea.l,true);
   prepared.request(130,future.w*2,future.w*2);
  }else if(stage==Airborne){
   future.setup(nominalHeight);
   if(!prepared.request(resourceBase(cfg.outfit)+Idle,future.w,future.h))
    prepared.request(113,future.w,future.h);
  }
  return;
 }
 int base=resourceBase(cfg.outfit);
 int peek=cfg.outfit==Moon?120:cfg.outfit==Homewear?128:129;
 if(!reelStart){
  if(current==Idle&&(stage==WindowSeat||stage==Seated)){
   bool close=stage==WindowSeat;
   if(!close&&(!snowCells||sleeveId!=SnowPose::resource(cfg.outfit))&&
      prepared.request(SnowPose::resource(cfg.outfit),SnowPose::width(frame.h),SnowPose::layers*SnowPose::height(frame.h)))return;
   if(prepared.request(close?122:base+Happy,frame.w,frame.h))return;
   if(prepared.request(close?123:base+Angry,frame.w,frame.h))return;
   // Lowest priority: only when all legacy idle preloads are ready, after
   // a dwell, not while the user is interacting, on tour or in quiet mode.
   if(!close&&cfg.outfit==Moon&&!cfg.quiet&&!focus.phase&&!dir.route.active&&
      !fx.greeting(now)&&!fx.snowing(now)&&!fx.stretching(now)&&!fx.living(now)&&!fx.stepping(now)&&!fx.offering&&
      !fx.press.active(now)&&now>=fx.trackingUntil&&now>=poseStart+900&&now>=dir.lastMotion+700)
    prepared.requestWave();
  }
  return;
 }
 int a=0,b=0,c=0;
 Stage next=Seated;
 switch(reelScene){
  case 0:next=WindowSeat;a=peek;b=121;break;
  case 1:next=WindowSeat;a=122;break;
  case 2:next=WindowSeat;a=123;break;
  case 3:next=Airborne;a=130;break;
  case 4:next=Daybed;a=125;b=126;c=127;break;
  case 5:a=base+Coffee;b=113;break;
  case 6:next=Daybed;a=124;break;
  case 7:
   next=dir.mode(now,cfg.height,cfg.outfit,Idle);
   a=next==WindowSeat?peek:base;b=next==WindowSeat?121:113;break;
  default:return;
 }
 static Frame future;
 future.fit(next,nominalHeight,displayArea.r-displayArea.l);
 int factor=next==Airborne?2:1,w=factor*future.w,h=factor*future.h;
 if(!prepared.request(a,w,h)&&!prepared.request(b,w,h))prepared.request(c,w,h);
}
