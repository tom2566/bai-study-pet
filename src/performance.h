#pragma once
// Extra scenes use full drawings for changes of posture. Registered facial
// and finger layers reuse only the parts of those drawings that actually move.
struct Artwork {
 const U* image;
 const U* lid;
 const U* mood;
 const U* page;
};
inline void twinkle(U* out,const Frame& f,int x,int y,int r,int power,U color=0xfffff6d6){
 if(power<=0)return;
 r=limit(r,2,36);
 for(int j=-r;j<=r;j++){
  int py=y+j;if(py<1||py>=f.totalH()-1)continue;
  for(int i=-r;i<=r;i++){
   int px=x+i;if(px<1||px>=f.pitch-1)continue;
   int a=i*j;if(a<0)a=-a;
   int q=r*r-i*i-j*j-a*17;
   if(q>0)sparkle(out[py*f.pitch+px],color,limit(q*power/(r*r),0,248));
  }
 }
}
inline int diamond(int x,int y,int w,int h){
 int dx=x<0?-x:x,dy=y<0?-y:y;
 return limit(small(w-dx,h-dy)*9,0,256);
}
inline U clean(U c){return (c>>24)<5?0:c;}
inline int linger(Q now,Q start,int ms){return start?int(small<Q>(now-start,ms)):ms;}
inline void closeAmbient(const Frame& f,U* dst,const ResponseMotion& fx,Q t){
 int k=int((t+1370)%7330);
 twinkle(dst,f,f.pad+f.w*75/100,f.pad+f.h*38/100,f.h/32,peak(k,1200)/5);
 stars(dst,f.pitch,f.totalH(),f.h,f.pad,fx,t);
}
inline void restAmbient(const Frame& f,U* dst,bool sleeping,const ResponseMotion& fx,Q t){
 int k=int(t%5980);
 twinkle(dst,f,f.pad+f.w*(sleeping?201:253)/1000,f.pad+f.h*(sleeping?735:899)/1000,
     f.w/53,peak(k,1480)/5);
 stars(dst,f.pitch,f.totalH(),f.h,f.pad,fx,t);
}
void paintClose(const Frame& f,U* dst,const Artwork& a,Pose pose,Q t,Q age,int closure,int flick,
                const ResponseMotion& fx,bool quiet,bool effects=true){
 int h=f.h,w=f.w;
 int gazeX=quiet?0:fx.lookX,gazeY=quiet?0:fx.lookY;
 TouchPose hit=quiet?TouchPose{}:fx.press.sample(t);
 int echo=quiet?0:fx.press.echo(t);
 int wink=quiet||hit.eyes||pose!=Idle?0:fx.wink(t);
 // Change direction only behind fully closed lids. Keep the glance brief.
 int beat=int(small<Q>(age,2500));
 bool glance=!quiet&&pose==Angry&&beat>=84&&beat<1524;
 if(!quiet&&pose==Angry){
  int at=beat<1100?beat:beat-1440;
  closure=big(closure,small(ease(at,71),ease(228-at,118))/4);
 }
 closure=big(closure,hit.eyes);
 int sexpr=quiet?256:ease(int(small<Q>(age,136)),136)/4;
 int breath=quiet?0:cycle(t,4250),swish=quiet?0:cycle(t+519,3950);
 int t0=int(small<Q>(age,900));
 int bounce=quiet?0:pose==Happy?peak(t0,530):pose==Angry?cycle(age,244)*(900-t0)/1850:0;
 int nest=quiet||pose!=Idle?0:fx.petting.nest(t);
 int nod=quiet?0:fx.settle+nest*2;
 int roll=quiet?0:cycle(t+742,7830)/55+fx.neckX/60+bounce/68+nest/38+hit.tilt/30;
 int curl=quiet?0:cycle(t+516,3350)+bounce-hit.dip/2;
 int tail=quiet?0:hit.tail*2+cycle(t+355,5820)+(flick>0?cycle(929-flick,438)*flick/520:0);
 int gx=gazeX*w/494,gy=gazeY*h/915;
 for(int j=0;j<f.totalH();j++){
  U* row=dst+j*f.pitch;
  int y=j-f.pad,ny=y*1000/h;
  int carry=limit(805-ny,0,218);
  int theta=roll*carry/218;
  int dx=(y-635*h/1000)*theta*256/1000
          -(((quiet?0:fx.neckX)*3+swish)*w/1600)*carry/218;
  int dy=(((quiet?0:fx.neckY)+breath-bounce+nod)*h/620+hit.dip*h/465)*carry/218;
  if(!quiet)dy+=fx.liftY*limit(ny-305,0,675)/675*h/440;
  int drag=quiet?0:fx.swing*(ny-610)/1000*w/220;
  int tip=curl*limit(255-ny,0,205)/205;
  int sway=tail*limit(425-ny,0,165)/165;
  int wing=swish*limit(ny-362,0,121)/121*limit(695-ny,0,96)/96;
  for(int i=0;i<f.pitch;i++){
   int x=i-f.pad,nx=f.normX[i],sx=(x*256)+dx-drag,sy=y*256-dy-theta*(x-w/2)*256/1000;
   if(tip&&nx>192&&nx<471)sx-=tip*limit(small(nx-192,471-nx),0,100)/100*w/467;
   if(sway&&nx>789)sy+=sway*limit(nx-789,0,109)/109*w/227;
   if(nx<143||nx>879){
    int struck=(nx<143?-1:1)==hit.side?hit.wing:-echo/4;
    int flex=struck*limit(ny-380,0,98)/98*limit(694-ny,0,92)/92;
    sy-=(wing+flex*2)*limit(big(143-nx,nx-879),0,136)/136*h/392;
   }
   bool face=ny>330&&ny<737&&nx>225&&nx<730;
   U v=face?f.detail(a.image,sx,sy):f.sample(a.image,sx,sy);
   if(face){
    int u=sx*1000/(w*256),z=sy*1000/(h*256);
    int left=u<464;
    int cx=u-(left?397:550),cy=z-(left?557:490)+cx*40/100;
    if(pose==Idle&&(gx||gy)&&closure<210){
     int mask=limit((1380-cx*cx-3*cy*cy)/2,0,256);
     if(mask)v=mix(v,f.detail(a.image,sx-gx,sy-gy),mask);
    }
    if(a.mood){
     int mask;
     if(pose==Happy){
      mask=diamond(u-476,z-495,190,109);
      if(z>550)mask=mask*limit(588-z,0,38)/38;
      // Brief laugh, then the familiar closed-mouth smile. The mouth
      // switches during the blink, without two sets of lip contours.
      if(!quiet&&beat>=126&&beat<530)mask=big(mask,diamond(u-509,z-632,86,66));
      mask=mask*sexpr/256;
     }else{
      int brow=diamond(cx,cy+54,74,33)*sexpr/256;
      int mouth=beat>=76||quiet?diamond(u-516,z-623,86,55):0;
      mask=big(mouth,big(brow,glance?diamond(cx,cy+6,96,76):0));
     }
     if(mask)v=mix(v,f.detail(a.mood,sx,sy),mask);
    }
    // A short warm flush on the cheeks only. Exclude hair, lashes and clothing.
    if(hit.warmth&&cy>30&&cy<126&&int(v>>16&255)>int(v&255)&&v>>24==255){
     int a=cx+(left?17:-19),b=cy-76;
     int blush=limit(4150-a*a-b*b*2,0,4150)*hit.warmth/124000;
     sparkle(v,0xffff849f,blush);
    }
    int shut=wink?(left?wink:0):closure;
    if(!quiet&&pose==Happy)shut=big(shut,small(ease(int(small<Q>(age,900)),135),ease(760-int(small<Q>(age,900)),190))/4);
    if(shut&&a.lid){
     int mask=diamond(cx,cy,85,62);
     if(mask){
      int dx=sx*1254/(256*w)-(left?495:690);
      int dy=sy*1254/(256*h)-(left?699:612)+dx*4/10;
      v=f.shutter(v,a.lid,sx,sy,shut,mask,dx,dy,!left,true,false);
     }
    }
   }
   row[i]=clean(v);
  }
 }
 if(!quiet&&effects)closeAmbient(f,dst,fx,t);
}
void paintRest(const Frame& f,U* dst,const Artwork& a,bool sleeping,Q t,int turn,int closure,const ResponseMotion& fx,bool quiet,bool effects=true){
 int w=f.w,h=f.h;
 int breath=quiet?0:cycle(t,sleeping?5420:3920);
 int breeze=quiet?0:cycle(t+630,7470);
 // A few quick blinks between turns. The hand moves before her eyes lift.
 // Swap hand silhouettes on a single exposure. Cross-fading fingers creates extra digits.
 int pinch=!quiet&&turn>=90&&turn<415?256:0;
 int paper=!quiet&&turn>=415&&turn<850?256:0;
 int gaze=quiet?0:small(ease(turn-338,145),ease(1740-turn,280))/4;
 int blink=big(quiet?0:closure,quiet?0:peak(turn-82,322)/4);
 for(int j=0;j<f.totalH();j++){
  int y=j-f.pad,ny=y*1000/h;
  int rise=breath*limit(784-ny,0,455)/455*h/332;
  int lock=breeze*limit(243-ny,0,217)/217*h/429;
  int tilt=(gaze-breath/16)*limit(690-ny,0,454)/454*h/114;
  int hang=quiet?0:fx.swing*(ny-320)/1100*w/305;
  for(int i=0;i<f.pitch;i++){
   int x=i-f.pad,nx=f.normX[i];
   int sx=x*256-hang,sy=y*256;
   sy+=rise*limit(770-nx,0,530)/530;
   if(nx<487){
    sy+=tilt*limit(487-nx,0,184)/184;
    if(nx<230)sx-=lock*limit(230-nx,0,104)/104;
   }else sy+=lock*limit(nx-487,0,241)/241;
   U v=f.sample(a.image,sx,sy);
   if(!sleeping&&!quiet){
    if(ny>530&&ny<920&&nx<490){
     int mask=diamond(nx-239,ny-726,223,182);
     if(pinch&&a.lid)v=mix(v,f.sample(a.lid,sx,sy),mask*pinch/256);
     if(paper&&a.page)v=mix(v,f.sample(a.page,sx,sy),mask*paper/256);
    }
    if(nx>139&&nx<352&&ny>219&&ny<562){
     int mask=diamond(nx-248,ny-397,98,128);
     if(gaze&&a.page)v=mix(v,f.sample(a.page,sx,sy),mask*gaze/256);
     if(blink&&a.lid)v=mix(v,f.sample(a.lid,sx,sy),mask*blink/256);
    }
   }
   dst[j*f.pitch+i]=clean(v);
  }
 }
 if(!quiet&&effects)restAmbient(f,dst,sleeping,fx,t);
}
// Local light on contact. Two broken arcs and a handful of tapered glints.
// Only the small area around the hit is visited. The ripple does not change
// transparent pixels, so it never turns an empty area into a hit target.
void contactLight(const Frame& f,U* dst,const Contact& p,Q time){
 int age=p.elapsed(time),out=p.up?int(time-p.up):0;
 int x=f.pad+f.w*p.x/1000,y=f.pad+f.h*p.y/1000;
 bool cold=p.spot==Wing||p.spot==Horn;
 U hue=cold?0xff9cefff:p.spot==Tail?0xffffdc9c:0xffffc8e4;
 int fade=p.up?ease(310-out,310):1024;
 int wave=age<320?ease(age,320):1024;
 int radius=limit(f.h*(46+wave*28/1024)/1000,10,68);
 int R=radius*radius;
 int ring=R*(134+wave*3/4)/1024;
 int strength=(p.up?76:56+cycle(time,1590)/65)*fade/1024;
 if(fade){
  for(int j=big(1,y-radius);j<=small(f.totalH()-2,y+radius);j++){
   int v=j-y;
   for(int i=big(1,x-radius);i<=small(f.pitch-2,x+radius);i++){
    U& c=dst[j*f.pitch+i];if(c>>24<245)continue;
    int u=i-x,d=u*u+v*v;if(d>R)continue;
    int delta=d>ring?d-ring:ring-d;
    int soft=(R-d)*256/R;
    int a=soft*soft*strength/65536;
    int broken=limit((u*v+R/5)*8/R,0,2);
    int crest=limit(86-delta*6/radius,0,86);
    int k=crest*broken*fade/2048;
    sparkle(c,hue,a);if(k)sparkle(c,0xfffffafc,k);
   }
  }
 }
 if(!p.up&&age>1000&&p.spot!=Head)return;
 // Each particle has its own launch delay and settles according to gravity.
 const int vx[]={-73,45,-34,85,24,-52};
 const int vy[]={-56,-95,-128,-28,-47,-30};
 for(int i=0;i<(p.up?6:3);++i){
  int t=p.up?out-26*i:age-105*i;
  if(!p.up&&p.cuddle)t=(t+1810)%1810;
  if(t<0||t>=702)continue;
  int s=1024-(702-t)*(702-t)/482;
  int dx=vx[i]*(cold?117:99)/100;
  int dy=vy[i]+(cold?10:0);
  int px=x+dx*s*f.h/1024000;
  int py=y+(dy*s+t*t/15)*f.h/1024000;
  int power=small(ease(t,106),ease(702-t,502))/5;
  int r=limit((i%3==0?27:15)*f.h/1000,3,24);
  int edge=small(small(px,py),small(f.pitch-px,f.totalH()-py));
  power=power*limit(edge,0,r)/r;
  twinkle(dst,f,px,py,r,power,i%2?0xfffff3d9:hue);
  twinkle(dst,f,px,py,big(2,r/2),power,0xffffffff);
 }
}
// A pair of articulated wings behind a single stable body. The far wing
// trails slightly. Fixed-point inverse rotation keeps each layer to one sample.
struct Hinge {
 int x,y,co,sn;
 void set(int w,int rootX,int rootY,int angle,int size){
  x=rootX*w*256/627;y=rootY*w*256/627;
  int t2=angle*angle/1024,t4=t2*t2/1024;
  co=(1024-t2/2+t4/24-t4*t2/737280)*1024/size;
  sn=angle*(1024-t2/6+t4/120)/size;
 }
 U sample(const Frame& f,const U* wing,int u,int v,bool far)const{
  int dx=far?x-u:u-x,dy=v-y;
  return f.sample(wing,f.w*322*256/627+(co*dx+sn*dy)/1024,
                       f.w*236*256/627+(co*dy-sn*dx)/1024);
 }
};
inline U behind(U top,U under){
 if(!top)return under;
 if(!under)return top;
 return overPM(top,under);
}
inline void flightAmbient(const Frame& f,U* dst,const FlightPose& p,Q age){
 int w=f.w;
 for(int n=0;n<5;n++){
  int phase=int((age+91*n)%530),k=peak(phase,530);
  int x=limit(620+phase*2/3+n*12,0,996),y=554+(n*71)%187-phase/6;
  twinkle(dst,f,f.pad+w*(p.mirror?1000-x:x)/1000,f.pad+w*y/1000,w/(39+n*4),k/5,n%2?0xffefddff:0xffffedcd);
 }
}
#include "flight_rig.h"
// The same inverse transform used by the flying painter establishes the
// local face anchor. Bank, mirror, fitted sprite width and joint flex are
// all included, rather than guessing from the layer window's centroid.
inline Pt flightFaceAnchor(const Frame& f,const FlightPose& p,Q poseAge,Q flapAge){
 FlightRig rig{};rig.start(f.w,poseAge,flapAge);
 Pt a=rig.anchor(190,223);int mid=f.w/2;
 int bank=p.bank,scale=limit(p.scale,590,1030);
 int co=(1024-bank*bank/2048)*256/scale,sn=bank*256/scale;
 int dx=a.x-mid*256,dy=a.y-mid*256,den=co*co+sn*sn;
 int x=int((L(co)*dx-L(sn)*dy)/den),y=int((L(sn)*dx+L(co)*dy)/den);
 return {f.pad+mid+(p.mirror?-x:x),f.pad+mid+y};
}
void paintFlight(const Frame& f,U* dst,const U* cell,const FlightPose& p,Q age,bool effects=true,Q poseAge=~0ULL){
 if(poseAge==~0ULL)poseAge=age;
 int w=f.w,mid=w/2;
 int bank=p.bank,scale=limit(p.scale,590,1030);
 int co=(1024-bank*bank/2048)*256/scale,sn=bank*256/scale;
 const U* wing=cell+w*w;const U* lids=wing+w*w;
 FlightRig rig{};rig.start(w,poseAge,age);
 Hinge nearWing,farWing;
 nearWing.set(w,287,245,34+p.stroke*1060/1024,1000);
 int phase=int((age+568-26)%568);
 int trail=(phase<228?ease(phase,228):ease(568-phase,340))*p.wingAmplitude/1024;
 farWing.set(w,172,236,108+trail*930/1024,540);
 Pt near=rig.anchor(287,245),far=rig.anchor(172,236);
 nearWing.x=near.x;nearWing.y=near.y;farWing.x=far.x;farWing.y=far.y;
 int sweep=cycle(age+140,1136);
 for(int j=0;j<f.totalH();j++){
  int y=j-f.pad-mid;
  for(int i=0;i<f.pitch;i++){
   int x=i-f.pad-mid;if(p.mirror)x=-x;
   int sx=mid*256+co*x+sn*y,sy=mid*256+co*y-sn*x;
   // Tip of the tail trails the bank. Keep the hand and the cuff stationary.
   int offset=sx>w*200?limit((sx-w*200)/w,0,56):0;
   int tx=sx,ty=sy;rig.map(tx,ty);
   ty+=(sweep*offset/1024)*w/24;
   U body=f.sample(cell,tx,ty);body=rig.blink(f,body,lids,tx,ty);
   if((body>>24)<255){
    if(sx>w*99)body=behind(body,nearWing.sample(f,wing,sx,sy,false));
    if(sx<w*94)body=behind(body,farWing.sample(f,wing,sx,sy,true));
   }
   dst[j*f.pitch+i]=clean(body);
  }
 }
 if(effects)flightAmbient(f,dst,p,age);
}
inline void smoothChange(U* current,const U* previous,int n,int amount){
 if(amount>=256||!previous)return;
 for(int i=0;i<n;i++)current[i]=mix(previous[i],current[i],amount);
}

