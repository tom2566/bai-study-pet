#pragma once
// Included inside moon. P24 has its own holding pose, independent of the
// flight clock. All pivots and masks use the original portrait's coordinates.
struct Offering {
 float t,eyes,tilt,lean,elbow,wrist,open,trail,delight,close,thanks,breath,gx,gy;
 float legs,follow;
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
  float nearer=(1-fade(x,256,359))*fade(y,851,1070);
  float back=fade(x,319,477)*fade(y,952+.40f*(x-380),1056+.40f*(x-380))*(1-fade(x,720,892));
  float edge=fade(y,735,1208)*(1-nearer)*(1-back);
  float sway=osc(t-350,3420);
  V d=V{-59*lean+9*thanks-4*breath,8*breath+16*lean+24*thanks}*upper;
  d=d+swing(p,{551,361},.32f-.31f*tilt+.118f*thanks+.066f*gx+.022f*breath)*skull;
  d=d+V{11*gx,9*gy}*skull;
  d=d+V{25*(lean-trail)+14*osc(t-y*.67f,2930),22*osc(t-x*.8f-y*.71f,3280)-28*trail+11*thanks}*locks;
  // Set the front shin below the knee. Keep the instep and toes on a
  // rigid arc. The far ankle trails the hip and stays behind the skirt.
  d=d+swing(p,{305,881},-.112f+.12f*legs+.032f*sway)*nearer;
  d=d+swing(p,{174,1250},.14f-.15f*legs+.037f*osc(t-720,3420))*(nearer*fade(y,1180,1290));
  d=d+swing(p,{361,990},.183f-.266f*follow+.042f*osc(t-660,3420))*back;
  d=d+V{8*osc(t-.9f*x,3220),9*osc(t-x*.81f,2570)-13*trail}*edge;
  float sleeve=(1-fade(x,308,482))*envelope(y,377,511,623,700);
  d=d+V{11-41*elbow,-32*elbow-23*fade(elbow,.05f,.41f)*(1-fade(elbow,.41f,.95f))}*sleeve;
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
  float angle=(side>0?.42f-.61f*trail:.91f-.08f*trail)+.067f*flow+.077f*thanks;
  V d={(uv.x-98)*spread,(uv.y-591)*(.44f+.09f*trail)};
  d=turn(d,angle);d.x*=side;
  return root+d;
 }
 V tail(V uv)const{
  float s=fade(uv.x,60,1170)+.55f*(1-fade(uv.y,700,1060))*fade(uv.x,575,900);
  V d=turn({(uv.x-95)*.61f,(uv.y-973)*.76f},.062f*osc(t-s*788,3650)-.09f*follow+.038f*thanks);
  return body({631,819})+d+V{27*osc(t-s*773,3610),45*osc(t-s*1000,3650)}*s;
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
 float age,speed;
 Q contact,manual,inhibit;
 bool near,latched;
 void reset(){*this={};}
 bool active(Q time)const{
  return (age>0&&age<1480)||(contact&&time-contact<2130);
 }
 float reply(Q time)const{return contact&&time-contact<2130?float(time-contact):-1000.f;}
 void cancel(Q time){near=false;manual=0;inhibit=time+540;}
 void advance(float dt,Q time,bool inside,bool held){
  if(held)return;
  if(!inside)latched=false;
  near=inside;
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
 Invitation motion;
 // Immutable sample bank for gaze, lashes and mouth; no resampling feedback.
 U face[184*136];
 bool prepare(Texture& portrait,int div){
  if(!separateSleeve(portrait,sleeve,div))return false;
  for(int j=0;j<136/div;++j)for(int i=0;i<184/div;++i)
   face[j*184+i]=portrait.p[(192/div+j)*portrait.w+436/div+i];
  return true;
 }
 void expression(Texture& tex,int d,const Offering& o,float blink){
  float joy=o.delight;
  for(int j=0;j<136/d;++j)for(int i=0;i<184/d;++i){
   float x=436+(i+.5f)*d,y=192+(j+.5f)*d;
   U pixel=face[j*184+i];
   bool left=x<527;
   float dx=x-(left?488:564),v=y-(left?269.f:231.f)+dx*.49f;
   float u=dx/27,eye=u*u+v*v/220;
   if(eye<1.56f){
    float iris=(1-fade((dx*dx+v*v)/258,.22f,1.06f))*fade(v,-9,0)*(1-fade(v,7,13));
    float xx=limit(i-5.5f*o.gx*iris/d,0.f,184.f/d-1.01f);
    float yy=limit(j-3.1f*o.gy*iris/d,0.f,136.f/d-1.01f);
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
    pixel=mix(pixel,lash,int(256*blink*(1-fade(eye,.83f,1.56f))));
   }
   if(joy>0){
    float cheek=u*u+(v-19)*(v-19)/121;
    pixel=mix(pixel,0xffff809f,int(64*joy*(1-fade(cheek,.06f,1.18f))));
    float lip=(x-552)/15.5f,l=y-297+(x-552)*.46f;
    if(lip*lip<1.55f&&magnitude(l)<15){
     float span=1-lip*lip,top=span*(2-4*joy),base=top+span*(1.7f+9*joy);
     float inside=fade(l,top-1.5f,top+.5f)*(1-fade(l,base-.7f,base+1.2f));
     U tint=mix(0xff852d54,0xffff91a3,int(228*fade(l,1,7)));
     pixel=mix(pixel,tint,int(256*joy*inside));
    }
   }
   tex.p[(192/d+j)*tex.w+436/d+i]=pixel;
  }
 }
 // A small, faceted warm star in a tilted orbit. First light falls on
 // occupied pixels only. Its reflection cannot expand the clickable area.
 void light(Canvas& c,const Frame& f,Pt g,const Offering& o,float reply){
  float flare=envelope(reply,0,170,235,700);
  float present=1-envelope(reply,360,800,1480,2070);
  float alive=present*(.58f+.42f*o.open);
  int r=big(4,int(c.scale*(40+16*o.open+18*flare+4*osc(o.t,2020))));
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
   sparkle(px,0xffffe7aa,int(188*alive*line*o.open));
   float ax=magnitude(q.x),ay=magnitude(q.y);
   float shape=big(ax+.21f*ay,ay+.21f*ax)+ax*ay*5.7f;
   float border=1-fade(shape,.87f,1.13f);
   U color=mix(0xffffb654,0xfffffdea,int(256*(1-fade(shape,.18f,.86f))));
   sparkle(px,color,int(255*border*present));
  }
  float orbit=osc(o.t,3050);
  for(int k=-1;k<=1;k+=2){
   V v=turn({k*1.54f*r*orbit,k*.53f*r*osc(o.t+762,3050)},angle);
   twinkle(c.pixels,f,g.x+int(v.x),g.y+int(v.y),big(2,r/3),int(232*alive*o.open),0xfffcebd0);
  }
  if(reply>=0&&reply<998)for(int k=0;k<6;++k){
   float a=fade(reply,0,940),rad=(24+142*a)*c.scale;
   twinkle(c.pixels,f,g.x+int(rad*osc(k*413.f,2480)),g.y+int(rad*osc(k*413.f+620,2480)),
       int(c.scale*(k%2?24:17)),int(234*envelope(reply,64,257,421,998)),0xffffd285);
  }
 }
};
