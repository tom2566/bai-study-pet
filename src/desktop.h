#pragma once
constexpr S CLASS_PET=L"Bai.Pet.4",CLASS_TIP=L"Bai.Talk.4",CLASS_PANEL=L"Bai.Room.4";
#include "version.h"
constexpr S TITLE=BAI_PRODUCT_NAME L" " BAI_VERSION_DISPLAY;
constexpr U CALLBACK_TRAY=0x8001, RESTORE_PET=0x8002;
constexpr U STYLE_POP=0x80000000,EX_TOOL=0x80,EX_NOACT=0x08000000,EX_LAYER=0x80000;
constexpr U ink=RGBX(49,43,73),muted=RGBX(99,93,123),plum=RGBX(106,78,168);
constexpr U lilac=RGBX(239,233,252),mist=RGBX(249,248,253),white=0xffffff;
constexpr U edge=RGBX(224,218,240),mint=RGBX(37,124,115);
H instance,pet,tip,panel,icon,baseFont,boldFont,titleFont,timerFont,whiteBrush,softBrush;
Config cfg;Focus focus;Reminders alerts;
Journal book;ProfileV2 profile;ResponseMotion fx;Pending pending;
bool passThrough,badProfile;
H badgeWindow,badgeFont;
int grabX,grabY;Q lastCheckpoint,noticeUntil;
void badge(bool reposition=false);
Frame frame;Time wall;
Direction dir;
Q reelStart;
int reelScene=-1;
int reelView(){return reelStart&&reelScene>=1&&reelScene<=3?int(CloseUp):reelStart?int(Smart):dir.pref.view;}
Stage stage=Seated;
bool authoredFlight;
#include "perch.h"
Perch perch;
PerchFlight perchFlight;
H perchMenuTarget;
Pt displayAt{};
Rect displayArea{};
int chairW,chairH,nominalHeight;
Q formStart,fadeStart;U* fadePixels;bool rendered;
int presentedId;
bool appearanceIO(bool writing);
Q gdipToken,now,expressionUntil,bubbleUntil,nextBlink,blinkStart,poseStart,flickStart,nextEvent,lastVisit,lastXP;
U taskbarRestart,seed,quietMs;int dpi=96;
W homePath[1024],cfgPath[1100],tmpPath[1100],line[132];
bool hidden,asleep,dragging,pressed,autoSleep,needWrite,writeError,storageReady,firstTime,drawError;
int activePage=-1,clickCounts[5],repeats,conversation;
Pose current,expression;
Spot lastSpot,downSpot;
Pt dragPoint,dragOrigin;
Q priorClick,priorWater;

