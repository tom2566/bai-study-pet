#pragma once
// One decoder, one in-flight result, at most three prepared textures. Only the
// UI thread changes the cache. The worker owns its input and output until the
// thread handle is signalled. It never touches the window, frame or controls.
struct ReadyArt {
 int id,w,h;
 U* image;
 bool matches(int key,int width,int height)const{return id==key&&w==width&&h==height;}
};
struct PreviewCache {
 ReadyArt slots[3],job;
 H thread;bool obsolete;
 int victim;
 static U run(H data){
  ReadyArt* a=(ReadyArt*)data;
  int com=CoInitializeEx(nullptr,0);
  a->image=raster(a->id,a->w,a->h);
  if(com>=0)CoUninitialize();
  return 0;
 }
 void accept(){
  if(job.image&&!obsolete){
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
  victim=0;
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
 if(hidden||cfg.eco||dir.pref.reduce||pressed)return;
 int base=resourceBase(cfg.outfit);
 int peek=cfg.outfit==Moon?120:cfg.outfit==Homewear?128:129;
 if(!reelStart){
  if(current==Idle&&(stage==WindowSeat||stage==Seated)){
   bool close=stage==WindowSeat;
   if(!close&&(!snowCells||sleeveId!=SnowPose::resource(cfg.outfit))&&
      prepared.request(SnowPose::resource(cfg.outfit),SnowPose::width(frame.h),SnowPose::layers*SnowPose::height(frame.h)))return;
   if(!prepared.request(close?122:base+Happy,frame.w,frame.h))
    prepared.request(close?123:base+Angry,frame.w,frame.h);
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
