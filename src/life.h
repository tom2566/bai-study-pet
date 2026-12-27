#pragma once
// A reusable seated arm rig: two links, compliant wrist and distal skin.
// The two action profiles share the same atlas coordinates and rasterizer. The stationary body, other hand and face contour are
// the original idle illustration. No whole-picture morph or replacement art.
struct LifeArt {
 static constexpr int left=248,top=327,w=234,h=357;
 static constexpr int faceX=390,faceY=260,faceW=200,faceH=150;
 static constexpr int n=w*h,fn=faceW*faceH;
 static bool handInside(int x,int y){
  // V-sign silhouette traced on the existing silver_happy artwork.
  static constexpr Pt p[]={{345,468},{349,450},{354,435},{357,420},
   {365,410},{376,402},{389,394},{398,372},{404,351},{409,346},
   {413,350},{414,358},{408,382},{400,399},{408,391},{427,375},
   {439,365},{444,366},{444,371},{440,377},{418,398},{410,405},
   {416,419},{411,433},{403,446},{392,457},{381,465},{380,476},
   {365,479},{352,475}};
  bool in=false;
  for(int i=0,j=count(p)-1;i<count(p);j=i++){
   int ax=p[i].x*256,ay=p[i].y*256,bx=p[j].x*256,by=p[j].y*256;
   if((ay>y)==(by>y))continue;
   L lhs=L(x-ax)*(by-ay),rhs=L(bx-ax)*(y-ay);
   if((by>ay&&lhs<rhs)||(by<ay&&lhs>rhs))in=!in;
  }
  return in;
 }
 static bool inside(int x,int y){return handInside(x,y)||GreetingPose::inside(0,x,y);}
 // Both plates share the cuff and facial registration; only the
 // hand illustration differs. The pre-existing five-finger hand is
 // composited underneath the real cuff aperture.
 static void extract(U* dst,const U* source,const U* palm=nullptr,int pw=0,int ph=0){
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){
   int x=(left+i)*256+128,y=(top+j)*256+128;
   int cover=0;
   for(int a=-64;a<=64;a+=128)for(int b=-64;b<=64;b+=128)cover+=(palm?GreetingPose::inside(0,x+a,y+b):inside(x+a,y+b))?64:0;
   // Lower elbow disappears behind the original resting arm.
   cover=cover*limit((675*256-y)/17,0,256)/256;
   U cloth=cover?mix(0,source[(top+j)*1055+left+i],cover):0;
   if(palm){
    const int hx=x-361*256+19*256,hy=y-488*256+144*256;
    U skin=sample(palm,pw,ph,hx*pw/90-128,hy*ph/149-128);
    if(skin&&y>471*256){
     int side=x-361*256;if(side<0)side=-side;
     int aperture=limit((23*256-side)/4,0,256);
     int bottom=limit((489*256-y)/3,0,256);
     int taper=limit((y-471*256)/6,0,256);
     skin=mix(skin,mix(0,skin,small(aperture,bottom)),taper);
    }
    cloth=overPM(cloth,skin);
   }
   dst[j*w+i]=cloth;
  }
  for(int j=0;j<faceH;j++)for(int i=0;i<faceW;i++)
   dst[n+j*faceW+i]=source[(faceY+j)*1055+faceX+i];
 }
 static U sample(const U* src,int stride,int rows,int x,int y){
  if(!src||x<0||y<0||x>=(stride-1)*256||y>=(rows-1)*256)return 0;
  const U* p=src+(y>>8)*stride+(x>>8);
  int a=x&255,b=y&255;
  return mix(mix(p[0],p[1],a),mix(p[stride],p[stride+1],a),b);
 }
 // A local registered mouth opens in the original face, never replacing
 // its silhouette or eyes. The source smile is vertically compressed on
 // entrance, and its skin edge feathers into the stationary cheek.
 static U expression(U base,const U* src,int x,int y,int joy,bool greeting=false){
  if(!src||!joy||base>>24<250)return base;
  int dx=x/256-509,dy=y/256-368;
  int scale=greeting?440+joy*584/1024:380+joy*644/1024;
  int sy=368*256+(y-368*256)*1024/scale;
  int v=sy/256-368+dx*27/100;
  int mask=limit((1850-dx*dx-2*v*v)/3,0,256)*ease(joy,400)/1024;
  if(!mask||dx<-52||dx>52||dy<-47||dy>47)return base;
  U c=sample(src+n,faceW,faceH,x-faceX*256-128,sy-faceY*256-128);
  return c>>24>247?mix(base,c,mask):base;
 }
};
// Explicit joint channels make the animation curves independent of the
// inverse-affine mesh. Angles use the same 1/1024-radian model units.
struct ArmChannels {
 int shoulder{},elbow{},wrist{},fingers{},reveal{},reach{};
 static ArmChannels from(const LifeBeat& b){
  ArmChannels q{};
  q.reveal=ease(b.raise-40,345);
  if(!b.wave){
   q.shoulder=-95*(1024-b.raise)/1024+60*b.raise/1024+b.joy/48-b.settle/24;
   q.elbow=-1430*(1024-b.raise)/1024-62*b.raise/1024+b.wink/11+b.settle/19;
   q.wrist=-112*(1024-b.raise)/1024+90*b.gaze/1024-b.joy/25+b.wink/6;
  }else{
   q.shoulder=-95*(1024-b.raise)/1024+115*b.raise/1024-b.contact/9;
   q.elbow=-1430*(1024-b.raise)/1024-900*b.raise/1024+b.contact/5+b.settle/22;
   q.wrist=-65*(1024-b.raise)/1024+105*b.raise/1024+b.wristTurn;
   q.fingers=b.fingerCurl/4+b.contact/3;
   q.reach=b.raise;
  }
  return q;
 }
};
struct LifeMesh {
 // Root is hidden under the braid; the upper link moves the elbow.
 // Forearm is rigid through the large excursion; only its wrist strip
 // bends. This avoids inverted triangles during the large arm sweep.
 static constexpr Pt shoulder{410*256,527*256},elbow0{343*256,641*256},wrist0{361*256,477*256};
 static constexpr int xs[]={248,278,310,338,361,390,425,460,482};
 static constexpr int ys[]={327,355,380,425,456,477,494,545,602,647,684};
 struct Vertex {int x,y,u,v;};
 const U* plate{};
 LifeBeat beat{};ArmChannels joint{};
 int elx{},ely{},wx{},wy{},c2{},s2{},ch{},sh{};
 static Pt rotate(Pt p,int c,int s){
  return {(p.x*c-p.y*s)/1024,(p.x*s+p.y*c)/1024};
 }
 void start(const U* art,LifeBeat b){start(art,b,ArmChannels::from(b));}
 void start(const U* art,LifeBeat b,const ArmChannels& channels){
  plate=art;beat=b;joint=channels;
  int a1=joint.shoulder,a2=joint.elbow,a3=joint.wrist;
  int c,s;SnowPose::rotation(a1,c,s);
  Pt e=rotate({elbow0.x-shoulder.x,elbow0.y-shoulder.y},c,s);
  elx=shoulder.x+e.x;ely=shoulder.y+e.y;
  SnowPose::rotation(a2,c2,s2);
  Pt w=rotate({wrist0.x-elbow0.x,wrist0.y-elbow0.y},c2,s2);
  wx=elx+w.x;wy=ely+w.y;
  SnowPose::rotation(a2+a3,ch,sh);
 }
 Pt deform(int x,int y)const{
  Pt f=rotate({x-elbow0.x,y-elbow0.y},c2,s2);
  // Distal palm is scaled only slightly in projection as it reaches
  // toward the visitor. Fingers flex on a delayed track; the wrist root
  // and cuff do not scale, so the connected seam remains stationary.
  int hx=x-wrist0.x,hy=y-wrist0.y;
  if(joint.reach||joint.fingers){
   int distal=ease(462-y/256,105);
   int grow=joint.reach*145/1024;
   hx+=int(L(hx)*grow*distal/1048576);
   hy+=int(L(hy)*grow*distal/1048576);
   hy+=limit(joint.fingers*distal*5/1024,-5*256,5*256);
  }
  Pt g=rotate({hx,hy},ch,sh);
  f={elx+f.x,ely+f.y};g={wx+g.x,wy+g.y};
  int handWeight=ease(494-y/256,38);
  return {f.x+(g.x-f.x)*handWeight/1024,f.y+(g.y-f.y)*handWeight/1024};
 }
 Pt palm()const{return deform(375*256,427*256);}
 static L edge(const Vertex& a,const Vertex& b,int x,int y){
  return L(b.x-a.x)*(y-a.y)-L(b.y-a.y)*(x-a.x);
 }
 static bool inclusive(const Vertex& a,const Vertex& b){
  return b.y<a.y||(b.y==a.y&&b.x>a.x);
 }
 // Foreground lap remains the original illustration. This traced
 // contour clips the rising forearm under its real occluding sleeve.
 static int lapTop(int x){
  static constexpr int knot[]={155,205,260,330,400,500,575,650,710};
  static constexpr int y[]={740,691,666,652,660,662,638,605,590};
  int i=0;while(i<7&&x>knot[i+1])i++;
  int k=limit((x-knot[i])*1024/(knot[i+1]-knot[i]),0,1024);
  return y[i]+(y[i+1]-y[i])*k/1024;
 }
 template<class Surface>
 void triangle(U* dst,const Surface& f,const Vertex& a,const Vertex& b,const Vertex& c)const{
  L area=edge(a,b,c.x,c.y);if(area<=0)return;
  int l=limit((small(a.x,small(b.x,c.x))-128+255)/256,0,f.pitch-1);
  int r=limit((big(a.x,big(b.x,c.x))-128)/256,0,f.pitch-1);
  int t=limit((small(a.y,small(b.y,c.y))-128+255)/256,0,f.totalH()-1);
  int d=limit((big(a.y,big(b.y,c.y))-128)/256,0,f.totalH()-1);
  bool ia=inclusive(b,c),ib=inclusive(c,a),ic=inclusive(a,b);
  int reveal=joint.reveal;
  // A four-point footprint filter follows this triangle's actual
  // inverse affine basis. A single point undersamples the original
  // narrow fingers/cuff at common 386px desktop sizes.
  int ux=int((-L(c.y-b.y)*a.u-L(a.y-c.y)*b.u-L(b.y-a.y)*c.u)*64/area);
  int vx=int((-L(c.y-b.y)*a.v-L(a.y-c.y)*b.v-L(b.y-a.y)*c.v)*64/area);
  int uy=int(( L(c.x-b.x)*a.u+L(a.x-c.x)*b.u+L(b.x-a.x)*c.u)*64/area);
  int vy=int(( L(c.x-b.x)*a.v+L(a.x-c.x)*b.v+L(b.x-a.x)*c.v)*64/area);
  bool filter=f.h<700;
  // Triangle-local affine terms; no scanning the whole mesh per pixel.
  for(int y=t;y<=d;y++){
   int py=(2*(y-f.pad)+1)*1491/(2*f.h);
   for(int x=l;x<=r;x++){
    int qx=2*x*128+128,qy=2*y*128+128;
    L e0=edge(b,c,qx,qy),e1=edge(c,a,qx,qy),e2=edge(a,b,qx,qy);
    if(e0<0||e1<0||e2<0||(!e0&&!ia)||(!e1&&!ib)||(!e2&&!ic))continue;
    int px=(2*(x-f.pad)+1)*1055/(2*f.w);
    int limitY=lapTop(px)-(1024-reveal)*104/1024;
    int visible=ease(limitY-py,18);
    // Lead outward behind the hanging hair, then rise beside the
    // cheek. A short depth gate holds the distal hand behind that
    // foreground at the beginning/end instead of sweeping over eyes.
    if(reveal<1024){
     int hiddenEdge=290-reveal*550/1024;
     visible=small(visible,ease(px-hiddenEdge,22));
    }
    if(!visible)continue;
    int u=int((e0*a.u+e1*b.u+e2*c.u)/area);
    int v=int((e0*a.v+e1*b.v+e2*c.v)/area);
    u-=LifeArt::left*256+128;v-=LifeArt::top*256+128;
    U p;
    if(filter){
     U a0=LifeArt::sample(plate,LifeArt::w,LifeArt::h,u-ux-uy,v-vx-vy);
     U b0=LifeArt::sample(plate,LifeArt::w,LifeArt::h,u+ux-uy,v+vx-vy);
     U c0=LifeArt::sample(plate,LifeArt::w,LifeArt::h,u-ux+uy,v-vx+vy);
     U d0=LifeArt::sample(plate,LifeArt::w,LifeArt::h,u+ux+uy,v+vx+vy);
     p=mix(mix(a0,b0,128),mix(c0,d0,128),128);
    }else p=LifeArt::sample(plate,LifeArt::w,LifeArt::h,u,v);
    if(p>>24)dst[y*f.pitch+x]=overPM(mix(0,p,visible/4),dst[y*f.pitch+x]);
   }
  }
 }
 template<class Surface,class Arm>
 void paint(U* dst,const Surface& f,const Arm& arm)const{
  if(!plate||!beat.raise)return;
  Vertex grid[count(ys)][count(xs)];
  for(int j=0;j<count(ys);j++)for(int i=0;i<count(xs);i++){
   int u=xs[i]*256,v=ys[j]*256;Pt p=arm.screen(deform(u,v));
   grid[j][i]={f.pad*256+p.x*f.w/1055,f.pad*256+p.y*f.h/1491,u,v};
  }
  for(int j=0;j<count(ys)-1;j++)for(int i=0;i<count(xs)-1;i++){
   auto a=grid[j][i],b=grid[j][i+1],c=grid[j+1][i+1],d=grid[j+1][i];
   triangle(dst,f,a,b,c);triangle(dst,f,a,c,d);
  }
 }
};