void moveBubble();
void updatePanel();
void syncPanel();
void room(int page);
void respondOnline();
void act(int cmd);
void setTimers();
void speak(S text,Pose pose=Idle,int ms=5800);
int scaled(int value){return (value*dpi+48)/96;}
U randomU(){seed=seed*1664525u+1013904223u;return seed>>8;}
int today(){return wall.year*10000+wall.month*100+wall.day;}
int clockMins(){return wall.hour*60+wall.minute;}
void* alloc(Q n){return HeapAlloc(GetProcessHeap(),8,n);}
void release(void* ptr){if(ptr)HeapFree(GetProcessHeap(),0,ptr);}
#include "starbook.h"
#include "keepsakes.h"
#include "migrate.h"
bool loadSettings(){
 defaults(cfg);book.init();
 U n=GetEnvironmentVariableW(L"LOCALAPPDATA",homePath,count(homePath));
 if(!n||n>960)return false;
 W localRoot[1024];set(localRoot,homePath);
 add(homePath,L"\\BaiDesktop4");
 if(!CreateDirectoryW(homePath,nullptr)&&GetLastError()!=183)return false;
 set(cfgPath,homePath);add(cfgPath,L"\\profile.dat");
 set(tmpPath,homePath);add(tmpPath,L"\\profile.tmp");storageReady=true;
 H f=CreateFileW(cfgPath,0x80000000,1,nullptr,3,0,nullptr);
#ifdef _WIN32
 if(f==INVALID&&GetLastError()==2){
  if(!importLegacy(localRoot,homePath)){badProfile=true;storageReady=false;return false;}
  f=CreateFileW(cfgPath,0x80000000,1,nullptr,3,0,nullptr);
 }
#endif
 if(f==INVALID){if(GetLastError()!=2)storageReady=false;return false;}
 U read=0;L size=0;
 bool ok=GetFileSizeEx(f,&size)&&(size==sizeof(Config)||size==sizeof(ProfileV2));
 if(ok)ok=ReadFile(f,&profile,U(size),&read,nullptr)&&read==U(size);
 CloseHandle(f);
 if(!ok||!decode(profile,read,cfg,book,focus)){
  defaults(cfg);book.init();focus.stop();
  storageReady=false;badProfile=true;return false;
 }
 Url url{};
 if(!parseUrl(cfg.url,url)||!cfg.model[0])cfg.online=false;
 return true;
}
// The new settings live in a separate, atomic 16-byte file. profile.dat
// stays byte-compatible with v2 for users switching between installations.
bool appearanceIO(bool writing){
 if(!writing)dir.pref.reset();
 if(!storageReady)return false;
 static W store[1100],temp[1100];
 set(store,homePath);add(store,L"\\appearance.dat");
 if(!writing){
  H f=CreateFileW(store,0x80000000,1,nullptr,3,0,nullptr);
  if(f==INVALID)return false;
  Preferences p{};U r=0;L n=0;
  bool ok=GetFileSizeEx(f,&n)&&n==sizeof(p)&&ReadFile(f,&p,sizeof(p),&r,nullptr)&&r==sizeof(p)&&p.valid();
  CloseHandle(f);if(ok)dir.pref=p;return ok;
 }
 set(temp,homePath);add(temp,L"\\appearance.tmp");
 H f=CreateFileW(temp,0x40000000,0,nullptr,2,0x80,nullptr);
 if(f==INVALID)return false;
 U n=0;bool ok=WriteFile(f,&dir.pref,sizeof(dir.pref),&n,nullptr)&&n==sizeof(dir.pref);
 CloseHandle(f);if(!ok||!MoveFileExW(temp,store,9)){DeleteFileW(temp);return false;}
 return true;
}
// Independent startup preference. Opening the pet never writes
// this file or changes the layout of the existing profile.
bool giftDefault=false;
bool giftPreference(bool writing,bool desired=false){
 if(!storageReady)return false;
 static W store[1100],temp[1100];
 set(store,homePath);add(store,L"\\starlight.dat");
 U value[2]={0x31474942u,desired?1u:0u},n=0;
 if(!writing){
  giftDefault=true;
  H f=CreateFileW(store,0x80000000,1,nullptr,3,0,nullptr);
  if(f==INVALID)return GetLastError()==2;
  L size=0;
  bool ok=GetFileSizeEx(f,&size)&&size==sizeof(value)&&ReadFile(f,value,sizeof(value),&n,nullptr)
   &&n==sizeof(value)&&value[0]==0x31474942u&&value[1]<=1;
  CloseHandle(f);giftDefault=ok&&value[1];return ok;
 }
 set(temp,homePath);add(temp,L"\\starlight.tmp");
 H f=CreateFileW(temp,0x40000000,0,nullptr,2,0x80,nullptr);
 if(f==INVALID)return false;
 bool ok=WriteFile(f,value,sizeof(value),&n,nullptr)&&n==sizeof(value);
 CloseHandle(f);
 if(!ok||!MoveFileExW(temp,store,9)){DeleteFileW(temp);return false;}
 giftDefault=desired;return true;
}
bool persist(){
 if(!storageReady)return false;
 H f=CreateFileW(tmpPath,0x40000000,0,nullptr,2,0x80,nullptr);
 if(f==INVALID)return false;
 encode(profile,cfg,book,focus,GetTickCount64());
 U written=0;int ok=WriteFile(f,&profile,sizeof(profile),&written,nullptr);CloseHandle(f);
 if(!ok||written!=sizeof(profile)||!MoveFileExW(tmpPath,cfgPath,9)){DeleteFileW(tmpPath);return false;}
 return true;
}
void saveNow(){writeError=!persist();lastCheckpoint=now;needWrite=false;}
bool startup(int action=-1){
 H key=nullptr;
 H user=(H)(L)-2147483647;
 constexpr S runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
 if(action<0){
  if(RegOpenKeyExW(user,runKey,0,1,&key))return false;
 }else if(RegCreateKeyExW(user,runKey,0,nullptr,0,3,nullptr,&key,nullptr))return false;
 constexpr S name=L"BaiDesktop4";
 static W command[1100],path[1024],actual[1100];
 U size=sizeof(actual),type=0;
 bool ok=false;
 U n=GetModuleFileNameW(nullptr,path,count(path));
 if(n&&n<count(path)){
  set(command,L"\"");add(command,path);add(command,L"\"");
  if(action<0){
   int r=RegQueryValueExW(key,name,nullptr,&type,(B*)actual,&size);
   actual[count(actual)-1]=0;ok=!r&&type==1&&same(actual,command);
  }else if(action)ok=!RegSetValueExW(key,name,0,1,(B*)command,2*(len(command)+1));
  else{int r=RegDeleteValueW(key,name);ok=!r||r==2;}
 }
 RegCloseKey(key);return ok;
}
Rect workAt(int x,int y){
 Monitor m{sizeof(Monitor)};
 if(!GetMonitorInfoW(MonitorFromPoint({x,y},2),&m))return {0,0,1280,720};
 return m.work;
}
int homeWidth(){return chairW?chairW:frame.pitch;}
int homeHeight(){return chairH?chairH:frame.totalH();}
Rect work(){return workAt(cfg.x+homeWidth()/2,cfg.y+homeHeight()/2);}
void clampPet(){
 Rect r=work();cfg.x=clampAxis(cfg.x,r.l,r.r,homeWidth());cfg.y=clampAxis(cfg.y,r.t,r.b,homeHeight());
}
bool moonWide;
Pt chairToWindow(Rect r){
 if(stage==Seated&&!moonWide)return {cfg.x,cfg.y};
 return rebase({cfg.x,cfg.y},r,homeWidth(),homeHeight(),frame.pitch,frame.totalH());
}
// Consult only the chosen foreground/attached window's rectangle.
bool perchRect(H hwnd,Rect& r){
 return hwnd&&hwnd!=pet&&hwnd!=panel&&hwnd!=tip&&hwnd!=badgeWindow&&
        IsWindow(hwnd)&&IsWindowVisible(hwnd)&&!IsIconic(hwnd)&&GetWindowRect(hwnd,&r)&&r.r>r.l&&r.b>r.t;
}
Rect perchWork(Rect r){return workAt(r.l+(r.r-r.l)/2,r.t+2);}
bool tryPerch(H hwnd,bool magnetic){
 if(stage!=Seated||hidden||passThrough||dir.route.active||reelStart||dragging)return false;
 Rect r{};if(!perchRect(hwnd,r))return false;
 return perch.attach(hwnd,r,perchWork(r),frame,displayAt,now,magnetic);
}
// The seat frame remains at its nominal physical size even while the
// airborne DIB changes shape. Match the actual window-top hip point.
bool perchLanding(Pt& seat){
 if(!perchFlight.target||perch.target!=perchFlight.target)return false;
 Rect r{};if(!perchRect(perchFlight.target,r))return false;
 Rect area=perchWork(r);
 Rect home=dir.route.area;
 if(area.l!=home.l||area.t!=home.t||area.r!=home.r||area.b!=home.b)return false;
 Frame seated;seated.fit(Seated,nominalHeight,area.r-area.l);
 int x=r.l+int(L(r.r-r.l)*perch.across/65536);
 return Perch::position(r,area,seated,x,seat);
}
void releasePerchFlight(){
 perchFlight.released=true;perch.clear();
}
void updatePerchFlight(){
 if(!perchFlight.active||perchFlight.released||!dir.route.running(now))return;
 if(perchFlight.checked&&now-perchFlight.checked<75)return;
 perchFlight.checked=now;
 Pt chair{};if(!perchLanding(chair)){releasePerchFlight();return;}
 if(dir.route.directed&&dir.route.age(now)<FlightSpace::redirectUntil){
  if(chair.x!=perchFlight.planned.x||chair.y!=perchFlight.planned.y){
   if(dir.route.space.retarget(dir.route.age(now),chair))perchFlight.planned=chair;
  }
 }
}
// Commit the planned landing only on normal route completion. An invalid
// or late-moved window releases the attachment without snapping the pet
// to another screen. A nearby edge may absorb a tiny post-contact glide.
void completePerchFlight(bool completed){
 if(!perchFlight.active)return;
 Pt at=completed?perchFlight.planned:Pt{cfg.x,cfg.y};
 Pt live{};bool valid=!perchFlight.released&&perchLanding(live);
 int tolerance=completed?big(4,nominalHeight/50):0;
 if(valid&&Perch::absI(at.x-live.x)<=tolerance&&Perch::absI(at.y-live.y)<=tolerance){
  perch.from=at;perch.begin=now;
 }else perch.clear();
 if(completed){cfg.x=at.x;cfg.y=at.y;needWrite=true;}
 perchFlight.clear();
}
void followPerch(){
 if(!perch.target)return;
 if(hidden||passThrough||reelStart||dragging){perch.clear();return;}
 if(dir.route.running(now))return; // hold the flight anchor until it returns
 if(stage!=Seated){perch.clear();return;}
 Rect r{};Pt p{};
 if(!perchRect(perch.target,r)||!perch.follow(r,perchWork(r),frame,now,p)){
  perch.clear();return; // target closed, minimized, inaccessible or outside work area
 }
 if(p.x!=displayAt.x||p.y!=displayAt.y){
  displayAt=p;cfg.x=p.x;cfg.y=p.y;displayArea=perchWork(r);
  if(now<bubbleUntil)moveBubble();badge(true);
 }
}
void resetPet(){
 perch.clear();
 Rect r=workAt(1,1);
 cfg.x=r.r-homeWidth()-scaled(22);cfg.y=r.b-homeHeight()-scaled(4);clampPet();
}
H font(int height,int weight,S family=L"Microsoft YaHei UI"){
 return CreateFontW(-scaled(height),0,0,0,weight,0,0,0,1,0,0,5,0,family);
}
void fill(H dc,Rect r,U color){H b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);}
void pill(H dc,Rect r,U color,U border,int radius){
 H p=CreatePen(0,1,border),b=CreateSolidBrush(color);
 H oldp=SelectObject(dc,p),oldb=SelectObject(dc,b);
 RoundRect(dc,r.l,r.t,r.r,r.b,radius*2,radius*2);
 SelectObject(dc,oldp);SelectObject(dc,oldb);DeleteObject(b);DeleteObject(p);
}
void textIn(H dc,Rect r,S text,H f,U color,U mode=0x824){
 H old=SelectObject(dc,f);SetTextColor(dc,color);SetBkMode(dc,1);DrawTextW(dc,text,-1,&r,mode);SelectObject(dc,old);
}
struct Picture {
 Stream *stream;H image;
 bool open(int id){
  H r=FindResourceW(instance,ID(id),ID(10));if(!r)return false;
  const B* data=(B*)LockResource(LoadResource(instance,r));
  if(!data)return false;
  stream=SHCreateMemStream(data,SizeofResource(instance,r));
  return stream&&GdipLoadImageFromStream(stream,&image)==0;
 }
 void close(){
  if(image)GdipDisposeImage(image);
  if(stream)stream->v->release(stream);
  image=nullptr;stream=nullptr;
 }
};
// Recover a little local contrast after resizing the original artwork.
 // Work in premultiplied space. Only opaque neighbourhoods participate.
