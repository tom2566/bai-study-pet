#pragma once
// Greeting uses the original raised sleeve in each outfit and a new
// isolated illustrated right hand. The face and sitting art stay unchanged.
// Sleeve cutouts follow the cloth silhouette on the three Happy drawings;
// the bottom is gently occluded by the unchanged foreground lap.
struct GreetingPose {
 static constexpr int duration=2840,handResource=134;
 static constexpr int left=230,top=430,span=225,depth=255;
 const U* sleeve{};const U* hand{};
 int sw,sh,hw,hh,suit,t,raise,fade,co,sn,hco,hsn,elx,ely,cx,cy,flex,finger[4];
 static int sleeveW(int h){return big(48,(h*span*2+745)/1491);}
 static int sleeveH(int h){return big(54,(h*depth*2+745)/1491);}
 static int handW(int h){return big(24,(h*90*2+745)/1491);}
 static int handH(int h){return big(40,(h*149*2+745)/1491);}
 // Clockwise polygon traced along the outer cuff and sleeve seam in
 // original illustration coordinates, not screen pixels.
 static bool inside(int suit,int x,int y){
  static constexpr Pt moon[]={{330,451},{342,450},{342,467},{352,476},{371,478},{386,473},{394,466},{396,481},{390,510},{397,532},{396,556},{387,586},{377,609},{370,644},{365,660},{351,669},{329,668},{315,660},{302,644},{293,621},{289,596},{291,571},{298,547},{305,530},{319,514},{325,486}};
  static constexpr Pt knit[]={{335,449},{346,459},{365,470},{389,475},{404,467},{409,477},{407,493},{414,513},{423,534},{429,556},{426,577},{432,595},{437,619},{438,650},{424,660},{391,658},{373,668},{344,666},{321,675},{303,664},{285,647},{268,632},{257,606},{257,581},{264,557},{271,535},{280,519},{290,506},{318,487},{330,470}};
  static constexpr Pt night[]={{332,453},{345,461},{361,466},{379,465},{392,455},{391,480},{382,499},{379,510},{390,537},{400,560},{409,573},{423,596},{435,621},{443,650},{447,667},{432,665},{399,659},{365,653},{344,645},{324,651},{300,663},{270,674},{240,670},{236,643},{244,614},{256,585},{253,569},{245,560},{260,539},{280,521},{307,504},{319,483},{325,466}};
  const Pt* p=suit==0?moon:suit==1?knit:night;
  int n=suit==0?count(moon):suit==1?count(knit):count(night);
  bool in=false;
  for(int i=0,j=n-1;i<n;j=i++){
   int ax=p[i].x*256,ay=p[i].y*256,bx=p[j].x*256,by=p[j].y*256;
   if((ay>y)==(by>y))continue;
   L lhs=L(x-ax)*(by-ay),rhs=L(bx-ax)*(y-ay);
   if((by>ay&&lhs<rhs)||(by<ay&&lhs>rhs))in=!in;
  }
  return in;
 }
 template<class Surface>
 static void extract(U* out,const Surface& f,const U* happy,int suit,int w,int h){
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int rx=left*256+(2*x+1)*span*128/w,ry=top*256+(2*y+1)*depth*128/h;
   int dx=span*64/w,dy=depth*64/h;
   int mask=64*(inside(suit,rx-dx,ry-dy)+inside(suit,rx+dx,ry-dy)+
                inside(suit,rx-dx,ry+dy)+inside(suit,rx+dx,ry+dy));
   // Bottom of the elbow is always tucked behind the resting forearm.
   mask=mask*limit((675*256-ry)/17,0,256)/256;
   out[y*w+x]=mask?mix(0,f.sample(happy,rx*f.w/1055-128,ry*f.h/1491-128),mask):0;
  }
 }
 void start(const U* cloth,const U* skin,int size,int look,int ms,int impactAge=430){
  sleeve=cloth;hand=skin;sw=sleeveW(size);sh=sleeveH(size);hw=handW(size);hh=handH(size);
  suit=look;t=ms;
  raise=small(ease(t-60,650),ease(duration-70-t,710));
  fade=small(ease(t-120,145),ease(duration-95-t,155));
  int rhythm=cycle(Q(big(0,t-700)),735);
  int swing=small(ease(t-700,200),ease(2250-t,330));
  // Elbow rises first, wrist follows with two softly damped turns.
  int impact=peak(impactAge,420);
  int angle=-1130*(1024-raise)/1024-155+rhythm*swing/8700+impact/12;
  SnowPose::rotation(angle,co,sn);
  int wrist=-350+rhythm*swing/4050-impact/5;
  SnowPose::rotation(wrist,hco,hsn);
  flex=1024-small(210,magnitudeLocal(rhythm)*swing/6200);
  for(int i=0;i<4;i++)finger[i]=cycle(Q(big(0,t-700)+i*38),735)*swing/1024;
  constexpr int hinges[3][4]={{343,641,361,473},{358,643,372,468},{339,641,353,465}};
  elx=hinges[suit][0]*256;ely=hinges[suit][1]*256;
  cx=hinges[suit][2]*256;cy=(hinges[suit][3]+15)*256;
 }
 // Keep the palm hit location attached to the two joints, not to
 // the neutral artwork coordinates. The tiny hand recoil uses the same path.
 Pt palm()const{
  int ax=9*256*flex/1024,ay=-58*256;
  int u=cx+(ax*hco-ay*hsn)/1024,z=cy+(ax*hsn+ay*hco)/1024;
  int a=u-elx,b=z-ely;
  return {elx+(a*co-b*sn)/1024,ely+(a*sn+b*co)/1024};
 }
 static int magnitudeLocal(int u){return u<0?-u:u;}
 static U sample(const U* p,int w,int h,int x,int y){
  if(x<0||y<0||x>=(w-1)*256||y>=(h-1)*256)return 0;
  p+=(y>>8)*w+(x>>8);
  return mix(mix(p[0],p[1],x&255),mix(p[w],p[w+1],x&255),y&255);
 }
 U paint(U base,int x,int y)const{
  if(!sleeve||!hand||!fade)return base;
  // Inverse elbow rotation. Both fabric and wrist share the same hinge.
  int a=x-elx,b=y-ely;
  int u=elx+(a*co+b*sn)/1024,z=ely+(b*co-a*sn)/1024;
  if(u<208*256||u>480*256||z<274*256||z>690*256)return base;
  int hx=u-cx,hy=z-cy;
  // Separate wrist rotation keeps the five fingers on one drawing.
  int ax=(hx*hco+hy*hsn)/1024,ay=(hy*hco-hx*hsn)/1024;
  ax=ax*1024/flex;
  int handX=ax+19*256,handY=ay+144*256;
  // Minute delayed flex along the four fingers; the palm and thumb root
  // stay pinned. One continuous image, no crossfaded double fingertips.
  int distal=limit((75*256-handY)/15,0,768);
  int digit=limit((handX/256-6)/16,0,3);
  int next=small(3,digit+1),between=limit((handX/256-6-digit*16)*16,0,256);
  int bend=(finger[digit]*(256-between)+finger[next]*between)/256;
  handY+=bend*distal/1536;
  int tx=handX*hw/90-128,ty=handY*hh/149-128;
  U skin=sample(hand,hw,hh,tx,ty);
  // Tuck the generated wrist into the real cuff aperture. The cut is
  // behind the upper fabric lip, not a visible straight pink edge.
  if(skin&&z>cy-17*256){
   int side=magnitudeLocal(u-cx);
   int aperture=limit((23*256-side)/4,0,256);
   int bottom=limit((cy+256-z)/3,0,256);
   int taper=limit((z-(cy-17*256))/6,0,256);
   skin=mix(skin,mix(0,skin,small(aperture,bottom)),taper);
  }
  U cuff=sample(sleeve,sw,sh,(u-left*256)*sw/span-128,(z-top*256)*sh/depth-128);
  U layer=overPM(cuff,skin);
  if(!layer)return base;
  // At the bottom, the hand emerges from behind hair and returns behind
  // the seated lap, rather than drifting as a detached transparent hand.
  int tuck=limit((672*256-y)/14,0,256);
  int visibility=fade/4;
  if(y>615*256)visibility=visibility*tuck/256;
  return overPM(mix(0,layer,visibility),base);
 }
};
