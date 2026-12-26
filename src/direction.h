#pragma once
// All timing is monotonic. The stored position is the chair, not the moving sprite.
enum Stage { Seated, WindowSeat, Daybed, Airborne };
enum ViewMode { Smart, Classic, CloseUp };
struct Preferences {
 U magic;
 int view,roam,reduce;
 void reset(){*this={0x33494142,Smart,0,0};}
 bool valid()const{return magic==0x33494142&&U(view)<=CloseUp&&U(roam)<=1&&U(reduce)<=1;}
};
static_assert(sizeof(Preferences)==16);
inline int ease(int pos,int ms){
 int t=limit(pos,0,ms)*1024/ms;
 return (t*t/1024)*(3072-2*t)/1024;
}
inline int peak(int t,int length){return ease(small(t,length-t),length/2);}
inline int clampAxis(int pos,int edge,int end,int size){return limit(pos,edge,big(edge,end-size));}
struct FlightPose {
 Pt origin;
 int stroke,mirror,bank,scale;
 // Stroke and depth use the same clock at every refresh rate.
};
constexpr int lapTime=5680;
struct Route {
 bool active;
 Q begin;
 Rect area;
 void launch(Q t,Rect bounds){active=true;begin=t;area=bounds;}
 void finish(){active=false;}
 bool running(Q t)const{return active&&t-begin<lapTime;}
 FlightPose at(Q time,Pt anchor,int w,int h)const{
  int t=int(small<Q>(time-begin,lapTime));
  int mid=lapTime/2;
  bool back=t>=mid;
  bool west=anchor.x+w/2>=area.l+(area.r-area.l)/2;
  int d=west?-1:1;
  int range=west?anchor.x-area.l:area.r-w-anchor.x;
  int travel=limit(range-8,0,small(960,w*5/2));
  int headroom=anchor.y-area.t,below=area.b-anchor.y-h;
  bool up=headroom>below;
  int height=limit((up?headroom:below)-8,0,h*7/8);
  int s=back?lapTime-t:t;
  int u=ease(s,mid);
  int arch=peak(t,lapTime),beat=cycle(t+103,566);
  // A broad bank as she reaches the apex, then an independent glide back.
  int bend=peak(s,mid);
  int lift=(arch*height+height/4*bend*(back?-1:1))/1024;
  int x=anchor.x+d*(travel*u/1024);
  int y=anchor.y+(up?-lift:lift)+(beat*h/54000)*arch/1024;
  int phase=t%568;
  int stroke=phase<228?ease(phase,228):ease(568-phase,340);
  // Always face away from the chair. Brake into a backwards glide
  // instead of mirroring every detail of the face in a single frame.
  int mirror=int(!west);
  int bank=(back?-158:78)*bend/1024+beat*11/1024;
  int distance=1024-arch*178/1024-peak(250+s-mid,500)*150/1024;
  return {{clampAxis(x,area.l,area.r,w),clampAxis(y,area.t,area.b,h)},stroke,mirror,bank,distance};
 }
};
struct Direction {
 Preferences pref;
 Route route;
 Q pageStart,restStart,ready,roamAt,lastMotion;
 bool lounge;
 Stage mode(Q time,int size,int suit,Pose mood)const{
  if(route.running(time))return Airborne;
  if(mood==Sleep||mood==Read){
   if(lounge || (suit==0&&pref.view!=Classic&&(mood==Sleep||pref.view==CloseUp||size<=260)))return Daybed;
  }
  if((mood==Idle||mood==Happy||mood==Angry) &&
     (pref.view==CloseUp||(pref.view==Smart&&size<=260)))return WindowSeat;
  return Seated;
 }
 void page(Q t){pageStart=t;ready=t+12300;}
 void readAt(Q t,bool animate){
  if(!ready)ready=t+4700;
  if(t>=ready&&animate)page(t);
 }
 int delay(bool hidden,bool eco,Pose p,Q t)const{
  if(hidden)return 0;
  if(route.running(t))return eco?62:15;
  if(pref.reduce)return 230;
  if(eco)return p==Sleep?320:148;
  if(t<lastMotion+1200||(pageStart&&t-pageStart<1280))return 15;
  return p==Sleep?115:p==Read?46:30;
 }
};
inline int widePad(int w){return big(8,w/24);}
inline int rebaseAxis(int p,int start,int end,int oldSize,int newSize){
 int avail=end-start;
 if(avail<=oldSize)return start+big(0,avail-newSize)/2;
 L t=L(p-start)*big(0,avail-newSize);
 return clampAxis(start+int((t+(avail-oldSize)/2)/(avail-oldSize)),start,end,newSize);
}
inline Pt rebase(Pt p,Rect r,int oldW,int oldH,int w,int h){
 return {rebaseAxis(p.x,r.l,r.r,oldW,w),rebaseAxis(p.y,r.t,r.b,oldH,h)};
}
inline Spot zone(Stage type,int x,int y,Pose pose){
 if(type==WindowSeat){
  if(x>845&&y<465)return Tail;
  if(y<415&&((x<246&&y>100)||(x>495&&x<648&&y<280)))return Horn;
  if(y>=415&&y<704&&(x<135||x>894))return Wing;
  if(y<680)return Head;
  return Body;
 }
 if(type==Daybed){
  if(y<300&&(x<102||(x>192&&x<277)))return Horn;
  if(x<355&&y<620)return Head;
  if(y>842||x>867)return Tail;
  if(y<290&&x>450)return Wing;
  return Body;
 }
 return spot(x,y,pose);
}
inline int eyeClose(int t,bool eco){
 if(t<0||t>=235)return 0;
 if(eco)return t<205?256:0;
 return small(ease(t,71),ease(235-t,109))/4;
}
