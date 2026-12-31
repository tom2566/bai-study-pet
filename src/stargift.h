#pragma once
// Included inside moon. P26 has its own holding pose, independent of the
// flight clock. All pivots and masks use the original portrait's coordinates.
#include "star_layers.h"
#include "updraft.h"
struct Offering {
 Updraft flight;
 float t,eyes,tilt,lean,elbow,wrist,open,trail,delight,close,thanks,breath,gx,gy;
 float legs,follow,heart,fold,curl,shy,check,skip,glance,drawBack;
 float cradle,drawIn,releasePalm,answer,petting,wait,soft,search,settle,wingBeat;
 float tipBeat,hemBeat;
 silk::Arm left;
 silk::Gait gait;
 void perform(float age,float reply,float pause,float linger,float pat=-1000,float waiting=0){
  // The weight reaches her palm first, then the elbow and shoulder.
  // The open hand follows the departing star a fraction after the catch.
  float hold=envelope(reply,22,250,347,628);
  drawIn=envelope(reply,140,549,682,1320);
  releasePalm=envelope(reply,339,590,770,1235);
  answer=envelope(reply,735,1110,1350,1860);
  settle=envelope(reply,0,149,166,390);
  wingBeat=envelope(reply,192,493,557,1087)-.32f*envelope(reply,615,1050,1150,1570);
  tipBeat=envelope(reply,337,661,697,1167)-.32f*envelope(reply,780,1150,1220,1740);
  hemBeat=envelope(reply,438,798,822,1285)-.39f*envelope(reply,870,1320,1340,1770);
  petting=envelope(pat,0,310,535,1120);
  wait=envelope(waiting,1360,1930,2240,2910);
  soft=big(petting,big(.51f*wait,.43f*answer));
  search=big(pause,linger*(1-fade(age,895,1420)))*(1-drawIn);
  float guard=(.52f+.055f*osc(t-150,3890))*(1-open);
  cradle=limit(big(guard,big(hold,.87f*search+.35f*pause))+.21f*wait,0.f,1.f);
  open*=1-.23f*wait;
  // A pat is a nuzzle. Resist for a beat before leaning into the finger.
  float nuzzle=envelope(pat,314,631,689,1140);
  tilt+=.23f*petting-.61f*nuzzle+.47f*wait-.67f*answer;
  lean+=.39f*petting-.21f*answer+.27f*wait;
  elbow+=.086f*wait;
  wrist+=.22f*wait;
  legs+=.19f*petting-.11f*wait;follow+=.24f*nuzzle;
  // Her eyes find the gift first. A brief weight shift separates noticing
  // the visitor from offering the star. Lift the other arm to her heart.
  check=envelope(age,80,391,509,838)*(1-.85f*search)*(1-petting);
  glance=big(envelope(age,225,401,553,758)*(1-search),envelope(reply,0,100,257,456));
  gx+=(.16f-gx)*answer;gy+=(-.37f-gy)*answer;
  gx+=( -.97f-gx)*glance;
  gy+=( .62f-gy)*glance;
  shy=envelope(reply,55,395,662,1180);
  skip=.92f*envelope(reply,185,452,487,814)-.37f*envelope(reply,530,786,840,1210)-.36f*settle+.31f*petting;
  float lift=fade(age,165,1035);
  drawBack=pause;
  heart=big(lift,linger*.92f);
  fold=big(fade(age,357,1251),.86f*linger);
  curl=big(fade(age,550,1350),.80f*linger);
  tilt-=.35f*check+.64f*pause;
  lean-=.25f*check;
  float heel=envelope(reply,320,614,715,1181)+.47f*petting;
  flight.solve(t,fade(age,0,970),reply,pat);
  gx+=(-.98f-gx)*flight.watch;
  gy+=(.25f-gy)*flight.watch;
  tilt+=.43f*flight.watch;
  cradle+=.24f*flight.watch*(1-cradle);
  gait.pose(t,legs,follow,skip,heel,flight.thigh,flight.calf,flight.point,flight.toe);
  left.pose(localBody({718,716}),heart,fold,curl,shy,breath);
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
  delight=envelope(reply,205,460,819,1490);
  close=envelope(reply,27,247,365,656);
  thanks=envelope(reply,371,727,782,1205);
  breath=osc(t,3790);
 }
 V body(V p)const{return flight.body(localBody(p),p.y);}
 V freeHand(V p)const{
  V q=left.reach(p);
  return flight.body(q,q.y);
 }
 V foot(V p,int side)const{return flight.seat(gait.project(p,side));}
 V localBody(V p)const{
  float x=p.x,y=p.y;
  float upper=1-fade(y,407,827);
  float skull=(1-fade(y,324,473))*fade(x,255,381)*(1-fade(x,702,910));
  float locks=fade(x,671,917)*envelope(y,211,429,794,962);
  float edge=fade(y,735,1208);
  float bow=fade(x,642,759)*envelope(y,123,199,329,439);
  float flyaway=envelope(x,372,448,537,590)*(1-fade(y,36,124));
  V d=V{-59*lean+9*thanks-4*breath,8*breath+16*lean+24*thanks}*upper;
  d=d+V{22*check-23*skip+15*drawBack,26*check-64*skip+9*drawBack}*upper;
  d=d+V{-36*drawIn+27*answer+14*search,7*answer+18*search-19*wait}*upper;
  d=d+swing(p,{551,361},.32f-.31f*tilt+.195f*thanks-.09f*skip+.096f*gx+.022f*breath+flight.look)*skull;
  d=d+V{11*gx,9*gy}*skull;
  // The loose part of the bow trails the head. The pin, horns and
  // hairline share the skull's rest frame.
  d=d+swing(p,{651,222},.084f*osc(t-320,2380)-.19f*wingBeat+.14f*search-.12f*petting)*bow;
  d=d+V{13*osc(t-180,2280)+19*wingBeat-14*petting,7*osc(t,2170)+11*settle}*flyaway;
  d=d+V{25*(lean-trail)+42*wingBeat-24*drawIn+14*osc(t-y*.67f,2930),22*osc(t-x*.8f-y*.71f,3280)-28*trail+11*thanks+19*settle-27*wingBeat}*locks;
  d=d+V{8*osc(t-.9f*x,3220),9*osc(t-x*.81f,2570)-13*trail}*edge;
  float skirt=fade(x,578,842)*envelope(y,684,955,1237,1374);
  d=d+V{22*hemBeat-11*petting,-25*hemBeat+14*search+7*osc(t-.92f*y,2800)}*skirt;
  // The pin and waist stay attached. Loose curls and the layered hem
  // carry vertical momentum after the rib cage and hips reverse.
  float strand=fade(x,703,955)*envelope(y,203,363,782,935);
  float silkEdge=fade(y,815,1165)*fade(x,514,844);
  float ruffle=fade(y,772,1065)*(1-fade(x,144,287));
  d=d+V{61*flight.balance,flight.drag*.85f-29*flight.balance}*strand;
  d=d+V{34*flight.balance,flight.hem*.74f+36*flight.balance}*silkEdge;
  d.y+=(flight.hem*.38f-19*flight.balance)*ruffle;
  d.y+=flight.drag*.32f*bow;
  float sleeve=(1-fade(x,308,482))*envelope(y,377,511,623,700);
  d=d+V{11-41*elbow+14*check+92*drawIn+19*close,-32*elbow+54*drawIn+24*settle-23*fade(elbow,.05f,.41f)*(1-fade(elbow,.41f,.95f))}*sleeve;
  return p+d;
 }
 V arm(V p,V origin)const{
  // Forward kinematics. The cuff turns with the forearm, not the fingers.
  V joint={314,567},hinge={219,426};
  float bend=.666f-.946f*elbow+.48f*drawIn-.091f*settle+.04f*osc(t-290,3790)+flight.outerArm;
  // Keep the hand tangent to the cuff. A smaller wrist excursion trails
  // the elbow, while the painted knuckles close over the star.
  float roll=.24f-.36f*wrist+.28f*close+.18f*releasePalm+.11f*search+.033f*breath+flight.palmRoll;
  // Interpolate angular displacement, not the two projected points. Widen
  // the falloff with distance from the joint to keep the outside seam
  // from folding back on itself near the loose cuff.
  V v=p-hinge;
  float z=v.x+.76f*v.y;
  float width=46+.94f*(v.y-.76f*v.x>=0?v.y-.76f*v.x:.76f*v.x-v.y);
  float palm=1-fade(z,-width,width);
  V q=hinge+turn(v,(roll-bend)*palm);
  float spread=76+.94f*(p.y>567?p.y-567:567-p.y);
  float free=1-fade(p.x-314,-.54f*spread,spread);
  return origin+turn(q-joint,bend*free+flight.upperArm);
 }
 V wing(V uv,int side)const{
  float s=fade(uv.x,80,1200),flow=osc(t-430*s,4200);
  V root=body({side>0?645.f:470.f,504});
  float spread=side>0?.52f+.09f*trail:.54f+.04f*trail;
  float angle=-.05f*skip-.062f*wingBeat+.102f*drawBack-.08f*petting+.11f*search
             +(side>0?.19f-.36f*trail:.68f+.03f*trail)+.055f*flow+.057f*thanks;
  V d={(uv.x-98)*spread,(uv.y-591)*(.44f+.09f*trail)};
  // The leading spar turns at the shoulder. Outboard of the thumb,
  // the tips trail the elbow; the trailing membrane gives a little more.
  V joint={324*spread,-319*(.44f+.09f*trail)};
  float flex=.13f*(wingBeat-tipBeat)+.063f*osc(t-585*s,2890)+.088f*search;
  d=d+swing(d,joint,flex)*fade(uv.x,351,792);
  float web=fade(uv.y+.38f*uv.x,424,770)*fade(uv.x,164,695);
  d.y+=web*(27*(wingBeat-tipBeat)+16*osc(t-583*s,2440));
  float shoulder=flight.shoulder;
  float wrist=flight.spar;
  float finger=flight.tip;
  // The far wing is seen at a steeper angle. Shorten its downstroke
  // in perspective while extending both leading edges on the upstroke.
  d.x+=flight.fan*(uv.x-98)*fade(uv.x,175,1030);
  d=d+swing(d,joint,.39f*(wrist-shoulder))*fade(uv.x,328,704);
  V knuckle={649*spread,-414*(.44f+.09f*trail)};
  d=d+swing(d,knuckle,.47f*(finger-wrist))*fade(uv.x,688,1057);
  // Distribute the lag along the spars. Compressing the trailing web
  // alone makes the membrane collapse into a strip at stroke reversal.
  d.y+=(finger-shoulder)*(23*web+26*s);
  float up=small(0.f,shoulder),down=big(0.f,shoulder);
  angle+=up*(side>0?.70f-.39f*trail:1.04f)+down*(side>0?.51f:.37f)+flight.bank*side;
  d=turn(turn(d,angle*.5f),angle*.5f);d.x*=side;
  // Fold the outer spar in depth before its projected tip reaches the
  // top of the window. Tangent and position match at the boundary.
  float excess=big(0.f,50-root.y-d.y);
  d.y+=excess*excess/(148+excess);
  return root+d;
 }
 V tail(V uv)const{
  float s=fade(uv.x,60,1170)+.55f*(1-fade(uv.y,700,1060))*fade(uv.x,575,900);
  V d=turn({(uv.x-95)*.61f,(uv.y-973)*.76f},.062f*osc(t-s*788,3650)-.09f*follow+.038f*thanks);
  d=d+swing(d,{140,45},-.132f*tipBeat+.083f*petting-.051f*search)*fade(s,.25f,1.14f);
  d=d+swing(d,{496,-34},.30f*(tipBeat-hemBeat)-.13f*petting+.056f*osc(t-935,2320))*fade(s,.87f,1.44f);
  d=d+swing(d,{342,39},flight.tailEnd-flight.tailRoot)*fade(s,.48f,1.16f);
  d=turn(d,flight.tailRoot+flight.bank);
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
 float age,speed,pause,linger,hesitate,waiting;
 Q contact,manual,inhibit;
 bool near,latched;
 void reset(){*this={};}
 bool active(Q time)const{
  return (waiting>1300&&waiting<2950)||linger>0||pause>0||(age>0&&age<1480)||(contact&&time-contact<2130);
 }
 float reply(Q time)const{return contact&&time-contact<2450?float(time-contact):-1000.f;}
 void cancel(Q time){near=false;manual=0;inhibit=time+540;}
 void advance(float dt,Q time,bool inside,bool held){
  if(held)return;
  if(!inside)latched=false;
  if(inside&&age>=1480&&!latched&&time>=inhibit)waiting=small(3000.f,waiting+dt);
  else if(age==0||(waiting<1360&&(!inside||latched)))waiting=0;
  else if(waiting>0)waiting=small(3000.f,waiting+dt*(inside&&!latched?1.f:2.7f));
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
  if(!layers.prepare(portrait,div))return false;
  if(enabled&&(!separateSleeve(portrait,sleeve,div)||!layers.palm.prepare(sleeve,div)))return false;
  if(!enabled)layers.atlas.clear();
  for(int j=0;j<136/div;++j)for(int i=0;i<184/div;++i)
   face[j*184+i]=portrait.p[(192/div+j)*portrait.w+436/div+i];
  return true;
 }
 void expression(Texture& tex,int d,const Offering& o,float blink){
  if(enabled)layers.palm.draw(sleeve,d,o.cradle);
  float joy=big(o.delight,.67f*o.petting);
  float laugh=enabled?big(o.delight,big(.48f*o.petting,.28f*o.wait)):0.f;
  float blush=big(joy,big(o.soft,.37f*o.eyes));
  // Overlay the travelling lash and skin on a stationary eyeball. At
  // blink == 0 the cel is transparent. Iris, hair and jaw never share
  // a displacement map. Re-sample only the original open eye on each frame.
  int progress=limit(int(blink*6144+.5f),0,6144);
  int n=small(23,progress>>8);
  auto cel=[&](int k){return layers.lids.p+((k/5*144+4)/d)*layers.lids.w+(k%5*192+4)/d;};
  const U* a=cel(n);const U* b=cel(n+1);
  for(int j=0;j<136/d;++j)for(int i=0;i<184/d;++i){
   float x=436+(i+.5f)*d,y=192+(j+.5f)*d;
   U pixel=face[j*184+i];
   bool left=x<527;
   float dx=x-(left?488.f:565.f),dy=y-(left?270.f:231.f);
   float u=.89443f*dx-.44721f*dy,v=.44721f*dx+.89443f*dy;
   float center=u-(left?6.f:0.f);
   if(magnitude(u)<22&&v>-6&&v<11){
    float inside=(1-fade(magnitude(center),9,16))*fade(v,-5,-1)*(1-fade(v,6,10));
    float xx=limit(i-2.85f*o.gx*inside/d,0.f,184.f/d-1.01f);
    float yy=limit(j-1.65f*o.gy*inside/d,0.f,136.f/d-1.01f);
    int k=int((xx-int(xx))*256);
    const U* q=face+int(yy)*184+int(xx);
    pixel=mix(mix(q[0],q[1],k),mix(q[184],q[185],k),int((yy-int(yy))*256));
    // Keep the specular light on the iris. The lid covers it physically.
    float hx=center+2.45f-2.55f*o.gx,hy=v+1.8f-1.4f*o.gy;
    float light=1-fade(hx*hx+hy*hy,1.8f,18.f);
    pixel=mix(pixel,0xfffffbf7,int(244*light));
   }
   if(progress){
    int k=j*layers.lids.w+i;
    pixel=overPM(mix(a[k],b[k],progress-n*256),pixel);
   }
   float cheek=1-fade(u*u/690+(v-21)*(v-21)/125,.10f,1.f);
   if(cheek>0&&blush>0)pixel=mix(pixel,0xffff7887,int(63*cheek*blush));
   // Keep the old laugh and lip timing, isolated from the eye animation.
   float lx=(x-549.f)/23,ly=(y-299.f+(x-549)*.4f)/21;
   float mouth=1-fade(lx*lx+ly*ly,.69f,1.23f);
   if(mouth>0&&laugh>0){
    float center=298.f-(x-549)*.40f;
    float row=j+limit((y-center)*(1.f/(.25f+.75f*laugh)-1),-14.f,14.f)/d;
    row=limit(row,0.f,136.f/d-1.01f);
    U lip=mix(layers.smile(i,int(row),d),layers.smile(i,int(row)+1,d),int(256*(row-int(row))));
    pixel=mix(pixel,lip,int(256*mouth*fade(laugh,0,.29f)));
   }
   tex.p[(192/d+j)*tex.w+436/d+i]=pixel;
  }
 }
 // A small, faceted warm star in a tilted orbit. First light falls on
 // occupied pixels only. Its reflection cannot expand the clickable area.
 void light(Canvas& c,const Frame& f,Pt g,const Offering& o,float reply){
  float flare=envelope(reply,306,461,480,691);
  float rest=fade(reply,325,674)*(1-fade(reply,1260,1480));
  float present=1-envelope(reply,840,1170,1490,2070);
  if(present<=0)return;
  float land=envelope(reply,508,677,698,907);
  float alive=present*(.58f+.42f*o.open);
  int r=big(4,int(c.scale*(40+16*o.open+14*flare+4*osc(o.t,2020)-32*rest+10*land-31*o.close)));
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
   sparkle(px,0xffffe7aa,int(188*alive*line*o.open*(1-rest)*(1-o.close)));
   float ax=magnitude(q.x),ay=magnitude(q.y);
   float shape=big(ax+.21f*ay,ay+.21f*ax)+ax*ay*5.7f;
   float border=1-fade(shape,.87f,1.13f);
   U color=mix(0xffffb654,0xfffffdea,int(256*(1-fade(shape,.18f,.86f))));
   sparkle(px,color,int(255*border*present));
  }
  float orbit=osc(o.t,3050);
  for(int k=-1;k<=1;k+=2){
   V v=turn({k*1.54f*r*orbit,k*.53f*r*osc(o.t+762,3050)},angle);
   twinkle(c.pixels,f,g.x+int(v.x),g.y+int(v.y),big(2,r/3),int(232*alive*o.open*(1-rest)*(1-o.close)),0xfffcebd0);
  }
  if(reply>=526&&reply<1100)for(int k=0;k<4;++k){
   float a=fade(reply,530,1100),rad=(20+68*a)*c.scale;
   twinkle(c.pixels,f,g.x+int(rad*osc(k*413.f,2480)),g.y+int(rad*osc(k*413.f+620,2480)),
       int(c.scale*(k%2?24:17)),int(220*envelope(reply,550,672,784,1100)),0xffffd285);
  }
 }
};
