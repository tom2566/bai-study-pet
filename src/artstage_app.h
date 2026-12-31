#pragma once
#include "artstage_data.h"
// Opt-in artwork stage. The registered patch atlas is decoded once at
// the actual viewport scale. Every presented frame replaces only the
// art's authored ROI. The original mode and all its gestures stay intact.
struct AppArtStage {
 atelier::Player player{};
 U* base{};U* pages[64]{};
 int viewportW{},viewportH{},viewW{},viewH{},viewLeft{},viewTop{},left{},top{},width{},height{},tileW{},tileH{},gutterX{},gutterY{};
 int baseW{},baseH{},cacheW{},cacheH{};bool fullFrame{};
 int srcX[1664]{},srcY[2048]{},baseX[1664]{},baseY[2048]{};
 int invites{};
 static bool available(){return atelier::data::enabled&&atelier::valid(atelier::data::clip);}
 bool active()const{return player.active;}
 bool playing()const{return player.moving();}
 void clearTextures(){
  release(base);base=nullptr;
  for(auto& p:pages){release(p);p=nullptr;}
  viewportW=viewportH=viewW=viewH=viewLeft=viewTop=left=top=width=height=tileW=tileH=gutterX=gutterY=baseW=baseH=cacheW=cacheH=0;fullFrame=false;
 }
 void stop(){player.clear();clearTextures();invites=0;}
 bool load(const Frame& f){
  if(!available()||f.w<1||f.h<1||f.w>1664||f.h>2048)return false;
  if((base||(fullFrame&&pages[0]))&&viewportW==f.w&&viewportH==f.h)return true;
  clearTextures();
  const auto& clip=atelier::data::clip;const auto& s=clip.spec;
  // Isotropic art fit. Padding/aspect differences in calibrated
  // source assets must not stretch the approved face.
  if(L(f.w)*s.sourceH<=L(f.h)*s.sourceW){viewW=f.w;viewH=big(1,int((L(f.w)*s.sourceH+s.sourceW/2)/s.sourceW));}
  else{viewH=f.h;viewW=big(1,int((L(f.h)*s.sourceW+s.sourceH/2)/s.sourceH));}
  viewW=small(viewW,f.w);viewH=small(viewH,f.h);viewLeft=(f.w-viewW)/2;viewTop=(f.h-viewH)/2;
  left=int((L(s.roiX)*viewW+s.sourceW/2)/s.sourceW);
  top=int((L(s.roiY)*viewH+s.sourceH/2)/s.sourceH);
  width=int((L(s.roiX+s.roiW)*viewW+s.sourceW/2)/s.sourceW)-left;
  height=int((L(s.roiY+s.roiH)*viewH+s.sourceH/2)/s.sourceH)-top;
  if(width<1||height<1||left<0||top<0||left+width>viewW||top+height>viewH){clearTextures();return false;}
  // Decode no larger than authored source detail. At 960px a small
  // calibrated art clip is upsampled once per presented frame from its
  // source cache, instead of storing every animation frame enlarged.
  baseW=small(viewW,s.sourceW);baseH=small(viewH,s.sourceH);
  cacheW=small(width,s.roiW);cacheH=small(height,s.roiH);
  gutterX=big(1,int((L(clip.gutter)*cacheW+s.roiW/2)/s.roiW));
  gutterY=big(1,int((L(clip.gutter)*cacheH+s.roiH/2)/s.roiH));
  tileW=cacheW+2*gutterX;tileH=cacheH+2*gutterY;
  fullFrame=!s.roiX&&!s.roiY&&s.roiW==s.sourceW&&s.roiH==s.sourceH;
  Q bytes=fullFrame?0:4ULL*baseW*baseH;
  for(int i=0;i<clip.pageCount;i++){
   const auto& p=clip.pages[i];int w=tileW*p.cols,h=tileH*p.rows;
   if(w<1||h<1||w>8192||h>8192){clearTextures();return false;}
   bytes+=4ULL*w*h;
  }
  // Optional mode has a bounded resident texture budget. No per-frame
  // PNG decode and no allocation storm during reverse playback.
  if(bytes>128ULL*1024*1024){clearTextures();return false;}
  if(!fullFrame){
   base=decodeAt(clip.baseResource,baseW,baseH);
   if(!base){clearTextures();return false;}normalizeAlpha(base,baseW*baseH);
  }
  for(int i=0;i<clip.pageCount;i++){
   const auto& p=clip.pages[i];int w=tileW*p.cols,h=tileH*p.rows;
   pages[i]=decodeAt(p.resource,w,h);
   if(!pages[i]){clearTextures();return false;}normalizeAlpha(pages[i],w*h);
  }
  for(int x=0;x<viewW;x++)baseX[x]=limit(int(L(2*x+1)*baseW*128/viewW)-128,0,big(0,(baseW-1)*256));
  for(int y=0;y<viewH;y++)baseY[y]=limit(int(L(2*y+1)*baseH*128/viewH)-128,0,big(0,(baseH-1)*256));
  for(int x=0;x<width;x++)srcX[x]=limit(int(L(2*x+1)*cacheW*128/width)-128+gutterX*256,0,(tileW-1)*256);
  for(int y=0;y<height;y++)srcY[y]=limit(int(L(2*y+1)*cacheH*128/height)-128+gutterY*256,0,(tileH-1)*256);
  viewportW=f.w;viewportH=f.h;return true;
 }
 bool enter(const Frame& f,Q now){
  stop();if(!load(f))return false;
  player.enter(now);return true;
 }
 atelier::Point model(const Frame& f,int sx,int sy)const{
  const auto& s=atelier::data::clip.spec;
  return {int(L(sx-f.pad-viewLeft)*s.sourceW/big(1,viewW)),int(L(sy-f.pad-viewTop)*s.sourceH/big(1,viewH))};
 }
 bool near(const Frame& f,int sx,int sy,bool opaque)const{
  if(!active()||!opaque)return false;
  auto p=model(f,sx,sy);const auto& s=atelier::data::clip.spec;
  return atelier::faceHit(s,p)||atelier::letterHit(s,player.phase,p);
 }
 bool click(const Frame& f,int sx,int sy,bool opaque,Q now){
  bool invite=player.click(now,atelier::data::clip.spec,model(f,sx,sy),opaque);
  if(invite)invites++;return invite;
 }
 Pt letterCenter(const Frame& f)const{
  atelier::Point p[4];const auto& s=atelier::data::clip.spec;atelier::letterAt(s,player.phase,p);
  int x=0,y=0;for(auto q:p){x+=q.x;y+=q.y;}
  return {f.pad+viewLeft+int(L(x)*viewW/(4*s.sourceW)),f.pad+viewTop+int(L(y)*viewH/(4*s.sourceH))};
 }
 int frameIndex()const{return atelier::frameAt(atelier::data::clip.spec,player.phase);}
 static U sample(const U* img,int stride,int w,int h,int x,int y){
  int i=x>>8,j=y>>8,r=small(i+1,w-1),b=small(j+1,h-1);
  int a=x&255,z=y&255;
  return mix(mix(img[j*stride+i],img[j*stride+r],a),mix(img[b*stride+i],img[b*stride+r],a),z);
 }
 bool draw(const Frame& f,U* dst,Q now,bool hover){
  if(!active()||!dst||!load(f))return false;
  const auto& c=atelier::data::clip;player.observe(now,c.spec,hover);
  int index=frameIndex();
  for(int y=0;y<f.totalH();y++){
   U* row=dst+y*f.pitch;
   for(int x=0;x<f.pitch;x++)row[x]=0;
   if(!fullFrame&&y>=f.pad+viewTop&&y<f.pad+viewTop+viewH){
    int j=y-f.pad-viewTop;
    for(int x=0;x<viewW;x++)row[f.pad+viewLeft+x]=baseW==viewW&&baseH==viewH?base[j*baseW+x]:sample(base,baseW,baseW,baseH,baseX[x],baseY[j]);
   }
  }
  // Both clip endpoints intentionally use the exact same decoded
  // base artwork. All intermediate patches are authored geometry
  // samples, not whole-image texture/opacity cross-fades.
  if(!fullFrame&&(index==0||index==c.spec.frameCount-1))return true;
  const auto& ref=c.refs[index];const auto& p=c.pages[ref.page];
  const U* image=pages[ref.page];int stride=p.cols*tileW;
  int ox=(ref.index%p.cols)*tileW+gutterX,oy=(ref.index/p.cols)*tileH+gutterY;
  int feather=big(1,small(4,f.h/190));
  for(int y=0;y<height;y++){
   U* row=dst+(f.pad+viewTop+top+y)*f.pitch+f.pad+viewLeft+left;
   bool direct=cacheW==width&&cacheH==height;
   const U* tile=direct?image+(oy+y)*stride+ox:nullptr;
   const U* tileBase=image+(oy-gutterY)*stride+ox-gutterX;
   for(int x=0;x<width;x++){
    U pixel=direct?tile[x]:sample(tileBase,stride,tileW,tileH,srcX[x],srcY[y]);
    // Packer extended the ROI with known unchanged original pixels.
    // Only this safe margin compensates for atlas resize rounding; the
    // moving face/hand/letter pixels in the interior are 100% authored.
    int edge=small(small(x,width-1-x),small(y,height-1-y));
    int a=fullFrame?256:small(256,edge*256/feather);row[x]=a==256?pixel:mix(row[x],pixel,a);
   }
  }
  return true;
 }
};
AppArtStage artStage;
