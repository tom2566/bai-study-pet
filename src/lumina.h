#pragma once
// The gift's position is expressed in reference-art coordinates with 8-bit
// subpixels; its light, satellites and the launch trail share this trajectory.
// Time is the actual hand timeline, not a render count. At the hold apex
// the position stays above the palm, with only the independent clock moving.
struct GiftPath {
 int x,y,r,light,flight;
 static GiftPath at(int t,Q clock){
  int open=ease(t-280,388),fly=ease(t-1200,710);
  int fade=ease(2110-t,460);
  int arc=peak(t-1160,850);
  int drift=cycle(clock+136,1830);
  int bob=cycle(clock+390,1250);
  GiftPath p{};
  p.x=(254*256)-(34*open+96*fly)*256/1024+drift*5*open/4096;
  p.y=(556*256)-(106*open+226*fly+23*arc)*256/1024+bob*6*open/4096;
  p.r=59*256+open*16*256/1024-fly*41*256/1024;
  p.light=small(open,fade);p.flight=fly;
  return p;
 }
};
// Coverage-aware additive light on the illustration. Never changes its
// alpha, and never paints opaque colour into transparent pixels.
inline void reflected(U& p,U hue,int amount){
 int a=p>>24;
 if(!a||!amount)return;
 U c=U(a)<<24;
 for(int sh=0;sh<24;sh+=8){
  int v=(p>>sh)&255,light=(hue>>sh)&255;
  // Screen blend under a coloured light; preserves linework in deep shade.
  int lift=(a-v)*light/255*amount/256;
  c|=U(v+lift)<<sh;
 }
 p=c;
}
inline int localDistance(int x,int y,int radius){
 // Screen-space distance with subpixel coverage. Only called in a small
 // bounding box (the caller guarantees coordinates near the source).
 int d=(x*x+y*y)/256;
 return limit(1024-d*1024/big(1,radius*radius/256),0,1024);
}
inline void giftGlint(U* dst,const Frame& f,int px,int py,int r,int amount,U hue,bool star){
 // Arguments are Q8 pixel coordinates; minimum diameter is subpixel.
 int radius=big(170,r),reach=(radius+511)/256;
 int cx=px/256,cy=py/256;
 for(int y=big(1,cy-reach);y<=small(f.totalH()-2,cy+reach);y++)
  for(int x=big(1,cx-reach);x<=small(f.pitch-2,cx+reach);x++){
   int dx=x*256+128-px,dy=y*256+128-py;
   int q=localDistance(dx,dy,radius);
   if(star)q=q*limit(1024-magnitude(dx*dy/256)*1700/big(1,radius*radius/256),0,1024)/1024;
   if(q)sparkle(dst[y*f.pitch+x],hue,amount*q*q/1048576);
  }
}
inline void giftLighting(U* dst,const Frame& f,const GiftPath& p,U hue){
 // Broad, quiet spill on sleeve, hair and fingers. The underlying texture
 // remains unchanged; a bright sleeve never becomes an opaque neon patch.
 int x=f.pad*256+p.x*f.w/1055,y=f.pad*256+p.y*f.h/1491;
 int r=big(256,f.h*31),rad=(r+255)/256;
 int cx=x/256,cy=y/256;
 for(int j=big(1,cy-rad);j<=small(f.totalH()-2,cy+rad);j++)
  for(int i=big(1,cx-rad);i<=small(f.pitch-2,cx+rad);i++){
   U& c=dst[j*f.pitch+i];if((c>>24)<16)continue;
   int dx=(i*256+128-x),dy=(j*256+128-y);
   // Coordinates divided before squaring to stay within signed int.
   int d=(dx/16)*(dx/16)+(dy/16)*(dy/16),rr=(r/16)*(r/16);
   if(d>=rr)continue;
   int q=1024-int(Q(d)*1024/rr);
   reflected(c,hue,(q*q/1024)*p.light/1024*53/1024);
  }
}
inline void giftWake(U* dst,const Frame& f,int t,Q clock,int suit,const GiftPath& p){
 U color=suit==Homewear?0xffffcb84:suit==Star?0xffb3deff:0xffd5edff;
 int x=f.pad*256+p.x*f.w/1055,y=f.pad*256+p.y*f.h/1491;
 int r=big(256,p.r*f.h/1491);
 // During release, two filaments follow delayed positions rather than
 // drawing a static line. Their opacity thins towards the palm.
 if(t>1200&&t<2110){
  for(int i=1;i<=22;i++){
   int delay=i*17,when=t-delay;if(when<1195)break;
   GiftPath old=GiftPath::at(when,clock>Q(delay)?clock-delay:0);
   int px=f.pad*256+old.x*f.w/1055,py=f.pad*256+old.y*f.h/1491;
   int quiver=cycle(clock+int(i*47),1110)*f.h/1400;
   int alpha=(23-i)*p.light/1024*8;
   giftGlint(dst,f,px+quiver,py,big(170,f.h*4),alpha,color,false);
   giftGlint(dst,f,px-quiver/2,py+f.h/2,big(130,f.h*2),alpha/2,0xffffffff,false);
  }
 }
 // Individual coalescing sparks precede the object. The same particles
 // turn into a wake after release, with the last points lingering briefly.
 for(int i=0;i<12;i++){
  int phase=int((clock+149*i)%1430),turn=phase+i*117;
  int a=cycle(turn,1430),b=cycle(turn+357,1430);
  int grow=small(ease(t-135-i*12,260),ease(2110-t-i*6,320));
  int flight=big(t-1190,0);
  int px,py;
  if(flight){
   int delay=25+i*24;
   GiftPath past=GiftPath::at(big(1040,t-delay),clock>Q(delay)?clock-delay:0);
   px=f.pad*256+past.x*f.w/1055+a*r/4096;
   py=f.pad*256+past.y*f.h/1491+b*r/4096;
   grow=grow*ease(flight,165)/1024;
  }else{
   int span=1270+(1024-p.light)*2;
   px=x+int(L(a)*r*span/1048576);
   py=y+int(L(b)*r*span/1572864);
   // Alternate particles pass behind the luminous object, not over it.
   if(b<0&&a*a+b*b<750000)continue;
  }
  int wink=big(210,peak(phase,1430));
  int power=grow*wink/1024*(i%3?132:210)/1024;
  giftGlint(dst,f,px,py,big(180,f.h*(i%4?2:4)),power,color,i%4==0);
  if(i%4==0)giftGlint(dst,f,px,py,big(140,f.h*2),power,0xffffffff,true);
 }
}
