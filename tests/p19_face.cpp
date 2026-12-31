#include "capture.cpp"
#include <algorithm>
#include <vector>
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):386;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 U* idle=pixelsFor(resourceBase(Moon));U* shut=pixelsFor(113);TEST(idle&&shut);
 int n=frame.pitch*frame.totalH();std::vector<U> baseline(n);
 Q zero=now;bool film=argc>2&&!std::strcmp(argv[2],"film");
 int changed=0;
 for(int i=0;i<180;i++){
  int t=i*1000/30;now=zero+t;
  int pout=small(ease(t-340,700),ease(2700-t,520)),joy=small(ease(t-2750,350),ease(5300-t,620));
  int lids=peak(t-2890,390)/4+peak(t-4200,250)/4;
  if(i==0||i==30||i==95||i==179){
   frame.draw(bits,idle,shut,Idle,now,lids,t,0,&fx,0,nullptr,false,nullptr,-1,nullptr);
   std::copy(bits,bits+n,baseline.begin());
  }
  FaceBlend expression{pout,joy};
  frame.draw(bits,idle,shut,Idle,now,lids,t,0,&fx,0,nullptr,false,nullptr,-1,nullptr,&expression);
  inspect(i);
  if(i==0||i==30||i==95||i==179){
   int count=0;
   for(int y=0;y<frame.totalH();y++)for(int x=0;x<frame.pitch;x++){
    int j=y*frame.pitch+x;
    if(bits[j]==baseline[j])continue;
    count++;int nx=(x-frame.pad)*1000/frame.w,ny=(y-frame.pad)*1000/frame.h;
    TEST(nx>298&&nx<655&&ny>135&&ny<310);
    TEST((bits[j]>>24)==(baseline[j]>>24));
   }
   if(!pout&&!joy)TEST(!count);
   else {TEST(count>10);changed+=count;}
  }
  if(film)std::fwrite(bits,4,n,stdout);
 }
 TEST(changed>80&&!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS original-face local flow %d (%d checks), changed probe pixels %d\n",h,checks,changed);
}