// The first half of each orbit passes behind opaque hair and wings.
// Four-point highlights are composited with the same alpha rules as the sprite.
void skyRibbon(const Frame& f,U* out,int age,bool reward,Stage view){
 if(age>=2400)return;
 int cy=view==WindowSeat?480:285;
 for(int i=0;i<18;++i){
  int t=age-i*23;if(t<0||t>=1940)continue;
  int phase=1410*ease(t,1940)/1024+173;
  int x=cycle(phase,1100)*425/1024;
  int y=cycle(phase+275,1100)*120/1024-x/4;
  int px=f.pad+(500+x)*f.w/1000,py=f.pad+(cy+y)*f.h/1000;
  if(px<=0||py<=0||px>=f.pitch-1||py>=f.totalH()-1)continue;
  int a=small(245,small(t,1940-t)*2)*(18-i)/18;
  if(y+x/4<0)a=a*(255-int(out[py*f.pitch+px]>>24))/255;
  int radius=big(2,f.w*(i?9:34)/1000);
  twinkle(out,f,px,py,radius,a,reward?0xffffd581:0xffc9f6ff);
  if(i==0)twinkle(out,f,px,py,radius/2,a,0xffffffff);
 }
 for(int i=0;i<7;++i){
  int t=age-1120-i*83;if(t<=0||t>=760)continue;
  int x=103+132*i,y=(view==WindowSeat?348:224)+(i%3)*43-106*ease(t,760)/1024;
  twinkle(out,f,f.pad+x*f.w/1000,f.pad+y*f.h/1000,big(3,f.w/43),peak(t,760)/5,reward?0xffffda98:0xffe7e6ff);
 }
}

