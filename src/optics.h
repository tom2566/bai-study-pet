#pragma once
// Eight-tap symmetric reduction of the 2x intermediate, independently on
// each axis. Only the central coverage pair contributes on silhouette edges.
inline U reducePair(const U* p,int step){
 U a=p[0],b=p[step];
 if((a&b)>>24!=255)return mix(a,b,128);
 U c=p[-step],d=p[step*2],e=p[-step*2],f=p[step*3],g=p[-step*3],h=p[step*4];
 if((c&d&e&f&g&h)>>24!=255)return mix(a,b,128);
 U out=0xff000000;
 for(int k=0;k<24;k+=8){
  int center=int(a>>k&255)+int(b>>k&255);
  int near=int(c>>k&255)+int(d>>k&255);
  int far=int(e>>k&255)+int(f>>k&255);
  int ends=int(g>>k&255)+int(h>>k&255);
  int value=(14*center+5*near-2*far-ends+16)/32;
  out|=U(limit(value,0,255))<<k;
 }
 return out;
}
// Compact rows into the front half of their allocation. Vertical pass
// writes to a separate target so later rows still see the original samples.
inline void reduceArt(U* pixels,U* out,int w,int h){
 for(int y=0;y<h*2;y++){
  U* s=pixels+2*w*y;
  for(int x=0;x<w;x++){
   U* p=s+2*x;
   s[x]=(x<3||x>=w-2)?mix(*p,p[1],128):reducePair(p,1);
  }
 }
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  U* p=pixels+4*w*y+x;
  out[y*w+x]=(y<2||y>=h-2)?mix(*p,p[2*w],128):reducePair(p,2*w);
 }
}

// Colour accents are evaluated only once at texture load. Keep the existing
// lash contours and sclera. Coordinates follow the two registered portraits.
void irisLight(U* pixels,int w,int h,int id){
 bool close=id==120||id==128||id==129;
 if(!close&&id!=101&&id!=107&&id!=114)return;
 int rw=close?1254:1055,rh=close?1254:1491;
 for(int side=0;side<2;side++){
  int cx=close?(side?688:506):(side?527:445);
  int cy=close?(side?612:697):(side?287:326);
  int radius=close?34:14;
  for(int y=(cy-radius)*h/rh;y<=(cy+radius)*h/rh;++y)
   for(int x=(cx-radius)*w/rw;x<=(cx+radius)*w/rw;++x){
    U& c=pixels[y*w+x];if(c>>24!=255)continue;
    int u=(((2*x+1)*rw*16)/w-16-32*cx)/radius;
    int v=(((2*y+1)*rh*16)/h-16-32*cy)/radius+u*39/100;
    int q=limit((1000-u*u-2*v*v)/2,0,256);
    int r=(c>>16)&255,g=(c>>8)&255,b=c&255;
    if(!q||b<=g+9)continue;
    int shade=limit(12-v,0,26)*q/256;
    int light=limit(v+2,0,16)*q/256;
    r=limit(r-shade*3/4-light/3,0,255);
    g=limit(g-shade/2+light/2,0,255);
    b=limit(b+light,0,255);
    c=0xff000000u|U(r<<16|g<<8|b);
    // The primary reflection sits just above the pupil. At small sizes
    // retain a subpixel footprint instead of losing the highlight.
    int dx=u+(side?2:1),dy=v+7;
    int width=limit(rh*16/(radius*h),0,10)+5;
    int a=limit((width*width-dx*dx-dy*dy)*200/(width*width),0,184);
    if(a)sparkle(c,0xfffffaff,a);
   }
 }
}

// Separate pearl highlights from violet midtones by colour. Hair receives
// cooler reflected light, warm skin and white line highlights stay neutral.
inline void portraitGrade(U* pixels,int w,int h,int id){
 if(id==130)return;
 for(int y=0;y<h;y++)for(int x=0;x<w;x++){
  U& c=pixels[y*w+x];
  if(c>>24!=255)continue;
  int r=c>>16&255,g=c>>8&255,b=c&255;
  int cool=limit(b-r,0,22)*limit(248-g,0,48)/48;
  if(!cool)continue;
  int pearl=limit(g-134,0,75);
  int depth=limit(189-g,0,72);
  r=limit(r-cool*6/22,0,255);
  g=limit(g+cool*(pearl-depth)/352,0,255);
  b=small(255,b+cool/3);
  c=0xff000000u|U((r<<16)|(g<<8)|b);
 }
}