void restoreLines(U* pixels,int w,int h){
 if(w<3||h<3)return;
 U* scratch=(U*)alloc(8ULL*w);if(!scratch)return;
 U* above=scratch;U* here=scratch+w;
 for(int i=0;i<w;i++)above[i]=pixels[i];
 for(int y=1;y<h-1;++y){
  U* row=pixels+y*w;
  for(int i=0;i<w;i++)here[i]=row[i];
  for(int x=1;x<w-1;++x){
   U p=here[x],a=above[x],b=row[w+x],c=here[x-1],d=here[x+1];
   if((p&a&b&c&d)>>24!=255)continue;
   int high=4*luminance(p)-luminance(a)-luminance(b)-luminance(c)-luminance(d);
   int delta=limit(high/(h<600?10:13),-15,12);
   if(!delta)continue;
   int red=p>>16&255,green=p>>8&255,blue=p&255;
   delta=limit(delta,-small(red,small(green,blue)),255-big(red,big(green,blue)));
   row[x]=p+U(delta)*0x10101u;
  }
  U* swap=above;above=here;here=swap;
 }
 release(scratch);
}
#include "optics.h"
U* decodeAt(int id,int width,int height){
 Picture source{};U* pixels=(U*)alloc(4ULL*width*height);
 H scaledImage=nullptr,graphics=nullptr;bool ok=false;
 if(pixels&&source.open(id)&&!GdipCreateBitmapFromScan0(width,height,width*4,0xe200b,(B*)pixels,&scaledImage)
   &&!GdipGetImageGraphicsContext(scaledImage,&graphics)){
  GdipSetInterpolationMode(graphics,7);GdipSetPixelOffsetMode(graphics,4);
  ok=GdipDrawImageRectI(graphics,source.image,0,0,width,height)==0;
 }
 if(graphics)GdipDeleteGraphics(graphics);
 if(scaledImage)GdipDisposeImage(scaledImage);
 source.close();if(!ok){release(pixels);return nullptr;}
 return pixels;
}
U* decodeArt(int id,int width,int height){
 U* pixels=nullptr;
 if(id!=130&&height<=960&&width<=960){
  U* high=decodeAt(id,width*2,height*2);
  if(high){
   pixels=(U*)alloc(4ULL*width*height);
   if(pixels)reduceArt(high,pixels,width,height);
   release(high);
  }
 }
 if(!pixels)pixels=decodeAt(id,width,height);
 if(!pixels)return nullptr;
 normalizeAlpha(pixels,width*height);
 restoreLines(pixels,width,height);
 portraitGrade(pixels,width,height,id);
 irisLight(pixels,width,height,id);
 return pixels;
}
#include "authored_reach_app.h"
#include "authored_flight_app.h"
#include "artstage_app.h"
#include "moonlight.h"
// Grade only low-chroma warm yarn below the face. Preserve alpha and the
// saturated pink skin, lavender ribbon and blue-violet shadows.
inline void winterYarn(U* p,int width,int height,bool close,bool sleeve=false){
 for(int y=sleeve?0:height*(close?62:25)/100;y<height;++y)for(int x=0;x<width;++x){
  int i=y*width+x;U c=p[i];int a=c>>24,r=c>>16&255,g=c>>8&255,b=c&255;
  if(a<16||r<=b||r<g)continue;
  int k=small(limit((r-b)*15,0,256),limit((42-r+g)*13,0,256));
  if(!sleeve)k=k*limit((y*1000/height-(close?620:250))*5,0,256)/256;
  int d=small(31,(r-b)*2)*k/256;
  p[i]=(c&0xff000000u)|(big(0,r-d)<<16)|(big(0,g-d/3)<<8)|small(a,b+d/2);
 }
}
U* raster(int id,int width,int height){
 U* p=decodeArt(id,width,height);if(!p)return nullptr;
 if((id>=107&&id<=112)||id==128)winterYarn(p,width,height,id==128);
 if(id==SnowPose::resource(Homewear))winterYarn(p,width,height,false,true);
 // Reuse registered artwork at texture creation, never allocate during a blink.
 bool smile=id==105||id==111||id==118;
 bool frown=id==106||id==112||id==119;
 if(smile||frown){
  int suit=id>=118?Star:id>=111?Homewear:Moon;
  U* face=decodeArt(resourceBase(suit)+(smile?0:1),width,height);
  if(face){
   int cx=smile?510:(suit==Star?492:502),cy=smile?368:374;
   int dx=smile?0:(suit==Moon?131:suit==Star?140:136)+360-cx;
   int dy=smile?0:(suit==Moon?191:suit==Star?181:201)+206-cy;
   for(int y=height*324/1491;y<height*410/1491;++y)for(int x=width*459/1055;x<width*558/1055;++x){
    int u=x*1055/width-cx,v=y*1491/height-cy+u*3/10;
    int alpha=limit(((smile?1630:800)-u*u-2*v*v)/2,0,256);
    if(frown)alpha=small(alpha,limit((10-(y*1491/height-cy))*60,0,256));
    if(frown)alpha=small(alpha,limit((u+21)*64,0,256));
    if(alpha){
     int j=(y+dy*height/1491)*width+x+dx*width/1055;
     p[y*width+x]=mix(p[y*width+x],face[j],alpha);
    }
   }
   release(face);
  }
 }
 return p;
}
struct Cached {int id;U* pixel;Q used;};
Cached textures[4];
Q orders;
#include "preload.h"
U* pixelsFor(int id){
 Cached *slot=&textures[0];
 for(auto& e:textures){
  if(e.id==id&&e.pixel){e.used=++orders;return e.pixel;}
  if(e.used<slot->used)slot=&e;
 }
 release(slot->pixel);
 U* ready=prepared.take(id,frame.w,frame.h);
 *slot={id,ready?ready:raster(id,frame.w,frame.h),++orders};
 return slot->pixel;
}
// One atlas decode per flight, never one decode per wing beat.
U* flightImages;
#include "pickup.h"
Pickup pickup;
U* snowCells;
int sleeveId;
U* greetingSleeve;U* greetingHand;int greetingSuit=-1;
U* lifeArt;U* waveArt;
// Contours are registered to the two upper 627px atlas cells. Keep the
// original hairline in front of the wing roots. Cut once at texture load.
template<int N> int edgeAt(const Pt (&line)[N],int t){
 for(int i=1;i<N;i++)if(t<=line[i].x){
  Pt a=line[i-1],b=line[i];
  return a.y+(b.y-a.y)*(t-a.x)/(b.x-a.x);
 }
 return line[N-1].y;
}
const U* flightImage(){
 int side=frame.w,n=side*side;
 if(flightImages)return flightImages;
 U* source=prepared.take(130,side*2,side*2);
 if(!source)source=raster(130,side*2,side*2);
 if(!source)return nullptr;
 flightImages=(U*)alloc(12ULL*n);
 if(flightImages){
  const Pt farEdge[]={{0,0},{130,0},{137,139},{145,134},{158,129},{179,128},
   {190,124},{208,119},{218,114},{224,103},{229,123},{245,123},{258,130},{271,138},{277,139}};
  const Pt crown[]={{294,207},{312,210},{326,214},{333,221},{336,229},
   {346,228},{357,229},{368,232},{374,236},{378,241},{381,245},{393,233},{401,224},
   {412,217},{423,215},{434,216},{448,223},{456,227},{464,243},{469,227},{479,221},
   {490,217},{499,217},{505,220},{511,224},{518,225},{627,211}};
  const Pt root[]={{0,294},{140,294},{170,311},{195,309},{215,302},{224,317},{233,329},{242,337},{264,338}};
  for(int j=0;j<side;j++){
   int y=(j*627+313)/side,left=edgeAt(farEdge,y),inside=edgeAt(root,y);
   for(int i=0;i<side;i++){
    int x=(i*627+313)/side,k=j*side+i;
    U body=source[2*j*side+side+i],wing=source[2*j*side+i];
    if(y>=134&&y<=276&&x<=left)body=mix(0,body,limit((x-left+2)*95,0,256));
    if(x>=295)body=mix(0,body,limit((y-edgeAt(crown,x)+1)*88,0,256));
    if(x<inside||y>243||(y>193&&x>=397)||(y>207&&x>=386)||(y>227&&x>=377))wing=0;
    if(y>229&&x>353)wing=mix(0,wing,limit((602-x-y)*48,0,256));
    flightImages[k]=body;flightImages[n+k]=wing;flightImages[2*n+k]=source[(j+side)*2*side+side+i];
   }
  }
 }
 release(source);
 return flightImages;
}
H canvas,memDC,previous;
U* bits;
B* hitShape;
// Capture anatomy before any glow, orbit, trail or decorative particle.
// The mouse hit test never sees the light emitted around the character.
void captureShape(){
 if(!hitShape)return;
 int n=frame.pitch*frame.totalH();
 for(int i=0;i<n;i++)hitShape[i]=B(bits[i]>>24);
}
bool hitAt(int x,int y){
 if(!bits||x<0||y<0||x>=frame.pitch||y>=frame.totalH())return false;
 int i=y*frame.pitch+x;
 return (hitShape?hitShape[i]:bits[i]>>24)>=22;
}
void dropGreetingArt(){
 prepared.dropWave();
 release(greetingSleeve);release(greetingHand);greetingSleeve=greetingHand=nullptr;greetingSuit=-1;
 release(lifeArt);release(waveArt);lifeArt=waveArt=nullptr;
}
void dropTextures(){
 pickup.clear();
 dropGreetingArt();
 release(snowCells);snowCells=nullptr;
 release(flightImages);flightImages=nullptr;
 release(fadePixels);fadePixels=nullptr;rendered=false;fadeStart=0;presentedId=0;
 for(auto& e:textures){release(e.pixel);e={};}
}
void freeFrame(bool switching=false){
 if(!switching){moonlight.stop();prepared.clear(true);authoredReach.clear();authoredK1.clear();artStage.stop();}
 else{authoredReach.viewportClear();artStage.clearTextures();}
 dropTextures();
 release(hitShape);hitShape=nullptr;
 if(memDC&&previous)SelectObject(memDC,previous);
 if(memDC)DeleteDC(memDC);
 if(canvas)DeleteObject(canvas);
 memDC=canvas=previous=nullptr;bits=nullptr;
}
bool makeFrame(Stage type=Seated){
 freeFrame(true);
 Rect r=cfg.x==-50000?workAt(1,1):work();
 int maxHeight=small(960,(r.b-r.t-12)*12/13);
 int nominal=limit(scaled(cfg.height),130,big(130,maxHeight));
 if(nominalHeight!=nominal)prepared.clear();
 nominalHeight=nominal;frame.setup(nominal);chairW=frame.pitch;chairH=frame.totalH();
 frame.fit(type,nominal,r.r-r.l,type==Airborne&&dir.route.directed);
 moonWide=moonlight.on&&type==Seated;
 if(moonWide){
  frame.w=small(nominal*116/100,big(96,r.r-r.l-2*frame.pad));
  frame.pitch=frame.w+2*frame.pad;
  for(int x=0;x<frame.pitch;x++)frame.normX[x]=(x-frame.pad)*1000/frame.w;
 }
 if(type==Airborne&&authoredFlight&&dir.route.directed){
  frame.w=AppK1::fitW(nominal);frame.h=AppK1::fitH(nominal);frame.pad=AppK1::gutter(nominal);
  frame.pitch=frame.w+2*frame.pad;
  for(int x=0;x<frame.pitch;x++)frame.normX[x]=(x-frame.pad)*1000/frame.w;
 }
 stage=type;displayArea=r;
 displayAt=chairToWindow(r);
 DIB bi{40,frame.pitch,-frame.totalH(),1,32};H dc=GetDC(nullptr);
 memDC=CreateCompatibleDC(dc);
 canvas=CreateDIBSection(dc,&bi,0,(H*)&bits,nullptr,0);ReleaseDC(nullptr,dc);
 if(!memDC||!canvas||!bits)return false;
 hitShape=(B*)alloc(Q(frame.pitch)*frame.totalH());
 previous=SelectObject(memDC,canvas);
 return previous&&previous!=INVALID;
}
Pose visibleState(){
 if(now<expressionUntil)return expression;
 if(asleep)return Sleep;
 if(focus.phase&&!focus.paused)return focus.phase==1?Read:Coffee;
 if(autoSleep)return Sleep;
 return Idle;
}
void moveBubble(){
 if(!tip||now>=bubbleUntil||hidden||passThrough)return;
 Rect area=work();
 int bw=small(scaled(278),area.r-area.l);
 Rect measure{0,0,bw-scaled(34),scaled(90)};
 H dc=GetDC(tip);H prior=SelectObject(dc,baseFont);
 DrawTextW(dc,line,-1,&measure,0xc10|0x2000);
 SelectObject(dc,prior);ReleaseDC(tip,dc);
 int bh=scaled(48)+limit(measure.b,scaled(22),scaled(112));
 int x=displayAt.x+frame.pitch/2-bw/2,y=displayAt.y-bh+frame.pad;
 if(y<area.t){
  x=displayAt.x-bw+frame.pad;
  if(x<area.l)x=displayAt.x+frame.pitch-frame.pad;
  y=displayAt.y+frame.h/10;
 }
 x=limit(x,area.l,area.r-bw);y=limit(y,area.t,big(area.t,area.b-bh));
 SetWindowPos(tip,cfg.top?TOP:NOTOP,x,y,bw,bh,0x10);
 H shape=CreateRoundRectRgn(0,0,bw+1,bh+1,scaled(28),scaled(28));
 if(shape&&!SetWindowRgn(tip,shape,1))DeleteObject(shape);
 ShowWindow(tip,4);InvalidateRect(tip,nullptr,0);
}
bool paintPet(){
 if(hidden||!bits)return true;
 prepared.collect();
 if(moonlight.on&&(cfg.eco||cfg.quiet||dir.pref.reduce||focus.phase||passThrough))moonlight.stop();
 if(moonWide!=moonlight.on&&!makeFrame(Seated))return false;
 if(moonlight.on){
  if(!moonlight.prepare(frame.h)){moonlight.stop();return paintPet();}
  if(!pressed)displayAt=chairToWindow(displayArea);
  moonlight.draw(frame,bits,now,displayAt,displayArea,pressed,hitShape);
  if(!moonlight.gift.enabled)captureShape();
  rendered=true;presentedId=0;
  Pt origin{},size{frame.pitch,frame.totalH()};Blend blend{0,0,255,1};
  return UpdateLayeredWindow(pet,nullptr,&displayAt,&size,memDC,&origin,0,&blend,2)!=0;
 }
 if(artStage.active()){
  // Explicit experimental art mode; old poses and features are never
  // drawn underneath it. Mode or asset failure restores the legacy path.
  if(cfg.eco||cfg.quiet||dir.pref.reduce||focus.phase||passThrough){artStage.stop();return paintPet();}
  if(stage!=Seated&&!makeFrame(Seated)){artStage.stop();return false;}
  if(!dragging&&!pressed)displayAt=chairToWindow(displayArea);
  Pt pointer{};bool hover=false;
  if(!pressed&&!dragging&&GetCursorPos(&pointer)){
   int x=pointer.x-displayAt.x,y=pointer.y-displayAt.y;
   hover=artStage.near(frame,x,y,hitAt(x,y));
  }
  if(!artStage.draw(frame,bits,now,hover)){artStage.stop();return paintPet();}
  captureShape();rendered=true;presentedId=0;
  Pt origin{},size{frame.pitch,frame.totalH()};Blend blend{0,0,255,1};
  bool displayed=UpdateLayeredWindow(pet,nullptr,&displayAt,&size,memDC,&origin,0,&blend,2)!=0;
#ifdef BAI_NATIVE_REEL
  if(displayed){Pt l=artStage.letterCenter(frame);
   recordAtelier(artStage.player.phase,artStage.frameIndex(),artStage.player.direction(),artStage.player.paused,
      artStage.player.state,l.x,l.y,artStage.invites);}
  if(displayed)recordPresented(0,cfg.outfit,false,false,false,0,-1,-1,displayAt,size,bits,blend.alpha);
#endif
  return displayed;
 }
 updatePerchFlight();
 if(perchFlight.active&&!dir.route.active)completePerchFlight(false);
 bool still=dir.pref.reduce!=0;
 bool newReachPresented=false,newFlightPresented=false;
 if(dir.route.active&&!dir.route.running(now)){
  completePerchFlight(true);dir.route.finish();authoredFlight=false;authoredK1.clear();dir.lastMotion=now;fx.reset();setTimers();syncPanel();
 }
 Q previousPoseStart=poseStart;
 Pose pose=visibleState();
 if(pose!=current){
  poseStart=now;current=pose;
  dir.ready=(reelStart&&pose==Read)?now+920:0;dir.pageStart=0;
  if(pose!=Read&&pose!=Sleep)dir.lounge=false;
 }
 Stage wanted=dir.mode(now,cfg.height,cfg.outfit,pose);
 if(reelStart&&!dir.route.directed&&wanted!=Airborne)wanted=reelView()==CloseUp?WindowSeat:(pose==Sleep||pose==Read)?Daybed:Seated;
 if(wanted!=stage&&!pressed){
  fx.press.cancel();
  if(!makeFrame(wanted)){
   dir.route.finish();dir.lounge=false;dir.pref.view=Classic;
   if(!makeFrame(Seated))return false;
  }
  formStart=now;
  badge(true);
  if(now<bubbleUntil)moveBubble();
 }
 followPerch();
 // Directed transitions retain their world-space face anchor while the
 // underlying DIB changes size. The seated pelvis only moves when it
 // actually departs/returns, not during anticipation.
 const bool directed=dir.route.directed&&dir.route.running(now);
 fx.travelSeat=directed&&stage==Seated;
 fx.travelPose=fx.travelSeat?dir.route.space.seated(dir.route.age(now)):StretchPose{};
 fx.travelLegs=fx.travelSeat?dir.route.space.legs(dir.route.age(now)):StepBeat{};
 if(fx.travelSeat)displayAt=dir.route.seatOrigin(now);
 else if(!dir.route.running(now)&&stage==Seated&&!dragging&&!pressed)displayAt=chairToWindow(displayArea);
 int shut=0;
 if(!still&&(pose==Idle||pose==Read||pose==Coffee||stage==WindowSeat)){
  if(now>=nextBlink){
   blinkStart=now;nextBlink=now+2750+randomU()%4050;
   if(!cfg.eco&&randomU()%8==0)nextBlink=now+410;
  }
  shut=eyeClose(linger(now,blinkStart,600),cfg.eco!=0);
 }
 Q t=still?10000:now,age=still?1800:now-poseStart;
 int flick=!still&&now-flickStart<820?820-int(now-flickStart):0;
 Pt pointer{};
 bool watch=!dir.route.running(now)&&!still&&pose==Idle&&book.follow&&!passThrough&&!dragging&&GetCursorPos(&pointer);
 int dx=watch?pointer.x-displayAt.x-frame.pad-frame.w*46/100:0;
 int dy=watch?pointer.y-displayAt.y-frame.pad-frame.h*(stage==WindowSeat?52:20)/100:0;
 bool forehead=watch&&!pressed&&!fx.press.active(now)&&dx>-frame.w/9&&dx<frame.w/9&&dy>-frame.h/8&&dy<frame.h/16;
 fx.step(now,dx,dy,frame.h,watch,forehead);
 bool hand=watch&&stage==Seated&&!focus.phase&&!reelStart&&!cfg.quiet&&!cfg.eco&&
           !pressed&&!fx.snowAt&&dx>=-frame.w*282/1000&&dx<=-frame.w*66/1000&&
           dy>=frame.h*230/1000&&dy<=frame.h*305/1000;
 if(!hand)fx.handAt=0;
 else if(!fx.handAt)fx.handAt=now;
 bool tracking=watch&&!pressed&&!cfg.eco&&!cfg.quiet&&!focus.phase&&
               !reelStart&&(stage==Seated||stage==WindowSeat);
 if(fx.petting.sample(now,dx,dy,frame.h,tracking)){
  fx.orbit.clear();fx.winkStart=0;fx.ready=now+4000;
  temper.change(Cozy,now,160);flickStart=now;dir.lastMotion=now;
  fx.flash(frame.pad+frame.w*70/100,frame.pad+frame.h*(stage==WindowSeat?35:15)/100,now);
  if(activePage==0)updatePanel();
 }
 if(tracking&&fx.petting.age(now)<1280){
  int a=fx.petting.age(now);
  shut=big(shut,small(ease(a,175),ease(992-a,337))/4);
 }
 if(fx.orbit.sample(now,dx,dy,frame.h,tracking&&fx.petting.age(now)>=1500)){
  fx.light(now,false);fx.winkStart=now+410;fx.ready=now+3200;
  flickStart=now;dir.lastMotion=now;
 }
 if(still||cfg.eco||cfg.quiet||stage==Daybed||stage==Airborne){fx.press.cancel();fx.cometAt=0;fx.petting.begin=0;fx.burstTime=0;}
 bool canGreet=!fx.reaching(now)&&!dir.route.running(now)&&stage==Seated&&pose==Idle&&!still&&!cfg.eco&&!cfg.quiet&&!dragging&&!focus.phase&&!reelStart&&!passThrough;
 if(!canGreet||cfg.outfit!=Moon||!fx.stepping(now)||fx.greeting(now)||fx.snowing(now)||fx.stretching(now)||fx.living(now))fx.finishStep();
 if(!canGreet||!fx.stretching(now)||fx.stretchSuit!=cfg.outfit||fx.greeting(now)||fx.snowing(now))fx.finishStretch();
 if(!canGreet||cfg.outfit!=Moon||!fx.living(now)||fx.greeting(now)||fx.snowing(now)||fx.stretching(now))fx.finishLife();
 if(!canGreet||!fx.greeting(now)||fx.greetSuit!=cfg.outfit)fx.finishGreeting();
 bool near=watch&&dx>-frame.w&&dx<frame.w&&dy>-frame.h/2&&dy<frame.h*3/4;
 if(fx.returnGreeting(now,near,canGreet&&watch&&!pressed&&!fx.snowAt&&!fx.greetAt&&!fx.stretching(now)&&!fx.living(now)&&!fx.stepping(now))&&near){
  fx.waveHello(now,cfg.outfit);dir.lastMotion=now;nextEvent=now+155000;
 }
 bool canOffer=!fx.reaching(now)&&!dir.route.running(now)&&stage==Seated&&pose==Idle&&!still&&!cfg.eco&&!cfg.quiet&&!dragging&&(!focus.phase||reelStart);
 if(!canOffer||!fx.snowing(now)||fx.sleeve!=cfg.outfit)fx.dismissOffer();
 if(canOffer&&!fx.greetAt&&!reelStart&&pressed&&fx.press.held(now)&&fx.onHand()&&!fx.snowAt&&fx.press.elapsed(now)>=135)
  fx.offer(fx.press.start+135,cfg.outfit,true);
 if(stage==Airborne&&directed&&authoredFlight){
  const int a=dir.route.age(now);
  // 0..2000 choreography is scaled to the real 3.98s airborne interval.
  int motion=limit((a-FlightSpace::takeoff)*2000/(FlightSpace::touchdown-FlightSpace::takeoff),0,2000);
  bool mirror=dir.route.space.mirror!=0;
  Pt anchor=AppK1::anchor(nominalHeight,mirror),world=dir.route.worldAt(now);
  displayAt={world.x-anchor.x,world.y-anchor.y};
  if(!authoredK1.draw(frame,bits,motion,mirror)){
   // Refuse bad rig geometry, keep the original verified renderer.
   authoredFlight=false;authoredK1.clear();
   if(!makeFrame(Airborne))return false;return paintPet();
  }
  newFlightPresented=true;
  captureShape();
 }else if(stage==Airborne){
  FlightPose fp=dir.route.at(now,chairToWindow(dir.route.area),frame.pitch,frame.totalH());
  Q flapAge=now-dir.route.begin,poseAge=flapAge;
  displayAt=fp.origin;
  if(directed){
   flapAge=Q(big(0,dir.route.age(now)-FlightSpace::takeoff));
   poseAge=Q(dir.route.space.poseAge(dir.route.age(now)));
   Pt face=flightFaceAnchor(frame,fp,poseAge,flapAge),world=dir.route.worldAt(now);
   Rect a=dir.route.area;
   displayAt={clampAxis(world.x-face.x,a.l,a.r,frame.pitch),
              clampAxis(world.y-face.y,a.t,a.b,frame.totalH())};
  }
  const U* cell=flightImage();if(!cell)return false;
  paintFlight(frame,bits,cell,fp,flapAge,false,poseAge);
  captureShape();flightAmbient(frame,bits,fp,flapAge);
 }else{
  int id=stage==WindowSeat?(cfg.outfit==Moon?120:cfg.outfit==Homewear?128:129):
         stage==Daybed?(pose==Sleep?124:125):resourceBase(cfg.outfit)+int(pose);
  U* source=pixelsFor(id);if(!source)return false;
  pickup.update(now,presentedId,id,cfg.outfit,stage==Seated&&rendered&&!still&&!cfg.eco&&!dragging&&!fx.greetAt&&!fx.snowAt,previousPoseStart);
  if(pickup.dir){
   // Changing direction must not rewind the reading shoulder animation.
   if(pose==Read)poseStart=pickup.studyStart;
   age=now-pickup.studyStart;
   release(fadePixels);fadePixels=nullptr;fadeStart=0;
  }else if(rendered&&id!=presentedId&&!still&&!cfg.eco){
   int n=frame.pitch*frame.totalH();
   if(!fadePixels)fadePixels=(U*)alloc(4ULL*n);
   if(fadePixels){
    for(int i=0;i<n;++i)fadePixels[i]=bits[i];
    fadeStart=now;
   }
  }
  presentedId=id;
  if(stage==Seated){
   U* shutArt=!still&&(pose==Idle||pose==Read||pose==Coffee)?pixelsFor(113):nullptr;
   SnowPose gesture{};
   if(fx.snowAt||pickup.dir){
    int w=SnowPose::width(frame.h),h=SnowPose::height(frame.h)*SnowPose::layers;
    int key=SnowPose::resource(cfg.outfit);
    if(key!=sleeveId){release(snowCells);snowCells=nullptr;sleeveId=key;}
    if(!snowCells)snowCells=prepared.take(key,w,h);
    if(!snowCells)snowCells=raster(key,w,h);
    if(pickup.dir){
     int base=resourceBase(cfg.outfit);
     U* idle=pixelsFor(base);U* read=pixelsFor(base+1);
     if(!pickup.canvas)pickup.canvas=(U*)alloc(4ULL*frame.w*frame.h);
     if(snowCells&&idle&&read&&pickup.canvas){
      SnowPose plate{};plate.start(snowCells,frame.h,0,0);
      pickup.compose(frame,idle,read,plate);
      source=pickup.canvas;shut=0;
     }else pickup.clear();
    }else if(snowCells)gesture.start(snowCells,frame.h,fx.progress(now),now-fx.skyAt);
   }
   GreetingPose greeting{};
   if(fx.greetAt&&cfg.outfit!=Moon){
    int h=frame.h;
    if(greetingSuit!=cfg.outfit){release(greetingSleeve);greetingSleeve=nullptr;greetingSuit=cfg.outfit;}
    if(!greetingHand){
     int w=GreetingPose::handW(h),z=GreetingPose::handH(h);
     greetingHand=raster(GreetingPose::handResource,w,z);
    }
    if(!greetingSleeve){
     int w=GreetingPose::sleeveW(h),z=GreetingPose::sleeveH(h);
     U* happy=pixelsFor(resourceBase(cfg.outfit)+Happy);
     if(happy){
      greetingSleeve=(U*)alloc(4ULL*w*z);
      if(greetingSleeve)GreetingPose::extract(greetingSleeve,frame,happy,cfg.outfit,w,z);
     }
    }
    if(greetingHand&&greetingSleeve){
     greeting.start(greetingSleeve,greetingHand,h,cfg.outfit,int(now-fx.greetAt),fx.greetingImpact(now));
     Posture rig{};rig.set(t,fx,nullptr,&greeting);
     Posture::Arm arm{};arm.bind(rig,greeting);
     Pt palm=arm.screen(greeting.palm());
     fx.greetX=frame.pad+(palm.x*frame.w+1055*128)/(1055*256);
     fx.greetY=frame.pad+(palm.y*h+1491*128)/(1491*256);
     fx.greetRadius=greeting.fade>700&&greeting.raise>300?big(5,h*48/1491):0;
    }
   }
   LifeMesh lifeMesh{};
   if(cfg.outfit==Moon&&fx.greeting(now)){
    // Same canonical cuff, same face plate, same local mesh as the
    // forehead response. Keep the alternate open-palm texture cached.
    if(!waveArt){waveArt=prepared.takeWave();if(!waveArt)waveArt=buildWavePlate();}
    if(waveArt){
     lifeMesh.start(waveArt,fx.meshBeat(now));
     Posture posture{};posture.set(t,fx,nullptr,nullptr);
     Posture::Arm arm{};arm.bind(posture,lifeMesh);
     Pt palm=arm.screen(lifeMesh.palm());
     fx.greetX=frame.pad+(palm.x*frame.w+1055*128)/(1055*256);
     fx.greetY=frame.pad+(palm.y*frame.h+1491*128)/(1491*256);
     fx.greetRadius=lifeMesh.beat.raise>790&&lifeMesh.joint.reveal>=1000?big(5,frame.h*48/1491):0;
    }else fx.finishGreeting();
   }
   // Decode original source artwork once, early in the long head hold,
   // and retain only the small registered mesh/face plates. No source
   // changes, no additional external textures, no per-frame decode.
   if(cfg.outfit==Moon&&pose==Idle&&(fx.living(now)||(fx.press.held(now)&&fx.press.spot==Head&&fx.press.elapsed(now)>=220))&&!still&&!cfg.eco&&!cfg.quiet){
    if(!lifeArt){
     U* original=decodeArt(resourceBase(Moon)+Happy,1055,1491);
     if(original){lifeArt=(U*)alloc(4ULL*(LifeArt::n+LifeArt::fn));if(lifeArt)LifeArt::extract(lifeArt,original);release(original);}
    }
    if(fx.living(now)){
     if(lifeArt)lifeMesh.start(lifeArt,fx.life(now));else fx.finishLife();
    }
   }
   frame.draw(bits,source,shutArt,pose,t,shut,age,flick,still?nullptr:&fx,cfg.outfit,gesture.atlas?&gesture:nullptr,false,greeting.sleeve?&greeting:nullptr,pickup.dir?ease(pickup.phase,Pickup::duration):-1,lifeMesh.plate?&lifeMesh:nullptr);
   // New authored invitation: no whole-picture replacement and no old arm
   // overlay at the same time. During departure/return, the same rig anticipates
   // and recovers with the original full-body travel channel.
   if(cfg.outfit==Moon&&pose==Idle&&!still&&!cfg.eco&&!cfg.quiet&&!dragging&&
      !fx.greeting(now)&&!fx.living(now)&&!gesture.atlas&&!pickup.dir&&!focus.phase&&!passThrough){
    int ra=-1;
    if(fx.reaching(now))ra=int(now-fx.reachAt);
    if(authoredFlight&&directed&&fx.travelSeat){
      int a=dir.route.age(now);
      if(a<FlightSpace::takeoff)ra=a*1500/FlightSpace::takeoff;
      else if(a>=FlightSpace::touchdown)ra=2350+(a-FlightSpace::touchdown)*1550/(lapTime-FlightSpace::touchdown);
    }
    if(ra>=0){newReachPresented=authoredReach.draw(frame,bits,ra);if(!newReachPresented&&fx.reaching(now))fx.reachAt=0;}
   }
   captureShape();if(!still)stars(bits,frame.pitch,frame.totalH(),frame.h,frame.pad,fx,t);
   if(gesture.atlas)crystal(frame,bits,gesture.t,now-fx.skyAt,cfg.outfit);
   else if(fx.handAt){
    int phase=int((now-fx.handAt)%1770);
    int glow=peak(phase,860);
    twinkle(bits,frame,frame.pad+frame.w*36/100,frame.pad+frame.h*466/1000,
            frame.h/26,glow/4,cfg.outfit==Homewear?0xffffb45c:0xffa7efff);
    twinkle(bits,frame,frame.pad+frame.w*36/100,frame.pad+frame.h*466/1000,
            frame.h/55,glow/4,0xffffffff);
   }
  }else if(stage==WindowSeat){
   Artwork art{source,!still?pixelsFor(121):nullptr,
    pose==Happy?pixelsFor(122):pose==Angry?pixelsFor(123):nullptr,nullptr};
   paintClose(frame,bits,art,pose,t,age,shut,flick,fx,still,false);
   captureShape();if(!still)closeAmbient(frame,bits,fx,t);
  }else{
   if(pose==Read)dir.readAt(now,!still);
   int page=linger(now,dir.pageStart,2800);
   Artwork art{source,pose==Read&&!still?pixelsFor(126):nullptr,
     nullptr,pose==Read&&!still?pixelsFor(127):nullptr};
   paintRest(frame,bits,art,pose==Sleep,t,page,shut,fx,still,false);
   captureShape();if(!still)restAmbient(frame,bits,pose==Sleep,fx,t);
  }
  int elapsed=linger(now,fadeStart,110);
  if(!still&&elapsed<110)smoothChange(bits,fadePixels,frame.pitch*frame.totalH(),ease(elapsed,110)/4);
  else if(fadePixels){release(fadePixels);fadePixels=nullptr;fadeStart=0;}
 }
 if(fx.press.active(now))contactLight(frame,bits,fx.press,now);
 else if(fx.press.start)fx.press.cancel();
 if(fx.gleam(now)>=2400)fx.cometAt=0;
 if(fx.cometAt)skyRibbon(frame,bits,fx.gleam(now),fx.reward,stage);
 Pt origin{},size{frame.pitch,frame.totalH()};
 int opacity=still||cfg.eco||directed?255:105+150*ease(linger(now,formStart,220),220)/1024;
 Blend blend{0,0,B(opacity),1};rendered=true;
 bool displayed=UpdateLayeredWindow(pet,nullptr,&displayAt,&size,memDC,&origin,0,&blend,2)!=0;
#ifdef BAI_NATIVE_REEL
 if(displayed)recordPickup(pickup.dir,pickup.phase,Pickup::duration);
 if(displayed)recordStep(fx.stepping(now)?int(now-fx.stepAt):-1,StepBeat::duration);
 if(displayed)recordAuthoredReach(newReachPresented&&fx.reaching(now)?int(now-fx.reachAt):-1,3900);
 if(displayed)recordAuthoredFlight(newFlightPresented?dir.route.age(now)-FlightSpace::takeoff:-1,FlightSpace::touchdown-FlightSpace::takeoff);
 if(displayed)recordFlight(dir.route.running(now)&&(directed||(stage==Airborne&&flightImages))?int(now-dir.route.begin):-1,lapTime);
 if(displayed&&cfg.outfit==Moon&&fx.greeting(now))
  recordWaveInput(int(now-fx.greetAt),fx.greetX,fx.greetY,fx.greetRadius,fx.greetContact?int(fx.greetContact-fx.greetAt):-1);
 if(displayed)recordPresented(reelStart,cfg.outfit,fx.offering,fx.snowAt!=0,fx.greeting(now),pickup.dir,
  fx.stretching(now)?int((now-fx.stretchAt)*4/StretchPose::duration):-1,
  fx.living(now)?int((now-fx.lifeAt)*4/LifeBeat::duration):-1,displayAt,size,bits,blend.alpha);
#endif
 if(displayed)preloadNext();
 return displayed;
}
void draw(){
 if(!paintPet()&&!drawError){
  drawError=true;MessageBoxW(panel,L"没有成功绘制立绘。请在托盘尝试恢复默认大小，或重新解压程序。",TITLE,0x30);
 }
}
void movePet(){
 clampPet();displayArea=work();
 if(dir.route.onSeat(now))displayAt=dir.route.seatOrigin(now);
 else if(stage!=Airborne)displayAt=chairToWindow(displayArea);
 SetWindowPos(pet,cfg.top?TOP:NOTOP,displayAt.x,displayAt.y,0,0,0x11);
 if(now<bubbleUntil)moveBubble();
 badge(true);
}
void zoom(int value){
 dir.route.finish();int oldW=homeWidth(),oldH=homeHeight();
 cfg.height=limit(value,140,850);
 if(!makeFrame()){freeFrame();cfg.height=300;if(!makeFrame()){PostMessageW(pet,16,0,0);return;}}
 cfg.x+=(oldW-homeWidth())/2;cfg.y+=oldH-homeHeight();drawError=false;
 clampPet();displayAt=chairToWindow(work());draw();movePet();needWrite=true;updatePanel();
}
void formatClock(W (&txt)[24]){
 int seconds=focus.phase?int((focus.remain(now)+999)/1000):cfg.focus*60;
 txt[0]=0;num(txt,seconds/60,2);add(txt,L":");num(txt,seconds%60,2);
}
bool tray(U mode,S notice=nullptr){
 Notify data{};data.size=sizeof(data);data.win=pet;data.id=1;data.icon=icon;
 data.flags=7;data.message=CALLBACK_TRAY;
 set(data.tip,L"小白  ·  ");add(data.tip,bond(cfg.xp));
 if(passThrough)add(data.tip,L"  ·  鼠标穿透");
 if(focus.phase){
  W t[24];formatClock(t);add(data.tip,focus.paused?L"  已暂停  ":focus.phase==1?L"  专注  ":L"  休息  ");add(data.tip,t);
 }
 if(notice){data.flags|=16;set(data.title,L"小白的提醒");set(data.info,notice);data.kind=0x10;}
 return Shell_NotifyIconW(mode,&data)!=0;
}
void speak(S text,Pose pose,int ms){
 now=GetTickCount64();dir.route.finish();dir.lastMotion=now;
 expression=pose;expressionUntil=now+ms;poseStart=now;
 copyto(line,text,98);
 if(len(text)>97)add(line,L"…");
 for(int i=0;line[i];i++)if(line[i]<32)line[i]=L' ';
 bubbleUntil=now+small(11000,big(ms,3400+len(line)*115));
 if(!hidden){draw();moveBubble();setTimers();}
 updatePanel();
}
void reminder(S text,Pose pose){
 if(hidden||passThrough){tray(1,text);noticeUntil=now+9000;}
 else speak(text,pose,8500);
}
L TipProc(H h,U msg,Q wp,L lp){
 switch(msg){
 case 0x84:return 1;
 case 0x21:return 3;
 case 0x201:case 0x204:bubbleUntil=0;ShowWindow(h,0);return 0;
 case 0x14:return 1;
 case 15:{
  Paint ps{};H dc=BeginPaint(h,&ps);Rect r;GetClientRect(h,&r);
  fill(dc,r,white);pill(dc,r,white,edge,scaled(14));
  textIn(dc,{scaled(16),scaled(6),r.r-scaled(14),scaled(30)},L"小白",boldFont,plum);
  textIn(dc,{scaled(15),scaled(7),r.r-scaled(14),scaled(29)},L"×",baseFont,muted,0x826);
  textIn(dc,{scaled(16),scaled(32),r.r-scaled(15),r.b-scaled(7)},line,baseFont,ink,0x2810|0x8000);
  EndPaint(h,&ps);return 0;}
 }
 return DefWindowProcW(h,msg,wp,lp);
}
