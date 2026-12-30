#pragma once
// Included inside moon. P25 has its own holding pose, independent of the
// flight clock. All pivots and masks use the original portrait's coordinates.
#include "star_layers.h"
struct Offering {
 float t,eyes,tilt,lean,elbow,wrist,open,trail,delight,close,thanks,breath,gx,gy;
 float legs,follow,heart,fold,curl,shy,check,skip,glance,drawBack;
 silk::Arm left;
 silk::Gait gait;
 void perform(float age,float reply,float pause,float linger){
  // Her eyes find the gift first. A brief weight shift separates noticing
  // the visitor from offering the star. Lift the other arm to her heart.
  check=envelope(age,80,391,509,838);
  glance=envelope(age,285,493,567,754);
  gx+=( -.97f-gx)*glance;
  gy+=( .62f-gy)*glance;
  shy=envelope(reply,55,395,662,1180);
  skip=envelope(reply,0,241,284,617)-.49f*envelope(reply,302,634,738,1190);
  float lift=fade(age,165,1035);
  drawBack=pause;
  heart=big(lift,linger*.92f);
  fold=big(fade(age,357,1251),.86f*linger);
  curl=big(fade(age,550,1350),.80f*linger);
  tilt-=.35f*check+.64f*pause;
  lean-=.25f*check;
  float heel=envelope(reply,116,420,548,1032);
  gait.pose(t,legs,follow,skip,heel);
  left.pose(body({718,716}),heart,fold,curl,shy,breath);
 }
 void pose(float clock,float age,float reply,float x,float y){
  t=clock;gx=x;gy=y;
  eyes=fade(age,0,160);tilt=fade(age,95,490);lean=fade(age,210,840);
  elbow=fade(age,310,1030);wrist=fade(age,490,1210);open=fade(age,685,1350);
  trail=fade(age,530,1470);
  legs=fade(age,405,1170);follow=fade(age,652,1470);
  // Settle the wrist a beat after the elbow, before holding it still.
  elbow+=.055f*envelope(age,810,1050,1080,1300);
  wrist+=.086f*envelope(age,940,1190,1200,1450);
  delight=envelope(reply,60,310,760,1290);
  close=envelope(reply,0,220,530,1110);
  thanks=envelope(reply,100,430,470,1040);
  breath=osc(t,3790);
 }
 V body(V p)const{
  float x=p.x,y=p.y;
  float upper=1-fade(y,407,827);
  float skull=(1-fade(y,324,473))*fade(x,255,381)*(1-fade(x,702,910));
  float locks=fade(x,671,917)*envelope(y,211,429,794,962);
  float edge=fade(y,735,1208);
  V d=V{-59*lean+9*thanks-4*breath,8*breath+16*lean+24*thanks}*upper;
  d=d+V{22*check-23*skip+15*drawBack,26*check-64*skip+9*drawBack}*upper;
  d=d+swing(p,{551,361},.32f-.31f*tilt+.195f*thanks-.09f*skip+.096f*gx+.022f*breath)*skull;
  d=d+V{11*gx,9*gy}*skull;
  d=d+V{25*(lean-trail)+14*osc(t-y*.67f,2930),22*osc(t-x*.8f-y*.71f,3280)-28*trail+11*thanks}*locks;
  d=d+V{8*osc(t-.9f*x,3220),9*osc(t-x*.81f,2570)-13*trail}*edge;
  float sleeve=(1-fade(x,308,482))*envelope(y,377,511,623,700);
  d=d+V{11-41*elbow+14*check,-32*elbow-23*fade(elbow,.05f,.41f)*(1-fade(elbow,.41f,.95f))}*sleeve;
  return p+d;
 }
 V arm(V p,V origin)const{
  // Forward kinematics. The cuff turns with the forearm, not the fingers.
  V joint={314,567},hinge={219,426},knuckle={134,398};
  float bend=.666f-.946f*elbow+.112f*close+.04f*osc(t-290,3790);
  float roll=.18f-.235f*wrist+.21f*close+.033f*breath;
  V q=p;
  float digits=(1-fade(p.x,105,154))*fade(p.y,350,384);
  q=q+swing(p,knuckle,.235f*(1-open)+.275f*close)*digits;
  float palm=(1-fade(p.x+.78f*(p.y-426),187,243));
  q=q+swing(q,hinge,roll-bend)*palm;
  V delta=turn(q-joint,bend)-(p-joint);
  float attach=fade(p.x,314,398)*fade(p.y,477,550);
  V free=origin+(p-joint)+delta;
  return attach>0?free+(body(p)-free)*attach:free;
 }
 V wing(V uv,int side)const{
  float s=fade(uv.x,80,1200),flow=osc(t-430*s,4200);
  V root=body({side>0?645.f:470.f,504});
  float spread=side>0?.45f+.16f*trail:.45f+.12f*trail;
  float angle=-.19f*skip+.132f*drawBack+(side>0?.42f-.61f*trail:.91f-.08f*trail)+.067f*flow+.077f*thanks;
  V d={(uv.x-98)*spread,(uv.y-591)*(.44f+.09f*trail)};
  d=turn(d,angle);d.x*=side;
  return root+d;
 }
 V tail(V uv)const{
  float s=fade(uv.x,60,1170)+.55f*(1-fade(uv.y,700,1060))*fade(uv.x,575,900);
  V d=turn({(uv.x-95)*.61f,(uv.y-973)*.76f},.062f*osc(t-s*788,3650)-.09f*follow+.038f*thanks);
  return body({631,819})+d+V{32*osc(t-s*773,3610)+21,35*osc(t-s*1000,3650)+17}*s;
 }
};
// The cut follows the diagonal silk fold. Allow overlap inside the elbow,
// but keep the hair and cuff on different surfaces.
inline bool separateSleeve(Texture& tex,Texture& part,int div){
 part.w=424/div;part.h=384/div;part.ratio=tex.ratio;
 part.p=(U*)alloc(Q(part.w)*part.h*4);if(!part.p)return false;
 for(int j=0;j<part.h;j++)for(int i=0;i<part.w;i++){
  float x=(i+.5f)*div,y=304+(j+.5f)*div;
  float seam=y<490?320: y<512?320+(y-490)*1.35f:
             y<563?350+(y-512)*.54f:y<605?378-(y-563)*.38f:362-(y-605)*.35f;
  float cut=seam-x;
  U& pixel=tex.p[(304/div+j)*tex.w+i];
  part.p[j*part.w+i]=mix(0,pixel,int(256*fade(cut,-8,0)));
  if(cut>0&&y<681){
   if(y>488&&y<641&&cut<51){
    int k=small(tex.w-1,int((seam+cut*.61f)/div));
    pixel=mix(0,tex.p[(304/div+j)*tex.w+k],int(256*(1-fade(cut,36,51))*(1-fade(y,614,641))));
   }else pixel=0;
  }
 }
 return true;
}

