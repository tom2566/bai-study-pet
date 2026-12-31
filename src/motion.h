#pragma once
// Premultiplied BGRA surfaces. The body, eyelids, outer wings and tail have
// different anchors. The face and lower legs keep their original proportions.
// High-quality reconstruction filters can overshoot alpha at sharp edges.
// Enforce premultiplied-alpha invariants once when the texture enters the cache.
void normalizeAlpha(U* image,int n){
 for(int i=0;i<n;++i){
  U v=image[i],a=v>>24;
  if(a<5){image[i]=0;continue;}
  if(a<255)image[i]=(a<<24)|(small(a,v>>16&255)<<16)|(small(a,v>>8&255)<<8)|small(a,v&255);
 }
}
inline int luminance(U c){return ((c>>16&255)+2*int(c>>8&255)+(c&255))/4;}
inline U mix(U a,U b,int weight){
 U lo=(((a&0xff00ff)*(256-weight)+(b&0xff00ff)*weight+0x00800080u)>>8)&0xff00ff;
 U hi=(((a>>8&0xff00ff)*(256-weight)+(b>>8&0xff00ff)*weight+0x00800080u))&0xff00ff00;
 return lo|hi;
}
// Exact premultiplied source-over. Using a /256 interpolation for the
// remainder after rounding can carry a channel into its neighbour.
inline U overPM(U front,U back){
 int a=front>>24;if(!a)return back;if(a==255)return front;
 U v=0;int left=255-a;
 for(int sh=0;sh<32;sh+=8)
  v|=U(int(front>>sh&255)+(int(back>>sh&255)*left+127)/255)<<sh;
 return v;
}
inline int wave(Q ms,int period){
 int x=int(ms%period)*4096/period;
 if(x>2048)x=4096-x;
 return x*(3072-x)/1024*x/1024-2048;
}
// Smooth signed cycle, amplitude 1024.
inline int cycle(Q ms,int period){return wave(ms,period)/2;}
inline int ease(int,int);
inline int peak(int,int);
#include "snow.h"
#include "animation.h"
#include "direction.h"
#include "seated.h"
#include "greeting.h"
#include "life.h"
#include "faceblend.h"
#include "legmotion.h"
#include "posture.h"
struct Frame {
 int w,h,pad,pitch;
 int normX[1664];
 void fit(Stage kind,int height,int widthLimit,bool directedFlight=false){
  setup(height);
  if(kind==Seated)return;
  int span=kind==Daybed?h*126/100:kind==Airborne?h*(directedFlight?96:88)/100:h;
  // Keep the complete silhouette including the anti-aliasing gutter in the work area.
  w=limit(span,96,big(96,small(1420,(widthLimit-20)*12/13)));
  h=kind==Daybed?w/2:w;
  pad=widePad(w);pitch=w+2*pad;
  for(int i=0;i<pitch;i++)normX[i]=(i-pad)*1000/w;
 }
 void setup(int height){h=limit(height,130,960);w=(h*1055+745)/1491;pad=big(8,h/30);pitch=w+pad*2;
  for(int x=0;x<pitch;x++)normX[x]=(x-pad)*1000/w;
 }
 int totalH()const{return h+pad*2;}
 inline U sample(const U* image,int x,int y)const{
  if(x<0||y<0||x>=((w-1)<<8)||y>=((h-1)<<8))return 0;
  const U* p=image+(y>>8)*w+(x>>8);
  if(!(p[0]|p[1]|p[w]|p[w+1]))return 0;
  return mix(mix(p[0],p[1],x&255),mix(p[w],p[w+1],x&255),y&255);
 }
 // A bounded cubic correction to luma on opaque face detail only. Four
 // neighbours per axis, no new alpha, colour cast or transparent-edge halos.
 // The correction vanishes on exact pixel centres and flat colour fields.
 inline U detail(const U* image,int x,int y)const{
  U c=sample(image,x,y);
  if(c>>24!=255||!((x|y)&255)||x<256||y<256||x>=(w-2)*256||y>=(h-2)*256)return c;
  const U* p=image+(y>>8)*w+(x>>8);
  if(((p[-1]&p[2]&p[w-1]&p[w+2]&p[-w]&p[1-w]&p[2*w]&p[2*w+1])>>24)!=255)return c;
  int a=luminance(p[0]),b=luminance(p[1]),d=luminance(p[w]),e=luminance(p[w+1]);
  int u=x&255,v=y&255;
  auto curve=[](int i,int j,int k,int l,int t){
   return ((2*j-i-k)*(256-t)+(2*k-j-l)*t)/256;
  };
  int top=curve(luminance(p[-1]),a,b,luminance(p[2]),u);
  int bottom=curve(luminance(p[w-1]),d,e,luminance(p[w+2]),u);
  int left=curve(luminance(p[-w]),a,d,luminance(p[2*w]),v);
  int right=curve(luminance(p[1-w]),b,e,luminance(p[2*w+1]),v);
  int gx=(top*(256-v)+bottom*v)/256,gy=(left*(256-u)+right*u)/256;
  int restore=limit((gx*u*(256-u)+gy*v*(256-v))/174762,-15,12);
  int r=c>>16&255,g=c>>8&255,blue=c&255;
  restore=limit(restore,-small(r,small(g,blue)),255-big(r,big(g,blue)));
  return c+U(restore)*0x10101u;
 }
 int eyelid(int ix,int iy)const{
  int x=ix*1055/w, y=iy*1491/h;
  if(x<386||x>579||y<247||y>360)return 0;
  int u=x-(x<480?434:529);
  int v=y-(x<480?331:288)+u*4/10;
  int d=u*u*4+v*v*10;
  return limit((8390-d)/11,0,256);
 }
 // A moving upper lid occludes a stationary iris. The fully closed lash
 // travels along a curved track, with less excursion at the inner corners.
 // u and v are measured in reference pixels from the tilted eye axis.
 U shutter(U open,const U* shut,int x,int y,int q,int mask,int u,int v,
           bool right,bool close,bool reading)const{
  if(!mask||!q)return open;
  if(q==256)return mix(open,detail(shut,x,y),mask);
  int radius=close?69:34;
  int arc=limit(256-u*u*181/(radius*radius),54,256);
  int distance=close?(right?44:33):reading?14:(right?22:18);
  int lift=distance*(256-q)*arc/256; // subpixels of the reference drawing
  int base=close?(right?25:18):right?12:10;
  int seam=(base+u*(right?1:-1)/24)*256-lift;
  int falloff=close?12:6;
  int cover=limit(205+(seam-v*256)/falloff,0,256);
  cover=big(cover,limit((q-193)*256/63,0,256));
  // Keep the eyebrow and lower lash fixed while the top lash travels.
  int feather=close?36:20;
  int track=limit(256+(v*256-seam+(close?4352:2304))/feather,0,256);
  int yy=y+lift*track/256*h/(close?1254:1491);
  int a=cover*mask/256*small(q*5,256)/256;
  return a?mix(open,detail(shut,x,yy),a):open;
 }
 // Sample the registered closed-eye illustration at the two eye anchors.
 // The mask is computed only while blinking. No full-frame lid copy.
 U closeAt(U v,const U* shut,int sx,int sy,int amount,Pose state,int suit)const{
  if(!shut||amount<=0)return v;
  int tx=sx*1055/(256*w),ty=sy*1491/(256*h);
  bool right=tx>=476;
  // x, y of each iris in the original 1055 by 1491 art.
  constexpr int reading[3][4]={{428,352,514,331},{433,360,515,341},{435,345,519,322}};
  constexpr int drinking[3][4]={{436,331,528,290},{436,332,528,290},{436,331,529,289}};
  int ox=right?529:434,oy=right?288:331;
  if(state!=Read&&state!=Coffee){
   int k=eyelid(sx/256,sy/256);
   int dx=tx-ox;
   return shutter(v,shut,sx,sy,amount,k,dx,ty-oy+dx*4/10,right,false,false);
  }
  auto& p=(state==Read?reading:drinking)[limit(suit,0,2)];
  int x=p[right?2:0],y=p[right?3:1];
  int dx=tx-x,dy=ty-y+dx*(state==Read?23:40)/100;
  // Keep eyebrows, fringe and bridge untouched outside the lash contour.
  int k=limit((8730-dx*dx*4-dy*dy*10)/16,0,256);
  if(!k)return v;
  int u=sx+(ox-x)*256*w/1055;
  int z=sy+(oy-y)*256*h/1491;
  return shutter(v,shut,u,z,amount,k,dx,dy+dx*(state==Read?17:0)/100,right,false,state==Read);
 }
 void draw(U* dst,const U* image,const U* blink,Pose state,Q now,int closure,Q age,int flick,const ResponseMotion* fx=nullptr,int suit=0,const SnowPose* snow=nullptr,bool effects=true,const GreetingPose* greeting=nullptr,int turning=-1,const LifeMesh* lifeMesh=nullptr,const FaceBlend* expressionRig=nullptr)const{
  SeatMotion body{};
  StretchPose stretch=fx?fx->stretch(now):StretchPose{};
  LifeBeat life=fx&&lifeMesh?lifeMesh->beat:LifeBeat{};
  StepBeat step=fx?fx->stepBeat(now):StepBeat{};
  bool stepping=fx&&(fx->stepping(now)||fx->travelSeat)&&state==Idle&&turning<0&&suit==0;
  LegMotion legs{};if(stepping)legs.start(step,w,h);
  FaceBlend stepExpression{step.pout,step.joy};
  if(stepping&&!fx->travelSeat&&!expressionRig)expressionRig=&stepExpression;
  bool jointed=fx&&(turning>=0||state==Idle||state==Happy||state==Angry);
  // The same phase must look the same whichever way the book is
  // travelling. Idle pointer response fades with the continuous track,
  // not with the instantaneous Read/Idle menu command.
  int idleWeight=turning>=0?1024-turning:state==Idle?1024:0;
  int gx=fx?fx->lookX*idleWeight/1024:0,gy=fx?fx->lookY*idleWeight/1024:0;
  if(stepping&&step.gaze){gx+=(180-gx)*step.gaze/1024;gy+=(860-gy)*step.gaze/1024;}
  if(life.gaze){
   gx+=((life.wave?-850:-420)-gx)*life.gaze/1024;gy+=((life.wave?480:260)-gy)*life.gaze/1024;
  }
  if(snow){
   // Follow the gift on the way up, then return to the cursor.
   int gaze=small(ease(snow->t,256),ease(2040-snow->t,395));
   int target=715-ease(snow->t-1310,434)*5/4;
   gx+=(-870-gx)*gaze/1024;gy+=(target-gy)*gaze/1024;
   closure=big(closure,small(ease(snow->t-1160,130),ease(1645-snow->t,197))/4);
  }
  int smile=snow?small(ease(snow->t-460,280),ease(2090-snow->t,390)):0;
  if(stretch.lids)closure=big(closure,stretch.lids);
  if(life.lids)closure=big(closure,life.lids);
  if(stepping&&!fx->travelSeat){int beat=int(now-fx->stepAt);closure=big(closure,peak(beat-1360,510)/4);closure=big(closure,peak(beat-3160,260)/4);}
  smile=big(smile,life.wave?big(life.raise/2,life.joy*3/4):life.joy*3/4);
  smile=big(smile,stretch.smile);
  if(stepping)smile=big(smile,step.joy*3/4);
  if(greeting){
   smile=big(smile,greeting->raise);
   gx=gx*(1024-greeting->raise/2)/1024;gy=gy*(1024-greeting->raise/2)/1024;
   int beat=greeting->t;
   closure=big(closure,small(ease(beat-1250,137),ease(1660-beat,162))/4);
  }
  int headX=fx?fx->neckX*idleWeight/1024:0,headY=fx?fx->neckY*idleWeight/1024:0;
  TouchPose touch=fx?fx->press.sample(now):TouchPose{};
  if(idleWeight)smile=big(smile,small(touch.warmth,1024)*3/4*idleWeight/1024);
  if(jointed)body.set(now,*fx,touch,snow);
  Posture spine{};Posture::Arm arm{};
  if(jointed){
   spine.set(now,*fx,snow,greeting);
   body.locks+=spine.follow;
   if(greeting)arm.bind(spine,*greeting);
   else if(lifeMesh)arm.bind(spine,*lifeMesh);
  }
  int swing=fx?fx->swing:0,dragY=fx?fx->liftY:0;
  int wink=fx?fx->wink(now)*idleWeight/1024:0;
  if(life.wink)wink=big(wink,life.wink);
  if(touch.eyes){wink=0;closure=big(closure,touch.eyes);}
  if(wink)closure=0;
  int nest=fx?fx->petting.nest(now)*idleWeight/1024:0;
  const int breath=cycle(now,state==Sleep?5500:3900);
  const int lift=(breath+cycle(now+835,7270)/3)*h/(state==Sleep?690:485);
  int tip=cycle(now+350,8500)/78+headX/66;
  tip+=stretch.gather/43-stretch.head/35+life.lean/29+step.gaze/30-step.joy/43; // milliradians about the neck
  if(turning>=0)tip+=cycle(now,5300)*turning/53248;
  else if(state==Read)tip+=cycle(now,5300)/52;
  if(state==Angry)tip-=22;
  if(state==Happy)tip+=23;
  tip+=nest/29+touch.tilt/31;
  if(greeting){tip-=greeting->raise/44; headX+=greeting->raise/2;}
  if(snow){
   tip+=snow->reach/12-peak(snow->t-1180,546)/17;
   headX-=snow->reach*3/2;
   // The spine also extends during release. Share lift with the neck
   // so the top curl stays inside the canvas even at peak inhale.
   headY+=snow->reach*2-peak(snow->t-1260,702)*5/2;
  }
  int drift=cycle(now+1111,3750)+cycle(now+378,6160)/4;
  int roll=cycle(now+908,6550);
  int hair=cycle(now+2310,4150)+headX/2+stretch.hair+life.hair/2+step.hair;
  int swoop=peak(int((now+1570)%13300),1900);
  if(flick>0)swoop=big(swoop,peak(flick,820));
  int spring=0,sway=0;
  if(age<650){
   int atten=650-(int)age;
   if(state==Happy)spring=(cycle(age+195,390)-1024)*atten/650*h/490;
   if(state==Angry)sway=cycle(age+45,180)*atten/650*h/520;
  }
  const int wag=cycle(now+512,4900)+(flick>0?cycle(982-flick,650)*flick/450:0);
  int tailMotion=wag+touch.tail*2+stretch.tail/4+step.lean/4-step.settle/7;
  if(snow)tailMotion+=peak(snow->t-510,830)-peak(snow->t-1370,686);
  if(greeting)tailMotion+=greeting->raise/2+cycle(now+295,1460)*greeting->raise/1536;
  // Diminishing travel when a flick, a touch and the idle wave line up.
  // Preserve the turn and the natural range, with room left for drag inertia.
  int magnitude=tailMotion<0?-tailMotion:tailMotion;
  if(magnitude>1024)tailMotion=(tailMotion<0?-1:1)*(1024+(magnitude-1024)*1200/(magnitude+176));
  int echo=fx?fx->press.echo(now):0;
  const int flap=cycle(now+150,5400)+swoop*2;
  // Cup and fingers move together. A sip has a lift, a brief hold and
  // a slower descent. No separate displacement on the rim or fingertips.
  int drink=int(age%8250);
  int sip=small(ease(drink-450,1050),ease(3560-drink,1480));
  bool studying=fx&&(state==Read||state==Coffee);
  if(turning>=0){
   Posture target{};target.study(age,true,0);
   auto blend=[turning](int a,int b){return a+(b-a)*turning/1024;};
   spine.lumbar=blend(spine.lumbar,target.lumbar);
   spine.thorax=blend(spine.thorax,target.thorax);
   spine.neck=blend(spine.neck,target.neck);
   spine.down=blend(spine.down,target.down)+peak(turning-46,743)/90;
   body.locks=blend(body.locks,target.follow);
   body.kick=blend(body.kick,0);body.heel=blend(body.heel,0);
  }else if(studying){
   spine.study(age,state==Read,sip);
   body.locks=spine.follow;
  }
  const int elbow=cycle(now+780,3150)/3+sip*2;
  for(int j=0;j<totalH();++j){
   int y=j-pad,ny=y*1000/h;
   U* row=dst+j*pitch;
   if(y>=h&&!jointed&&!dragY){
    for(int i=0;i<pitch;i++)row[i]=0;
    continue;
   }
   if(!jointed&&ny>=744&&!swing&&!dragY){
    for(int x=0;x<pad;x++)row[x]=row[pitch-x-1]=0;
    for(int x=0;x<w;x++){U v=image[y*w+x];row[x+pad]=(v>>24)<5?0:v;}
    continue;
   }
   int rise=(lift+spring)*limit(520-ny,0,230)/230;
   int lean=sway*limit(460-ny,0,180)/180;
   // Head follows the pointer a little. Legs lag behind the cursor when picked up.
   lean+=headX*limit(452-ny,0,245)/245*h/465;
   if(fx)rise-=fx->settle*h/620*limit(695-ny,0,380)/380;
   rise+=nest*h/360*limit(473-ny,0,224)/224;
   rise+=headY*limit(452-ny,0,245)/245*h/920;
   if(swing)lean+=swing*(ny-347)/640*h/231;
   if(dragY)rise+=dragY*limit(ny-190,0,690)/690*h/365;
   rise+=touch.dip*limit(480-ny,0,249)/249*h/515;
   if(jointed){
    int weight=ease(505-ny,247);
    lean-=body.lean*h/218*weight/1024;
    rise+=body.lean*h/252*weight/1024;
   }
   int wing=limit(482-ny,0,68)*limit(ny-205,0,61)/80;
   int bend=tip*limit(405-ny,0,150)/150;
   int curl=hair*limit(140-ny,0,120)/120;
   int arc=bend*(y-h*29/100)*256/1000;
   int fringe=limit(ny-107,0,77)*limit(286-ny,0,102)/77;
   int strand=(hair+roll/3)*fringe/102;
   int ribbon=(drift+body.locks)*limit(ny-180,0,125)/125*limit(440-ny,0,90)/90;
   int lock=(drift+roll/2+body.locks*2)*limit(ny-210,0,140)/140*limit(618-ny,0,160)/160;
   int tail=limit(ny-410,0,36)*limit(744-ny,0,152)/36;
   int legWeight=jointed?ease(ny-510,238):0;
   Posture::Row chain{};
   if((jointed||studying)&&ny<531)chain=spine.at(y,h,w);
   // Bind the book and both gripping hands to a rigid support. Blend
   // into the forearms, keeping the straight edges of the covers intact.
   int support=(turning>=0||(studying&&state==Read))?small(ease(ny-288,75),ease(546-ny,57)):0;
   if(turning>=0)support=support*turning/1024;
   int pageRise=(cycle(now+220,4930)/2+spine.down*38)*h/560;
   int ankle=jointed?body.heel*ease(ny-750,137)/1024:0;
   for(int i=0;i<pitch;i++){
    int x=i-pad,nx=normX[i];
    int sx=x*256-lean+arc,sy=y*256-rise-bend*(x-w/2)*256/1000;
    if((jointed||studying)&&ny<531)chain.map(x-w/2,sx,sy);
    if(ny<140&&nx>280&&nx<550)
      sx-=curl*limit(small(nx-280,550-nx),0,60)/60*h/720;
    // Loose outside strands lag the head. The face and horn roots stay rigid.
    if(fringe&&nx>260&&nx<365)
      sx+=strand*limit(small(nx-260,365-nx),0,42)/42*h/870;
    if(ribbon&&nx>575&&nx<719)
      sx-=ribbon*limit(small(nx-575,719-nx),0,63)/63*h/820;
    if(lock&&nx>645&&nx<778)
      sx-=lock*limit(small(nx-645,778-nx),0,60)/60*h/1080;
    bool isTail=nx>762&&ny>=412+(nx-760)*40/100;
    if(legWeight&&nx>93&&nx<635){
     int fade=limit(small(nx-93,635-nx),0,126);
     int knee=body.kick*legWeight/1024;
     int slide=knee*(y-h/2)+ankle*(y-h*78/100);
     sx+=slide*fade/504;
     int turn=knee*(x-w*30/100)+ankle*(x-w*37/100);
     sy-=(turn+slide*knee/2048)*fade/504;
    }
    if((!jointed||turning>=0)&&wing>0&&!isTail&&(nx<241||nx>766)){
     int amount=limit(nx<241?241-nx:nx-766,0,214);
     int follow=(nx<241?-1:1)==touch.side?touch.wing:-echo/4;
     int rot=((flap+follow*2)*amount/214)*wing/52;
     // Taper at the seam where the wing passes behind the tail.
     if(nx>766)rot=rot*limit(412+(nx-760)*40/100-ny,0,42)/42;
     if(turning>=0)rot=rot*turning/1024;
     sy+=rot*h/258;
     sx+=(nx<241?1:-1)*rot*h/480;
    }else if(tail>0&&isTail){
     int weight=limit(nx-762,0,145);
     int rot=tailMotion*weight/145*tail/152;
     rot=rot*limit(ny-412-(nx-760)*40/100,0,40)/40;
     sx+=rot*h/360;sy-=rot*h/226;
     if(jointed){
      // Hair follows the shoulder, but its larger stretch displacement
      // must not be inherited wholesale by the separate scaled tail.
      int tailFollow=body.locks-stretch.hair*2-stretch.hair/2+stretch.tail/12;
      int trail=tailFollow*weight/145*tail/152*limit(ny-412-(nx-760)*40/100,0,46)/46;
      sx+=trail*h/193;sy-=trail*h/167;
     }
    }
    if(support&&nx<710){
     int k=small(support,small(ease(nx-14,105),ease(710-nx,106)));
     sx+=(x*256-sx)*k/1024;
     sy+=(y*256-pageRise-sy)*k/1024;
    }
    if(state==Coffee&&ny>233&&ny<443&&nx>204&&nx<695){
     int t=limit(443-ny,0,89)*limit(ny-233,0,32)/89;
     sy+=elbow*limit(small(nx-204,695-nx),0,85)/85*t/32*h/640;
    }
    U v;
    if(sx==x*256&&sy==y*256)
     v=(x>=0&&x<w&&y>=0&&y<h)?image[y*w+x]:0;
    else if((nx>309&&nx<626&&ny>108&&ny<290)||(legWeight&&ny>676&&nx>188&&nx<510))v=detail(image,sx,sy);
    else v=sample(image,sx,sy);
    if(stepping&&ny>530&&nx>65&&nx<685) v=legs.layer(*this,image,v,sx,sy);
    if((turning>=0||state==Idle||((state==Read||state==Coffee)&&closure))&&nx>298&&nx<630&&ny>115&&ny<306){
     if((gx||gy)&&closure<232){
      // Shift the iris inside the aperture. Feather before the eyelash contour.
      int tx=sx*1055/(256*w),ty=sy*1491/(256*h);
      int u=tx-(tx<480?439:529),v0=ty-(tx<480?330:289)+u*38/100;
      int influence=limit((676-u*u-v0*v0*3)*3/4,0,256);
      if(influence){
       int ex=gx*5*h/5964,ey=gy*3*h/5964;
       v=mix(v,detail(image,sx-ex,sy-ey),influence);
      }
     }
     int eyeClosed=wink&&sx<w*116?wink:closure;
     // The standalone closed-eye plate is only registered to endpoint
     // drawings. Do not stamp its lashes onto the moving composite.
     if(turning>=0)eyeClosed=eyeClosed*ease(96-turning,96)/1024;
     if(eyeClosed&&blink)v=closeAt(v,blink,sx,sy,eyeClosed,turning>=0?Idle:state,suit);
    }
    if(smile&&nx>400&&nx<570&&ny>205&&ny<280&&v>>24==255){
     int tx=sx*1055/(256*w),ty=sy*1491/(256*h);
     int u=tx-509,z=ty-368+u*3/10;
     int mouth=limit((1420-u*u-3*z*z)/4,0,256);
     if(mouth){
      int lift=mouth*smile*limit((u<0?-u:u),0,23)/1024/23;
      v=mix(v,detail(image,sx,sy+lift*h*3/1491),mouth);
     }
     int c=tx<480?tx-446:tx-548;
     int cheek=ty-(tx<480?352:326);
     int warmth=limit(800-c*c-2*cheek*cheek,0,800)*smile/40000;
     if(warmth&&int(v>>16&255)>int(v&255))sparkle(v,0xffffb2be,warmth);
    }
    if(lifeMesh&&life.joy&&
       (life.wave?(nx>330&&nx<650&&ny>155&&ny<355):(nx>420&&nx<555&&ny>218&&ny<275))){
     // The wave inclines farther than the V-sign. The source-space
     // ellipse is the real mask; do not clip a moving lip in screen space.
     v=LifeArt::expression(v,lifeMesh->plate,(sx+128)*1055/w,(sy+128)*1491/h,life.joy,life.wave!=0);
    }
    if(expressionRig&&state==Idle&&nx>298&&nx<655&&ny>135&&ny<310)
     v=expressionRig->paint(v,*this,image,sx,sy,closure,gx,gy);
    if(jointed&&ny>=109&&ny<510&&(nx<321||nx>696))
    {
     U wingPixel=body.wings[nx>500].layer(*this,image,v,sx,sy,nx>500);
     v=turning<0?wingPixel:mix(v,wingPixel,256-turning/4);
    }
    if(snow&&ny>190&&ny<620&&nx>28&&nx<680)
     v=snow->paint(v,(sx+128)*1055/w-128,(sy+128)*1491/h-128);
    if(jointed&&greeting&&ny>90&&ny<505&&nx> -50&&nx<555){
     Pt p=arm.local((x*256+128)*1055/w-128,(y*256+128)*1491/h-128);
     v=greeting->paint(v,p.x,p.y);
    }
    row[i]=(v>>24)<5?0:v;
   }
  }
  if(lifeMesh&&jointed)lifeMesh->paint(dst,*this,arm);
  if(fx&&effects)stars(dst,pitch,totalH(),h,pad,*fx,now);
 }
};
