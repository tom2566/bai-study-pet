#pragma once
// Independent authored-art timeline. A frame is an approved, contiguous
// replacement patch, never a whole-sprite cross-fade. Source duration,
// hit-region registration and asset pages are described by the clip.
namespace atelier {
using Tick=unsigned long long;using Wide=long long;
inline int min(int a,int b){return a<b?a:b;}inline int max(int a,int b){return a>b?a:b;}
inline int clamp(int x,int lo,int hi){return min(max(x,lo),hi);}
struct Point {int x{},y{};};
struct QuadKey {int ms;Point corners[4];};
struct Spec {
 int sourceW{},sourceH{},roiX{},roiY{},roiW{},roiH{};
 int frameCount{},fps{},duration{},glance{},offer{};
 Point face{};int faceRX{},faceRY{};
 const QuadKey* letter{};int letterCount{};
};
struct Page {int resource,cols,rows,tiles;};
struct Tile {unsigned short page,index;};
struct Clip {
 Spec spec{};int baseResource{},gutter{};
 const Page* pages{};int pageCount{};
 const Tile* refs{};int refCount{};
};
inline bool valid(const Clip& c){
 const Spec& s=c.spec;
 if(s.sourceW<1||s.sourceH<1||s.sourceW>2048||s.sourceH>2048||
    s.roiX<0||s.roiY<0||s.roiW<1||s.roiH<1||
    s.roiX+s.roiW>s.sourceW||s.roiY+s.roiH>s.sourceH||
    s.frameCount<2||s.frameCount>960||s.fps<12||s.fps>60||s.duration<1000||s.duration>60000||
    s.glance<1||s.glance>=s.offer||s.offer>=s.duration||
    !s.letter||s.letterCount<1||s.letterCount>32||s.faceRX<1||s.faceRY<1||
    c.baseResource<1||c.gutter<2||c.gutter>16||!c.pages||!c.refs||
    c.pageCount<1||c.pageCount>64||c.refCount!=s.frameCount)return false;
 for(int i=0;i<c.pageCount;i++){
  const Page& p=c.pages[i];
  if(p.resource<1||p.cols<1||p.rows<1||p.cols>16||p.rows>16||p.tiles<1||p.tiles>p.cols*p.rows)return false;
 }
 for(int i=0;i<c.refCount;i++)if(c.refs[i].page>=c.pageCount||c.refs[i].index>=c.pages[c.refs[i].page].tiles)return false;
 for(int i=0;i<s.letterCount;i++)if(s.letter[i].ms<0||s.letter[i].ms>s.duration||(i&&s.letter[i].ms<=s.letter[i-1].ms))return false;
 return true;
}
inline int frameAt(const Spec& s,int ms){
 if(s.frameCount<2||s.duration<1)return 0;
 ms=clamp(ms,0,s.duration);
 // Use actual count and final timestamp, including the identical
 // return-to-neutral endpoint. No artificial skipped last pose.
 return int((Wide(ms)*(s.frameCount-1)+s.duration/2)/s.duration);
}
inline Wide edge(Point a,Point b,Point p){return Wide(b.x-a.x)*(p.y-a.y)-Wide(b.y-a.y)*(p.x-a.x);}
inline void letterAt(const Spec& s,int ms,Point* out){
 if(!s.letter||s.letterCount<1){for(int i=0;i<4;i++)out[i]={};return;}
 const QuadKey* a=s.letter,*b=a;
 for(int i=1;i<s.letterCount;i++){b=s.letter+i;if(ms<=b->ms)break;a=b;}
 int dt=b->ms-a->ms,u=dt>0?clamp(ms-a->ms,0,dt):0;
 for(int i=0;i<4;i++){
  Point p=a->corners[i],q=b->corners[i];
  out[i]=dt>0?Point{p.x+(q.x-p.x)*u/dt,p.y+(q.y-p.y)*u/dt}:p;
 }
}
inline bool letterHit(const Spec& s,int phase,Point p){
 Point q[4];letterAt(s,phase,q);int sign=0;
 for(int i=0;i<4;i++){
  Wide e=edge(q[i],q[(i+1)%4],p);if(!e)continue;
  if(!sign)sign=e>0?1:-1;else if((e>0)!=(sign>0))return false;
 }
 return sign!=0;
}
inline bool faceHit(const Spec& s,Point p){
 if(s.faceRX<=0||s.faceRY<=0)return false;
 Wide dx=Wide(p.x-s.face.x)*1024/s.faceRX,dy=Wide(p.y-s.face.y)*1024/s.faceRY;
 return dx*dx+dy*dy<=1024LL*1024;
}
enum State {Reading,Noticing,Inviting,Manual};
struct Player {
 Tick last{},hoverSince{};int phase{},target{};
 bool active{},paused{},hovered{},replayPending{};
 State state{Reading};
 void enter(Tick now){*this={};active=true;last=now;}
 void clear(){*this={};}
 bool moving()const{return active&&!paused&&phase!=target;}
 int direction()const{return target>phase?1:target<phase?-1:0;}
 void advance(Tick now,const Spec& s){
  if(!active)return;
  Tick elapsed=now>=last?now-last:0;last=now;
  if(paused)return;
  int dt=int(elapsed>Tick(s.duration*2)?s.duration*2:elapsed);
  // State may change only at an authored endpoint. The return endpoint
  // must be pixel-identical to the first frame (asset packer checks).
  while(dt>0){
   int d=target-phase,dist=d>0?d:-d;
   if(!dist){
    if(replayPending&&phase==0){replayPending=false;target=s.duration;state=Manual;continue;}
    break;
   }
   int step=min(dt,dist);phase+=d>0?step:-step;dt-=step;
   if(phase==target){
    if(phase==s.duration){phase=target=0;state=Reading;hoverSince=0;hovered=false;}
    else if(!phase){state=Reading;}
    if(replayPending&&phase==0){replayPending=false;target=s.duration;state=Manual;}
   }
  }
 }
 // Only actual pointer presence can initiate a glance. The authored
 // invitation is never an autonomous idle event or unsolicited speech.
 void observe(Tick now,const Spec& s,bool near){
  advance(now,s);if(!active)return;
  if(!near){hovered=false;hoverSince=0;if(!paused&&state==Noticing)target=0;return;}
  if(!hovered){hovered=true;hoverSince=now;}
  if(paused||state==Inviting||state==Manual||replayPending)return;
  if(now>=hoverSince+240&&phase<=s.glance){state=Noticing;target=s.glance;}
 }
 // Returns true only on an explicit newly accepted invitation. Caller
 // may show the existing speech bubble once; reverse/cancel is silent.
 bool click(Tick now,const Spec& s,Point at,bool opaque){
  advance(now,s);
  if(!active||!opaque||!letterHit(s,phase,at))return false;
  paused=false;replayPending=false;
  if(state==Inviting||(state==Manual&&(phase||target))){target=0;state=phase?Manual:Reading;return false;}
  target=s.duration;state=Inviting;return true;
 }
 void reverse(Tick now,const Spec& s){
  advance(now,s);if(!active)return;
  int d=direction();replayPending=false;paused=false;state=Manual;
  target=d>0?0:d<0?s.duration:phase>0?0:s.duration;
 }
 void cancel(Tick now,const Spec& s){advance(now,s);if(!active)return;paused=false;replayPending=false;state=phase?Manual:Reading;target=0;}
 void togglePause(Tick now,const Spec& s){advance(now,s);if(active)paused=!paused;}
 void replay(Tick now,const Spec& s){
  advance(now,s);if(!active)return;paused=false;state=Manual;
  if(!phase){target=s.duration;replayPending=false;}
  else{target=0;replayPending=true;}
 }
};
} // namespace atelier
