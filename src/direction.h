#pragma once
#define BAI_P20_FLIGHT_SPACE 1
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
 int wingAmplitude=1024;
 // Stroke and depth use the same clock at every refresh rate.
};
constexpr int lapTime=5680;
// Spatial direction is independent of source-pose rendering. The knots are
// world-space face anchors in physical desktop pixels, not window origins.
// Source-pose cuts are explicit, ready for an authored K1/K2 asset.
struct FlightSpace {
 static constexpr int takeoff=720,bankTurn=2460,touchdown=4700,contact=5220;
 static constexpr int N=13;
 struct Knot {int t;Pt p;};Knot key[N]{};
 struct Fixed {L x,y;};
 Pt start{},finish{},seatHead{},neutralAirHead{};
 Rect bounds{},safe{},authoredSafe{}; bool authoredConstrained{};
 int mirror{},airWidth{},airPad{},airSpan{},seatWidth{},seatHeight{},seatPad{};
 bool valid{};
 static int clamp(int x,int lo,int hi){return limit(x,lo,big(lo,hi));}
 static int rint(L q){return q>=0?int((q+32768)/65536):-int((-q+32768)/65536);}
 static Pt between(Pt a,Pt b,int u){return {a.x+(b.x-a.x)*u/1024,a.y+(b.y-a.y)*u/1024};}
 static L tangent(int before,int at,int after,int dt0,int dt1){
  L a=(L(at)-before)*65536/dt0,b=(L(after)-at)*65536/dt1;
  if(!a||!b||((a>0)!=(b>0)))return 0;
  // Monotone cubic Hermite. The common tangent is shared by both adjoining
  // intervals. All Bézier handles stay in the coordinate's endpoint range.
  return 2*a*b/(a+b);
 }
 L axis(int t,bool vertical)const{
  unsigned k=1;while(k+1<N&&t>key[k].t)++k;
  auto v=[&](unsigned i){return vertical?key[i].p.y:key[i].p.x;};
  const int a=v(k-1),b=v(k),dt=key[k].t-key[k-1].t;
  L m0=k>1?tangent(v(k-2),a,b,key[k-1].t-key[k-2].t,dt):0;
  L m1=k+1<N?tangent(a,b,v(k+1),dt,key[k+1].t-key[k].t):0;
  L u=L(limit(t-key[k-1].t,0,dt))*65536/dt,u2=u*u/65536,u3=u2*u/65536;
  return (2*u3-3*u2+65536)*a+(-2*u3+3*u2)*b
         +(u3-2*u2+u)*m0*dt/65536+(u3-u2)*m1*dt/65536;
 }
 Fixed positionQ(int t)const{return {axis(t,false),axis(t,true)};}
 Pt position(int t)const{auto q=positionQ(t);return {rint(q.x),rint(q.y)};}
 int poseAge(int t)const{return limit(t-takeoff,0,touchdown-takeoff)*lapTime/(touchdown-takeoff);}
 static int cue(int t){
  return t<290?0:t<takeoff?1:t<1550?2:t<2200?3:t<2960?4:t<3970?5:t<touchdown?6:t<contact?7:8;
 }
 static Pt seatAnchor(int w,int h,int pad){return {pad+w*482/1055,pad+h*330/1491};}
 bool plan(Rect area,Pt from,Pt to,int sw,int sh,int sp,int fw,int fp){
  valid=false;bounds=area;airWidth=fw;airPad=fp;airSpan=fw+2*fp;
  seatWidth=sw;seatHeight=sh;seatPad=sp;
  seatHead=seatAnchor(sw,sh,sp);
  start={from.x+seatHead.x,from.y+seatHead.y};finish={to.x+seatHead.x,to.y+seatHead.y};
  // Fly into the larger part of this monitor. Current art is frontal
  // three-quarter; banking is continuous, a real yaw needs a new asset.
  bool west=start.x>=area.l+(area.r-area.l)/2;
  mirror=!west;int d=west?-1:1;
  neutralAirHead={fp+fw*(west?190:437)/627,fp+fw*223/627};
  // Conservative head corridor accounts for bank, pose flex, scale and
  // the actual full flight canvas. If too little room exists, keep legacy
  // path instead of clipping the sprite or jumping between origins.
  Rect fly={
   area.l+fp+fw*(west?43:74)/100+2,
   area.t+fp+fw*50/100+2,
   area.r-airSpan+fp+fw*(west?26:57)/100-2,
   area.b-airSpan+fp+fw*22/100-2};
  Rect seat={area.l+seatHead.x,area.t+seatHead.y,
             area.r-(sw+2*sp)+seatHead.x,area.b-(sh+2*sp)+seatHead.y};
  Rect both={big(fly.l,seat.l),big(fly.t,seat.t),small(fly.r,seat.r),small(fly.b,seat.b)};
  if(fly.r-fly.l<fw/9||fly.b-fly.t<fw/12||both.r<both.l||both.b<both.t)return false;
  safe=fly;
  // Anticipation holds the chair, then travels into the overlap corridor.
  // That means both silhouettes can share exactly the same face anchor at
  // takeoff/landing, even when the chair is flush to a screen edge.
  bool up=start.y-fly.t>=fly.b-start.y;int yd=up?-1:1;
  Pt launch={clamp(start.x+d*sh/12,both.l,both.r),clamp(start.y+yd*sh/13,both.t,both.b)};
  Pt land={clamp(finish.x+d*sh/12,both.l,both.r),clamp(finish.y+yd*sh/13,both.t,both.b)};
  int edgeX=d<0?fly.l:fly.r,edgeY=yd<0?fly.t:fly.b;
  int travel=small(760,small(fw*17/10,(edgeX<launch.x?launch.x-edgeX:edgeX-launch.x)));
  int lift=small(fw*73/100,(edgeY<launch.y?launch.y-edgeY:edgeY-launch.y));
  if(travel<fw/8||lift<fw/12)return false;
  auto point=[&](int u,int v,int landing){Pt base=between(launch,land,landing);return Pt{
   clamp(base.x+d*travel*u/1024,fly.l,fly.r),clamp(base.y+yd*lift*v/1024,fly.t,fly.b)};};
  const Knot authored[N]={{0,start},{290,start},{430,start},{takeoff,launch},
   {1250,point(430,500,0)},{1930,point(890,960,0)},{bankTurn,point(1024,720,0)},
   {3010,point(815,350,256)},{3870,point(335,145,768)},
   {touchdown,land},{5020,between(land,finish,785)},{contact,finish},{lapTime,finish}};
  for(int i=0;i<N;i++)key[i]=authored[i];valid=true;return true;
 }
 // The landing endpoint may be redirected by a moved window during the
 // outbound part only. Its first seven knots are identical; only the
 // unvisited return segment changes. No reset of clock or current origin.
 // The earliest tangent affected is at key[6], so before key[5] the full
 // cubic (not merely a sampled point) is unchanged.
 // An authored full-body silhouette needs a larger explicit viewport than
 // the legacy square. Restrict the airborne knots to its exact face corridor.
 bool constrainAuthored(Rect region){
  if(!valid||region.r-region.l<airWidth/8||region.b-region.t<airWidth/12)return false;
  Pt launch=key[3].p,land=key[9].p;
  // The crossing face may not jump between the seated and authored poses.
  if(launch.x<region.l||launch.x>region.r||launch.y<region.t||launch.y>region.b||
     land.x<region.l||land.x>region.r||land.y<region.t||land.y>region.b)return false;
  for(int i=4;i<9;i++){key[i].p.x=clamp(key[i].p.x,region.l,region.r);key[i].p.y=clamp(key[i].p.y,region.t,region.b);}
  authoredSafe=region;authoredConstrained=true;return true;
 }
 static constexpr int redirectUntil=1750;
 bool retarget(int age,Pt seat){
  if(!valid||age>=redirectUntil)return false;
  FlightSpace proposed{};
  Pt origin={start.x-seatHead.x,start.y-seatHead.y};
  if(!proposed.plan(bounds,origin,seat,seatWidth,seatHeight,seatPad,airWidth,airPad))return false;
  if(authoredConstrained&&!proposed.constrainAuthored(authoredSafe))return false;
  for(int i=0;i<7;i++)if(key[i].p.x!=proposed.key[i].p.x||key[i].p.y!=proposed.key[i].p.y)return false;
  *this=proposed;return true;
 }
 Pt landingSeat()const{return {finish.x-seatHead.x,finish.y-seatHead.y};}
 static int bankAt(int t){
  // World path changes direction continuously; the roll leads the turn,
  // then counter-banks to brake. No mirrored portrait flash.
  struct K{int t,v;};
  const K b[]={{takeoff,0},{1060,104},{1790,182},{2210,50},{bankTurn,-244},
   {2870,-205},{3480,-84},{4180,110},{touchdown,0}};
  unsigned k=1;while(k+1<sizeof(b)/sizeof(b[0])&&t>b[k].t)++k;
  return b[k-1].v+(b[k].v-b[k-1].v)*ease(t-b[k-1].t,b[k].t-b[k-1].t)/1024;
 }
 FlightPose pose(int t)const{
  int age=big(0,t-takeoff),phase=age%568;
  int glide=peak(t-1920,1320),brake=peak(t-3720,1020);
  int amplitude=limit(1024-glide*360/1024+brake/8,580,1024);
  int stroke=(phase<228?ease(phase,228):ease(568-phase,340))*amplitude/1024;
  int scale=1024-peak(t-takeoff,touchdown-takeoff)*103/1024;
  Pt h=position(t);
  return {{h.x-neutralAirHead.x,h.y-neutralAirHead.y},stroke,mirror,bankAt(t),scale,amplitude};
 }
 StretchPose seated(int t)const{
  StretchPose p{};
  if(t<takeoff){
   p.gather=peak(t-30,470);
   p.reach=peak(t-290,takeoff-290);
   p.head=p.reach/2;p.hair=peak(t-195,505)/2;p.tail=p.hair/2;
   p.lids=peak(t-120,260)/4;
  }else if(t>=touchdown&&t<lapTime){
   int a=t-touchdown;
   p.gather=peak(a-150,570);
   p.reach=peak(a,280)/2;p.head=p.reach/2;
   p.settle=peak(a-454,475);p.hair=peak(a-115,780)-p.settle/3;
   p.tail=p.hair/2;p.lids=peak(a-220,290)/4;p.smile=peak(a-630,300)/3;
  }else return p;
  for(int i=0;i<2;i++){
   auto& w=p.wing[i];int fold=p.gather,open=p.reach;
   // Leading membrane unfolds first; tips lag visibly with hair response.
   int lag=i?(p.hair/4):0;
   w.root=open*535/1024-fold*160/1024-lag/5;
   w.distal=open*140/1024+lag/3;w.mix=big(open,fold);w.fold=fold;
  }
  return p;
 }
 // Existing P19 independently registered shin/boot mechanism. The feet
 // tuck before the silhouette changes and are already raised when the
 // seated picture is recovered. Cuffs and boot texture remain rigid.
 StepBeat legs(int t)const{
  StepBeat p{};
  if(t<takeoff){
   int a=ease(t-320,takeoff-320),b=ease(t-395,takeoff-395);
   p.near=-a*232/1024;p.far=-b*134/1024;
   p.nearAnkle=-a*65/1024;p.farAnkle=-b*35/1024;
  }else if(t>=touchdown&&t<lapTime){
   int a=t-touchdown;
   p.near=-232*ease(contact-t,contact-touchdown)/1024+peak(a-390,530)*32/1024;
   p.far=-134*ease(contact-t,contact-touchdown)/1024+peak(a-445,475)*17/1024;
   p.nearAnkle=-65*ease(contact-t,contact-touchdown)/1024;p.farAnkle=-35*ease(contact-t,contact-touchdown)/1024;
  }
  return p;
 }
};
struct Route {
 bool active,directed;
 Q begin;
 Rect area;
 FlightSpace space{};
 void launch(Q t,Rect bounds){active=true;directed=false;begin=t;area=bounds;}
 bool launchDirected(Q t,Rect bounds,Pt from,Pt to,int sw,int sh,int sp,int fw,int fp){
  launch(t,bounds);
  directed=space.plan(bounds,from,to,sw,sh,sp,fw,fp);return directed;
 }
 void finish(){active=false;directed=false;}
 bool running(Q t)const{return active&&t>=begin&&t-begin<lapTime;}
 int age(Q t)const{return t>=begin?int(small<Q>(t-begin,lapTime)):0;}
 bool airborne(Q t)const{return running(t)&&(!directed||(age(t)>=FlightSpace::takeoff&&age(t)<FlightSpace::touchdown));}
 bool onSeat(Q t)const{return directed&&running(t)&&!airborne(t);}
 Pt worldAt(Q t)const{return space.position(age(t));}
 Pt seatOrigin(Q t)const{Pt h=worldAt(t);return {h.x-space.seatHead.x,h.y-space.seatHead.y};}
 FlightPose at(Q time,Pt anchor,int w,int h)const{
  if(directed)return space.pose(age(time));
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
  if(route.running(time))return route.airborne(time)?Airborne:Seated;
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
