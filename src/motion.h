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
inline U mix(U a,U b,int weight){
 U lo=(((a&0xff00ff)*(256-weight)+(b&0xff00ff)*weight)>>8)&0xff00ff;
 U hi=(((a>>8&0xff00ff)*(256-weight)+(b>>8&0xff00ff)*weight))&0xff00ff00;
 return lo|hi;
}
inline int wave(Q ms,int period){
 int x=int(ms%period)*4096/period;
 if(x>2048)x=4096-x;
 return x*(3072-x)/1024*x/1024-2048;
}
// Smooth signed cycle, amplitude 1024.
inline int cycle(Q ms,int period){return wave(ms,period)/2;}
#include "animation.h"
#include "direction.h"
struct Frame {
 int w,h,pad,pitch;
 int normX[1664];
 void fit(Stage kind,int height,int widthLimit){
  setup(height);
  if(kind==Seated)return;
  int span=kind==Daybed?h*126/100:kind==Airborne?h*88/100:h;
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
  if(q==256)return mix(open,sample(shut,x,y),mask);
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
  return a?mix(open,sample(shut,x,yy),a):open;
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
 void draw(U* dst,const U* image,const U* blink,Pose state,Q now,int closure,Q age,int flick,const ResponseMotion* fx=nullptr,int suit=0)const{
  int gx=fx&&state==Idle?fx->lookX:0,gy=fx&&state==Idle?fx->lookY:0;
  int headX=fx&&state==Idle?fx->neckX:0,headY=fx&&state==Idle?fx->neckY:0;
  int swing=fx?fx->swing:0,wink=fx&&state==Idle?fx->wink(now):0;
  if(wink)closure=0;
  int nest=fx&&state==Idle?fx->petting.nest(now):0;
  const int breath=cycle(now,state==Sleep?5500:3900);
  const int lift=(breath+cycle(now+835,7270)/3)*h/(state==Sleep?690:485);
  int tip=cycle(now+350,8500)/78+headX/66; // milliradians about the neck
  if(state==Read)tip+=cycle(now,5300)/52;
  if(state==Angry)tip-=22;
  if(state==Happy)tip+=23;
  tip+=nest/29;
  int drift=cycle(now+1111,3750)+cycle(now+378,6160)/4;
  int roll=cycle(now+908,6550);
  int hair=cycle(now+2310,4150)+headX/2;
  int swoop=peak(int((now+1570)%13300),1900);
  if(flick>0)swoop=big(swoop,peak(flick,820));
  int spring=0,sway=0;
  if(age<650){
   int atten=650-(int)age;
   if(state==Happy)spring=(cycle(age+195,390)-1024)*atten/650*h/490;
   if(state==Angry)sway=cycle(age+45,180)*atten/650*h/520;
  }
  const int wag=cycle(now+512,4900)+(flick>0?cycle(now,650)*flick/450:0);
  const int flap=cycle(now+150,5400)+swoop*2;
  // Cup and fingers move together. A sip has a lift, a brief hold and
  // a slower descent. No separate displacement on the rim or fingertips.
  int drink=int(age%8250);
  int sip=small(ease(drink-450,1050),ease(3560-drink,1480));
  const int elbow=cycle(now+780,3150)/3+sip*2;
  for(int j=0;j<totalH();++j){
   int y=j-pad,ny=y*1000/h;
   U* row=dst+j*pitch;
   if(y>=h){
    for(int i=0;i<pitch;i++)row[i]=0;
    continue;
   }
   if(ny>=744&&!swing){
    for(int x=0;x<pad;x++)row[x]=row[pitch-x-1]=0;
    for(int x=0;x<w;x++){U v=image[y*w+x];row[x+pad]=(v>>24)<13?0:v;}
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
   int wing=limit(482-ny,0,68)*limit(ny-205,0,61)/80;
   int bend=tip*limit(405-ny,0,150)/150;
   int curl=hair*limit(140-ny,0,120)/120;
   int arc=bend*(y-h*29/100)*256/1000;
   int fringe=limit(ny-107,0,77)*limit(286-ny,0,102)/77;
   int strand=(hair+roll/3)*fringe/102;
   int ribbon=drift*limit(ny-180,0,125)/125*limit(440-ny,0,90)/90;
   int lock=(drift+roll/2)*limit(ny-210,0,140)/140*limit(618-ny,0,160)/160;
   int tail=limit(ny-410,0,36)*limit(744-ny,0,152)/36;
   for(int i=0;i<pitch;i++){
    int x=i-pad,nx=normX[i];
    int sx=x*256-lean+arc,sy=y*256-rise-bend*(x-w/2)*256/1000;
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
    if(wing>0&&!isTail&&(nx<241||nx>766)){
     int amount=limit(nx<241?241-nx:nx-766,0,214);
     int rot=(flap*amount/214)*wing/52;
     // Taper at the seam where the wing passes behind the tail.
     if(nx>766)rot=rot*limit(412+(nx-760)*40/100-ny,0,42)/42;
     sy+=rot*h/258;
     sx+=(nx<241?1:-1)*rot*h/480;
    }else if(tail>0&&isTail){
     int weight=limit(nx-762,0,145);
     int rot=wag*weight/145*tail/152;
     rot=rot*limit(ny-412-(nx-760)*40/100,0,40)/40;
     sx+=rot*h/360;sy-=rot*h/226;
    }
    if(state==Coffee&&ny>233&&ny<443&&nx>204&&nx<695){
     int t=limit(443-ny,0,89)*limit(ny-233,0,32)/89;
     sy+=elbow*limit(small(nx-204,695-nx),0,85)/85*t/32*h/640;
    }
    U v;
    if(sx==x*256&&sy==y*256)
     v=(x>=0&&x<w&&y>=0&&y<h)?image[y*w+x]:0;
    else v=sample(image,sx,sy);
    if((state==Idle||((state==Read||state==Coffee)&&closure))&&nx>346&&nx<571&&ny>138&&ny<280){
     if((gx||gy)&&closure<232){
      // Shift the iris inside the aperture. Feather before the eyelash contour.
      int tx=sx*1055/(256*w),ty=sy*1491/(256*h);
      int u=tx-(tx<480?439:529),v0=ty-(tx<480?330:289)+u*38/100;
      int influence=limit((676-u*u-v0*v0*3)*3/4,0,256);
      if(influence){
       int ex=gx*5*h/5964,ey=gy*3*h/5964;
       v=mix(v,sample(image,sx-ex,sy-ey),influence);
      }
     }
     int eyeClosed=wink&&sx<w*116?wink:closure;
     if(eyeClosed&&blink)v=closeAt(v,blink,sx,sy,eyeClosed,state,suit);
    }
    row[i]=(v>>24)<13?0:v;
   }
  }
  if(fx)stars(dst,pitch,totalH(),h,pad,*fx,now);
 }
};
