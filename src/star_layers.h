#pragma once
// All cut lines are in the original 1024x1536 registration. Keep the
// anti-aliased fingers attached to the palm, not to the folds beneath them.
namespace silk {
static constexpr V contour[]={
 {514,815},{519,796},{525,777},{541,765},{554,753},{572,750},
 {591,744},{597,741},{599,730},{608,723},{607,710},{613,703},
 {631,693},{637,682},{652,675},{666,665},{680,657},{692,651},
 {710,649},{729,646},{746,650},{758,666},{766,685},{761,720},
 {760,750},{761,781},{759,787},{752,791},{738,795},{725,792},
 {703,782},{689,778},{669,785},{660,784},{650,787},{632,782},
 {623,777},{607,783},{589,787},{578,792},{566,801},{549,816},
 {545,817},{545,814},{553,801},{562,789},{547,806},{533,823},
 {527,826},{525,825},{520,826},{519,824},{522,814},{524,809},{517,816}
};
inline bool inside(float x,float y){
 bool in=false;V a=contour[sizeof(contour)/sizeof(V)-1];
 for(V b:contour){
  if((a.y>y)!=(b.y>y)&&x<(b.x-a.x)*(y-a.y)/(b.y-a.y)+a.x)in=!in;
  a=b;
 }
 return in;
}
// A two-axis pivot. Evaluate a child in the parent's rest space. Halve
// large angles to keep the small-angle approximation accurate to <0.1px.
struct Pivot {
 V at;float sine,cosine;
 void set(V center,float radians){
  at=center;V a=turn({1,0},radians*.25f);
  a={a.x*a.x-a.y*a.y,2*a.x*a.y};sine=2*a.x*a.y;cosine=a.x*a.x-a.y*a.y;
 }
 V apply(V p,float weight=1)const{
  V v=p-at;
  return p+V{v.x*(cosine-1)-v.y*sine,v.x*sine+v.y*(cosine-1)}*weight;
 }
};
struct Arm {
 Pivot elbow,wrist,fingers;
 V shift;
 void pose(V attach,float lift,float fold,float curl,float shy,float breath){
  elbow.set({718,716},1.47f*lift+.31f*shy);
  wrist.set({625,754},-.22f*fold+.21f*shy);
  fingers.set({559,779},-.28f*curl);
  shift=attach-V{718,716}+V{-51*lift-18*shy,-62*lift-36*shy+3*breath*lift};
 }
 V reach(V p)const{
  V hand=fingers.apply(p,(1-fade(p.x,523,578))*fade(p.y,757,807));
  hand=wrist.apply(hand,1-fade(p.x+.41f*(754-p.y),593,645));
  return elbow.apply(hand)+shift;
 }
};
// Authored scanline guides in rest-space pixels. Split below the fixed
// kneecap, continue the tucked calf under the crossing and preserve the
// shoe's original transparent detail (including the gaps in the laces).
struct CrossSection {float y,x1,x2;};
template<int N> inline V span(const CrossSection (&s)[N],float y){
 int k=1;while(k<N-1&&y>s[k].y)++k;
 auto a=s[k-1],b=s[k];
 float t=limit((y-a.y)/(b.y-a.y),0.f,1.f);
 return {a.x1+(b.x1-a.x1)*t,a.x2+(b.x2-a.x2)*t};
}
struct Feet {
 Texture front,back;
 void clear(){front.clear();back.clear();}
 static bool block(Texture& a,int w,int h,int d){
  a.w=w/d;a.h=h/d;a.ratio=1.f/d;
  a.p=(U*)alloc(Q(a.w)*a.h*4);return a.p!=nullptr;
 }
 bool split(Texture& base,int d){
  if(!block(front,352,656,d)||!block(back,448,432,d))return false;
  Texture lining{};
  if(!lining.load(175,640,352,d)){lining.clear();return false;}
  static constexpr CrossSection shin[]={
   {878,260,399},{902,253,373},{920,247,353},{940,239,341},{960,231,335},
   {1000,218,325},{1036,206,314},{1066,197,302},{1100,187,284},{1136,180,261},
   {1150,176,253},{1174,170,241},{1193,164,232},{1224,151,227},{1240,117,232},{1270,0,265}};
  static constexpr CrossSection tucked[]={
   {947,320,417},{984,293,405},{1018,283,384},{1022,273,404},
   {1026,283,423},{1033,284,441},{1046,287,456},{1068,304,479},
   {1088,342,498},{1105,375,529},{1120,405,566},{1142,453,593},
   {1154,466,606},{1159,469,646},{1180,472,680},{1220,462,690},{1240,450,701}};
  for(int j=880/d;j<base.h;++j)for(int i=0;i<720/d;++i){
   float y=(j+.5f)*d,x=(i+.5f)*d;
   V a=span(shin,y),b=span(tucked,y);
   U& dst=base.p[j*base.w+i];
   float fg=fade(x,a.x-1.3f,a.x+1.3f)*(1-fade(x,a.y-1,a.y+1))*fade(y,882,914);
   if(i>=16/d&&i<368/d)front.p[(j-880/d)*front.w+i-16/d]=mix(0,dst,int(256*fg));
   float bg=0;
   if(y>=960&&y<1392&&x>=272){
    bg=fade(x,b.x-1,b.x+1)*(1-fade(x,b.y-1,b.y+1))*fade(y,961,1002);
    // Extend the hidden part of the stocking by a few texels.
    int sample=i;
    if(x<a.y+10&&y<1085)sample=int((a.y+10+.4f*(a.y+10-x))/d);
    back.p[(j-960/d)*back.w+i-272/d]=mix(0,base.p[j*base.w+sample],int(256*bg));
   }
   // The opaque inner skirt replaces the exact regions exposed by the legs.
   // The transparent lacing below the hem is retained on the foot alone.
   float cover=fade(y,919,934)*fade(x,a.x-4,a.x)*(1-fade(x,a.y,a.y+3));
   // Use one continuous field across both legs. A tiny rectangle per shoe
   // would leave single-pixel remnants behind the moving heels.
   float start=1004+25*fade(x,379,456)+40*fade(x,459,560);
   cover=big(cover,fade(y,start,start+13)*envelope(x,142,194,635,720));
   if(y>=1194&&x<268)cover=1;
   if(y>=1182&&x>=430&&x<709)cover=1;
   if(cover>0){
    U silk=0;
    if(x>=80&&y<1216)silk=lining.p[(j-864/d)*lining.w+i-80/d];
    dst=mix(dst,silk,int(256*fade(cover,0,.59f)));
   }
  }
  lining.clear();return true;
 }
};
struct Gait {
 Pivot knee[2],ankle[2];
 void pose(float t,float legs,float follow,float kick,float heel){
  knee[0].set({304,883},-.127f+.233f*legs+.106f*kick+.035f*osc(t-350,3420));
  knee[1].set({355,999},.215f-.306f*follow-.148f*heel+.046f*osc(t-660,3420));
  ankle[0].set({177,1253},.09f-.14f*legs+.108f*heel+.052f*osc(t-720,3420));
  ankle[1].set({510,1147},-.13f+.18f*follow+.135f*kick+.035f*osc(t-940,3420));
 }
 V project(V p,int side)const{
  float foot=side?fade(p.x,451,539):fade(p.y,1190,1264);
  V q=ankle[side].apply(p,foot);
  return knee[side].apply(q,side?fade(p.y,997,1098):fade(p.y,914,1020));
 }
};
inline void silkFilter(Texture& tex,int amount,bool tint);
// Twenty-five original poses. Bake only the narrow shared wrist into the
// atlas once, then sample adjacent drawings into the live sleeve texture.
// Never interpolate the previously rendered hand back into its successor.
struct Palm {
 Texture keys;
 int last;
 bool prepare(const Texture& arm,int d){
  last=-1;
  if(!keys.load(176,960,720,d))return false;
  silkFilter(keys,d==1?64:72,false);
  for(int k=0;k<25;++k)for(int y=0;y<128/d;++y)for(int x=172/d;x<196/d;++x){
   int at=(k/5*144/d+16/d+y)*keys.w+k%5*192/d+x-16/d;
   float w=fade((x+.5f)*d,172,195);
   keys.p[at]=mix(keys.p[at],arm.p[y*arm.w+x],int(256*w+.5f));
  }
  return true;
 }
 void draw(Texture& arm,int d,float amount){
  int frame=limit(int(amount*6144+.5f),0,6144);
  if(frame==last)return;
  last=frame;
  int n=small(23,frame>>8);
  auto tile=[&](int k){return keys.p+(k/5*144/d+16/d)*keys.w+k%5*192/d;};
  const U* a=tile(n);const U* b=tile(n+1);
  for(int y=0;y<128/d;++y){
   U* dst=arm.p+y*arm.w+16/d;
   int row=y*keys.w;
   for(int x=0;x<180/d;++x)dst[x]=mix(a[row+x],b[row+x],frame-n*256);
  }
 }
};
// A small reconstruction filter at load time, shared by CPU and D3D.
// At 386 px a moving silhouette crosses about 2.3 source texels/pixel.
// Filter the premultiplied values, never RGB against a black matte.
inline void silkFilter(Texture& tex,int amount,bool tint){
 auto pass=[&](int stride,int line,int n,int count){
  for(int y=0;y<count;++y){
   U* row=tex.p+line*y;
   U a=row[0],b=row[stride];
   for(int x=1;x<n-1;++x){
    U c=row[(x+1)*stride];
    row[x*stride]=mix(b,mix(a,c,128),amount);
    a=b;b=c;
   }
  }
 };
 if(amount){pass(1,tex.w,tex.w,tex.h);pass(tex.w,1,tex.h,tex.w);}
 if(!tint)return;
 for(int i=0;i<tex.w*tex.h;++i){
  U& p=tex.p[i];int a=p>>24,r=(p>>16)&255,g=(p>>8)&255,b=p&255;
  if(a<12||b<=g||r>b+4)continue;
  int depth=small(22,(b-g)*2/7);
  // Restore cool half-tones in the lace; leave skin and white glints alone.
  p=U(a)<<24|U(big(0,r-depth*2/3))<<16|U(big(0,g-depth))<<8|U(small(a,b+depth/4));
 }
}
struct Layers {
 Palm palm;
 Feet feet;
 Texture atlas,arm,shade;
 void clear(){palm.keys.clear();atlas.clear();arm.clear();feet.clear();shade.clear();}
 bool prepare(Texture& base,int d){
  if(!feet.split(base,d)||!atlas.load(174,384,528,d))return false;
  silkFilter(atlas,d==2?78:64,true);
  arm.w=280/d;arm.h=212/d;arm.ratio=base.ratio;
  arm.p=(U*)alloc(Q(arm.w)*arm.h*4);if(!arm.p)return false;
  for(int j=0;j<arm.h;++j)for(int i=0;i<arm.w;++i){
   int x=500+i*d,y=632+j*d;
   U pixel=base.p[(y/d)*base.w+x/d];
   int coverage=0;
   for(int sy=0;sy<2;++sy)for(int sx=0;sx<2;++sx)
    coverage+=inside(x+(.25f+.5f*sx)*d,y+(.25f+.5f*sy)*d)?64:0;
   arm.p[j*arm.w+i]=mix(0,pixel,coverage);
  }
  // Diffuse contact shade follows the forearm, so it leaves the skirt
  // with the sleeve. Average only the premultiplied alpha at load time.
  if(!Feet::block(shade,280,212,d))return false;
  for(int j=0;j<arm.h;++j)for(int i=0;i<arm.w;++i){
   int sum=0;
   for(int v=-2;v<=2;++v)for(int u=-2;u<=2;++u){
    int x=limit(i+u*(4/d),0,arm.w-1),y=limit(j+v*(4/d),0,arm.h-1);
    sum+=arm.p[y*arm.w+x]>>24;
   }
   shade.p[j*shade.w+i]=mix(0,0xff472153,sum/118);
  }
  // The inset is opaque silk. A soft perimeter falls inside matching
  // pleats, away from hand contours. Never import a second hair silhouette.
  for(int j=0;j<384/d;++j)for(int i=0;i<384/d;++i){
   float x=448+(i+.5f)*d,y=544+(j+.5f)*d;
   float a=envelope(x,466,501,770,810)*envelope(y,613,644,843,904);
   a*=fade(y,638-(x-660)*.28f,664-(x-660)*.28f);
   if(a<=0)continue;
   U& dst=base.p[(544/d+j)*base.w+448/d+i];
   U src=atlas.p[j*atlas.w+i];
   if((src>>24)>250&&(dst>>24)>250)dst=mix(dst,src,int(256*a));
  }
  return true;
 }
 U smile(int i,int j,int d)const{return atlas.p[(384/d+4/d+j)*atlas.w+4/d+i];}
};
}