// A pearl-lit sphere, eclipsing the far arc. The near arc and its small
// satellite pass over the surface. Coordinates are local to the ring.
inline int magnitude(int x){return x<0?-x:x;}
inline void tinyWorld(U& p,int u,int v,int scale,int light,int moonX,int moonY){
 int rr=(u*u+v*v)/1024,ring=(u*u+v*v*13)/1024;
 int stroke=limit(144+(114-magnitude(ring-870))*scale/16,0,255);
 int hair=limit(115+(53-magnitude(ring-1260))*scale/17,0,208);
 if(v<0)sparkle(p,0xffffceb0,stroke*light/1024);
 if(rr<500){
  int shade=limit(86+(u+v)/4+rr/5,0,256);
  U indigo=mix(0xffc3ffff,0xff5725ac,shade);
  int band=limit(92-magnitude(v+rr/4-43)/2,0,88);
  indigo=mix(indigo,0xffffd5fa,band);
  int cloud=limit(42-magnitude(v+rr/7+144)/3,0,42)+limit(36-magnitude(v-rr/8-124)/4,0,36);
  indigo=mix(indigo,0xffc2f2ff,cloud);
  int spec=limit(160-((u+184)*(u+184)+(v+180)*(v+180))/206,0,105);
  indigo=mix(indigo,0xfff3ffff,spec);
  U surface=mix(indigo,0xffaff5ff,limit((rr-212)*2,0,238));
  int edge=limit(132+(354-rr)*scale/4,0,255);
  sparkle(p,surface,edge*light/1024);
 }
 if(v>=0)sparkle(p,mix(0xffffb659,0xfffffae4,limit(300-u/2,0,256)),stroke*light/1024);
 sparkle(p,0xffffdf98,hair*light/1024);
 int dx=u-moonX,dy=v-moonY;
 int sat=limit(137+(16-(dx*dx+dy*dy)/1024)*scale,0,255);
 if(moonY>=0||rr>=354)sparkle(p,0xfffff9ce,sat*light/1024);
}
// Project the two wing pairs around their shared thorax. The lower pair
// leads the opening stroke. Coverage is in screen pixels at each size.
inline void amberWing(U& p,int x,int y,int scale,int light,int span,int fan){
 if(magnitude(x)>1250||magnitude(y)>1260)return;
 int u=magnitude(x)*1024/span;
 int v=y+u*2/3;
 int a=u-520,b=v+120;
 int upper=1024-a*a/294-b*b/151;
 a=magnitude(x)*1024/fan-405;b=y-337;
 int lower=1024-a*a/126-b*b/110;
 // Tapered tails and a scalloped edge on the lower wings.
 int tip=big(magnitude(a-(y-499)/3-94)*4,magnitude(y-643));
 lower=big(lower,(241-tip)*3);
 int edge=big(lower,upper);
 int alpha=limit(135+edge*scale/12,0,255);
 int vein=upper>lower?small(magnitude(v),magnitude(v+u/3)):magnitude(y-u);
 int spot=(a*a+(b-72)*(b-72))/128;
 int shine=limit(270-magnitude(edge-302)*2,0,190);
 U amber=mix(0xffcd4865,0xffffb039,limit(edge*2,0,256));
 amber=mix(amber,0xfffffac2,big(shine,limit(260-vein,0,226)));
 if(upper>lower){
  if(u>744&&magnitude(v+218)<88)amber=0xfffffbee;
  if(u>881&&magnitude(v-25)<49)amber=0xffffeca9;
 }else if(spot<150)amber=mix(0xff9f4260,0xfffff2aa,limit(345-spot*3,0,256));
 sparkle(p,amber,alpha*light/1024);
 int stem=big(magnitude(x)-47,magnitude(y)-344);
 if(y< -220&&y> -529)stem=small(stem,magnitude(magnitude(x)+(y+248)/2)-18);
 sparkle(p,0xff823459,limit(128-stem*scale/4,0,255)*light/1024);
}

