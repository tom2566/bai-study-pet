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
// The front ruffle belongs to the torso. The lined back of the skirt
// is behind both legs. No hidden portion of a crossed shin is mirrored.
inline void silkFilter(Texture& tex,int amount,bool tint);
struct Feet {
 Texture front,back,lining;
 void clear(){front.clear();back.clear();lining.clear();}
 static bool block(Texture& a,int w,int h,int d){
  a.w=w/d;a.h=h/d;a.ratio=1.f/d;
  a.p=(U*)alloc(Q(a.w)*a.h*4);return a.p!=nullptr;
 }
 bool prepare(Texture& base,int d){
  if(!front.load(179,352,800,d)||!back.load(180,352,800,d)||
     !lining.load(175,640,352,d))return false;
  Texture skirt{};
  if(!skirt.load(178,1024,624,d))return false;
  int amount=d==2?78:64;
  silkFilter(front,amount,true);silkFilter(back,amount,true);
  silkFilter(lining,amount,true);silkFilter(skirt,amount,true);
  // The moving arm has already been lifted from the uncut portrait.
  for(int j=688/d;j<base.h;++j){
   int row=j-688/d;
   for(int i=0;i<base.w;++i){
    U& px=base.p[j*base.w+i];
    U src=row<skirt.h?skirt.p[row*skirt.w+i]:0;
    px=row<24/d?mix(px,src,int(256*fade(float(row*d),0,22))):src;
   }
  }
  skirt.clear();return true;
 }
};
struct Gait {
 Pivot hip[2],knee[2],ankle[2];
 V lift[2];float depth[2];
 void pose(float t,float legs,float follow,float kick,float heel,
           float frontSwing,float rearSwing,float frontPoint,float rearPoint){
  // Both femurs pivot in the sash frame. A short projected far shin
  // folds back, following the near leg instead of scissoring across it.
  const float sway=osc(t-350,3420);
  const float lag=osc(t-610,3420);
  hip[0].set({477,772},.031f*sway+.15f*frontSwing+.032f*legs);
  hip[1].set({600,776},.028f*lag-.11f*rearSwing+.021f*follow);
  // Keep the knees under the skirt. The tucked leg responds later and
  // stays slightly closer to the front boot, even at maximum extension.
  float settle=osc(t-810,3420);
  // The skirt hides the proximal thighs. A bent leg projects a shorter
  // shin. Change the knee-to-cuff span, then carry the entire boot as a
  // rigid unit. The far ankle trails the leading knee on take-off.
  float tuck=limit(.55f*follow+.30f*heel-.95f*rearSwing,0.f,1.f);
  float reach=limit(.60f*legs+.26f*kick+.82f*frontSwing,0.f,1.f);
  lift[0]={-5*reach,-10*reach-5*sway};
  lift[1]={-3*tuck,-8*tuck-4*settle};
  depth[0]=9*reach+3*(1-lag);
  depth[1]=28*tuck+5*(1-settle);

  knee[0].set({419,882},-.041f+.050f*legs+.037f*kick+.020f*sway+.33f*frontSwing);
  knee[1].set({534,916},.107f+.039f*follow-.019f*heel+.027f*settle+.14f*rearSwing);
  ankle[0].set({340,1211},.019f-.078f*legs+.045f*heel+.034f*osc(t-720,3420)+.54f*frontPoint);
  ankle[1].set({543,1161},-.098f+.098f*follow-.058f*kick+.034f*osc(t-1110,3420)+.30f*rearPoint);
 }
 V project(V p,int side)const{
  const float cuff=ankle[side].at.y;
  V q=ankle[side].apply(p,fade(p.y,cuff-60,cuff+10));
  const float joint=knee[side].at.y;
  q.y-=depth[side]*fade(p.y,joint,cuff-35);
  q=knee[side].apply(q,fade(p.y,joint-33,joint+52))+lift[side]*fade(p.y,782,joint);
  return hip[side].apply(q);
 }
};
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
 Texture atlas,arm,shade,lids;
 void clear(){palm.keys.clear();atlas.clear();lids.clear();arm.clear();feet.clear();shade.clear();}
 bool prepare(Texture& base,int d){
  if(!atlas.load(174,384,528,d))return false;
  silkFilter(atlas,d==2?78:64,true);
  if(!lids.load(177,960,720,d))return false;
  silkFilter(lids,d==2?101:70,false);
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
  return feet.prepare(base,d);
 }
 U smile(int i,int j,int d)const{return atlas.p[(384/d+4/d+j)*atlas.w+4/d+i];}
};
}