// Stable hit targets and a reversible clock. Withdraw along the same joint
// path if interrupted. A received star cannot fire again until the pointer
// has left. Navigation, dragging and disabled tracking never fake a receipt.
struct Invitation {
 float age,speed,pause,linger,hesitate;
 Q contact,manual,inhibit;
 bool near,latched;
 void reset(){*this={};}
 bool active(Q time)const{
  return linger>0||pause>0||(age>0&&age<1480)||(contact&&time-contact<2130);
 }
 float reply(Q time)const{return contact&&time-contact<2130?float(time-contact):-1000.f;}
 void cancel(Q time){near=false;manual=0;inhibit=time+540;}
 void advance(float dt,Q time,bool inside,bool held){
  if(held)return;
  if(!inside)latched=false;
  if(near&&!inside&&!latched&&time>=inhibit&&age>290){
   pause=132;
  }
  if(inside||latched||time<inhibit)pause=0;
  near=inside;
  float interest=fade(age,165,1035);
  float goalH=pause>0?interest:0.f;
  hesitate+=(goalH-hesitate)*dt/(pause>0?102+dt:243+dt);
  if(hesitate<.003f)hesitate=0;
  if(pause>0){pause=big(0.f,pause-dt);speed=0;return;}
  if(!inside&&!latched&&time>=inhibit&&time>=manual)linger=big(linger,interest);

  linger=big(0.f,linger-dt/(inside?365.f:1370.f));
  bool accept=contact&&time-contact<845;
  bool advance=accept||((time<manual||(inside&&!latched))&&time>=inhibit);
  float goal=advance?1.08f:-1.29f;
  speed+=(goal-speed)*dt/(46+dt);
  age=limit(age+speed*dt,0.f,1480.f);
  if(age==0||age==1480)speed=0;
 }
 void receive(Q time){
  if(time<inhibit||latched)return;
  contact=time;manual=0;latched=true;inhibit=time+2200;
 }
};
inline float magnitude(float x){return x<0?-x:x;}
struct Gift {
 bool enabled;
 Texture sleeve;
 silk::Layers layers;
 Invitation motion;
 // Immutable sample bank for gaze, lashes and mouth; no resampling feedback.
 U face[184*136];
 bool prepare(Texture& portrait,int div){
  if(!layers.prepare(portrait,div)||!separateSleeve(portrait,sleeve,div))return false;
  for(int j=0;j<136/div;++j)for(int i=0;i<184/div;++i)
   face[j*184+i]=portrait.p[(192/div+j)*portrait.w+436/div+i];
  return true;
 }
 void expression(Texture& tex,int d,const Offering& o,float blink){
  float joy=o.delight,smileBlink=fade(joy,.27f,.8f);
  for(int j=0;j<136/d;++j)for(int i=0;i<184/d;++i){
   float x=436+(i+.5f)*d,y=192+(j+.5f)*d;
   U pixel=face[j*184+i];
   bool left=x<527;
   float dx=x-(left?488:564),v=y-(left?269.f:231.f)+dx*.49f;
   float u=dx/27,eye=u*u+v*v/220;
   // Register the upper eyelash before blending into the painted lid.
   // Shift the two samples in opposite directions to avoid a grey eye
   // between open and closed poses. Lock the corners and hair.
   float arcLength=(12.f-3*u*u)*(1-fade(u*u,.37f,1.20f));
   float lid=arcLength*fade(v,-24,-8)*(1-fade(v,2,12));
   if(eye<1.56f){
    float iris=(1-fade((dx*dx+v*v)/258,.22f,1.06f))*fade(v,-9,0)*(1-fade(v,7,13));
    float xx=limit(i-5.5f*o.gx*iris/d,0.f,184.f/d-1.01f);
    float yy=limit(j-(3.1f*o.gy*iris+lid*blink*smileBlink)/d,0.f,136.f/d-1.01f);
    int k=int((xx-int(xx))*256);
    const U* a=face+int(yy)*184+int(xx);
    pixel=mix(mix(a[0],a[1],k),mix(a[184],a[185],k),int((yy-int(yy))*256));
    // An extra catchlight as she notices the pointer, below the dark lid.
    float hx=dx-4.f*o.gx+2,hy=v-2.2f*o.gy+2;
    pixel=mix(pixel,0xfffff8ea,int(202*o.eyes*(1-fade(hx*hx+hy*hy,1,10))));
    float arc=4-5*u*u+joy*(10*u*u-6);
    float narrow=magnitude(v-arc);
    float outer=left?-u:u;
    float width=(2.6f+outer*.77f)*(1-.84f*fade(magnitude(u),.71f,1.24f));
    if(outer>.60f&&outer<1.18f){
     float flick=magnitude(v-arc+(outer-.60f)*11);
     narrow=small(narrow,flick+.95f);
    }
    U skin=mix(0xffffdbda,0xffffb3bb,int(65*fade(v,-6,9)));
    U lash=mix(skin,0xff4c254c,int(256*(1-fade(narrow,width-1,width+1))));
    pixel=mix(pixel,lash,int(256*blink*(1-smileBlink)*(1-fade(eye,.83f,1.56f))));
   }
   if(joy>0){
    U painted=layers.smile(i,j,d);
    if(lid>0&&blink>0&&blink<1&&smileBlink>0){
     float row=limit(j+lid*(1-blink)*smileBlink/d,0.f,136.f/d-1.01f);
     painted=mix(layers.smile(i,int(row),d),layers.smile(i,int(row)+1,d),int(256*(row-int(row))));
    }
    float lx=(x-549.f)/23,ly=(y-299.f+(x-549)*.4f)/21;
    float mouth=1-fade(lx*lx+ly*ly,.69f,1.23f);
    float happyLid=(1-fade(u*u+v*v/397,1.10f,1.91f))*blink;
    float cheekPatch=1-fade(u*u+(v-18)*(v-18)/162,.21f,1.03f);
    float weight=big(mouth,big(happyLid,.84f*cheekPatch));
    pixel=mix(pixel,painted,int(256*weight*joy));
   }
   tex.p[(192/d+j)*tex.w+436/d+i]=pixel;
  }
 }
 // A small, faceted warm star in a tilted orbit. First light falls on
 // occupied pixels only. Its reflection cannot expand the clickable area.
 void light(Canvas& c,const Frame& f,Pt g,const Offering& o,float reply){
  float flare=envelope(reply,0,170,235,700);
  float rest=fade(reply,119,654)*(1-fade(reply,1260,1480));
  float present=1-envelope(reply,840,1170,1490,2070);
  if(present<=0)return;
  float land=envelope(reply,508,677,698,907);
  float alive=present*(.58f+.42f*o.open);
  int r=big(4,int(c.scale*(40+16*o.open+14*flare+4*osc(o.t,2020)-32*rest+10*land)));
  float angle=.39f*osc(o.t-140,3070)+.32f*o.open;
  for(int y=-3*r;y<=3*r;y++)for(int x=-3*r;x<=3*r;x++){
   int i=g.x+x,j=g.y+y;
   if(i<1||i>=c.w-1||j<1||j>=c.h-1)continue;
   float d=float(x*x+y*y)/(r*r);
   if(d>9)continue;
   U& px=c.pixels[c.w*j+i];
   float glow=(1-d/9);glow*=glow;
   if((px>>24)>235)px=mix(px,0xffffeac0,int(82*glow*alive));
   float core=1-fade(d,0,1.85f);
   sparkle(px,0xffffc274,int((27*glow+82*core*core)*alive));
   V q=turn({float(x)/r,float(y)/r},angle);
   float ring=q.x*q.x*.43f+q.y*q.y*3.56f;
   float line=1-fade(magnitude(ring-1),.012f,.068f+1.05f/r);
   sparkle(px,0xffffe7aa,int(188*alive*line*o.open*(1-rest)));
   float ax=magnitude(q.x),ay=magnitude(q.y);
   float shape=big(ax+.21f*ay,ay+.21f*ax)+ax*ay*5.7f;
   float border=1-fade(shape,.87f,1.13f);
   U color=mix(0xffffb654,0xfffffdea,int(256*(1-fade(shape,.18f,.86f))));
   sparkle(px,color,int(255*border*present));
  }
  float orbit=osc(o.t,3050);
  for(int k=-1;k<=1;k+=2){
   V v=turn({k*1.54f*r*orbit,k*.53f*r*osc(o.t+762,3050)},angle);
   twinkle(c.pixels,f,g.x+int(v.x),g.y+int(v.y),big(2,r/3),int(232*alive*o.open*(1-rest)),0xfffcebd0);
  }
  if(reply>=526&&reply<1100)for(int k=0;k<4;++k){
   float a=fade(reply,530,1100),rad=(20+68*a)*c.scale;
   twinkle(c.pixels,f,g.x+int(rad*osc(k*413.f,2480)),g.y+int(rad*osc(k*413.f+620,2480)),
       int(c.scale*(k%2?24:17)),int(220*envelope(reply,550,672,784,1100)),0xffffd285);
  }
 }
};