#include "lumina.h"

// A sixfold ice crystal. Draw distances to thin branches in fixed point,
// including subpixel coverage at 160 px. Only visit its local bounding box.
void crystal(const Frame& f,U* out,int t,Q clock,int look){
 GiftPath path=GiftPath::at(t,clock);
 giftWake(out,f,t,clock,look,path);
 int bloom=path.light;if(!bloom)return;
 int x=f.pad+(path.x*f.w/1055+128)/256;
 int y=f.pad+(path.y*f.h/1491+128)/256;
 int r=big(3,(path.r*f.h/1491+128)/256);
 bool world=look==Star,amber=look==Homewear;
 int tilt=world?-374+cycle(clock,2560)/10:amber?cycle(clock,1100)/4:cycle(clock,4150)/2;
 int c,s;SnowPose::rotation(tilt,c,s);
 int moonX=cycle(clock,1480)*11/10,moonY=cycle(clock+370,1480)*3/10;
 int span=829+cycle(clock,362)/3,fan=785+cycle(clock+48,362)/4;
 if(amber){x+=cycle(clock,975)*r/3600;y+=cycle(clock+77,418)*r/8000;}
 U halo=amber?0xffffb775:world?0xff8887fa:0xffb9dcff;
 giftLighting(out,f,path,amber?0xffffbd6e:world?0xffa2c7ff:0xffbfdfff);
 int R=2*r;
 for(int j=-R;j<=R;j++){
  if(y+j<1||y+j>=f.totalH()-1)continue;
  for(int i=-R;i<=R;i++){
   if(x+i<1||x+i>=f.pitch-1)continue;
   int d=R*R-i*i-j*j;if(d<=0)continue;
   U& p=out[(y+j)*f.pitch+x+i];
   int a=d*256/(R*R);
   sparkle(p,halo,a*a/1100*bloom/1024);
   int u=(i*c+j*s)/r,v=(j*c-i*s)/r;
   if(world){tinyWorld(p,u,v,r,bloom,moonX,moonY);continue;}
   if(amber){amberWing(p,u,v,r,bloom,span,fan);continue;}
   u=u<0?-u:u;v=v<0?-v:v;
   if(v*1774>u*1024){
    int b=(u*887-v*512)/1024;
    u=(512*u+887*v)/1024;v=b<0?-b:b;
   }
   int dist=big(v,u-988);
   int arm=u-527-v;
   dist=small(dist,big((arm<0?-arm:arm)*7/10,v-231));
   int core=u*9/10+v/2-294;
   dist=small(dist,core<0?-core:core);
   int k=limit(136+(47-dist)*r/4,0,255);
   if(k)sparkle(p,0xffedffff,k*bloom/1024);
  }
 }
 // Fine glints at the centre and on the leading edge of the gift.
 if(world)giftGlint(out,f,x*256-r*78,y*256-r*83,big(220,r*92),bloom/6,0xffffffff,true);
 else giftGlint(out,f,x*256,y*256,big(200,r*104),bloom/5,0xffffffff,true);
}
