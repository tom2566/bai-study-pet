// Input: gzip-decoded windows-reel.gz. Preserve every position and hold the
// last captured bitmap until the next timestamp. No optical flow.
#include <vector>
#define BAI_SHORT
#include "preview.cpp"
struct Sample {int t,x,y,w,h,alpha;std::vector<B> data;};
int main(){
 std::vector<Sample> samples;
 int minX=100000,minY=minX,maxX=-minX,maxY=maxX;
 for(;;){
  int hd[6];size_t n=std::fread(hd,4,6,stdin);if(!n)break;
  TEST(n==6&&hd[3]>0&&hd[4]>0&&hd[3]<=2048&&hd[4]<=2048);
  Sample s{hd[0],hd[1],hd[2],hd[3],hd[4],hd[5]};
  minX=small(minX,s.x);maxX=big(maxX,s.x+s.w);minY=small(minY,s.y);maxY=big(maxY,s.y+s.h);
  s.data.resize(s.w*s.h*4);TEST(std::fread(s.data.data(),1,s.data.size(),stdin)==s.data.size());
  if(samples.size()&&samples.back().data.size()==s.data.size())
   for(size_t i=0;i<s.data.size();i++)s.data[i]^=samples.back().data[i];
  samples.push_back(std::move(s));
 }
 TEST(!samples.empty()&&samples.back().t>=23900);
 int w=1280,h=928;
 TEST(maxX-minX<1240&&maxY-minY<744);
 int x0=(w-maxX-minX)/2,y0=(h-maxY-minY)/2-14;
 H canvas=cairo_image_surface_create(0,w,h),bg=cairo_image_surface_create(0,w,h);cr=cairo_create(bg);
 H night=cairo_pattern_create_radial(859,415,50,840,481,940);
 cairo_pattern_add_color_stop_rgba(night,0,.29,.25,.46,1);
 cairo_pattern_add_color_stop_rgba(night,.6,.144,.139,.26,1);
 cairo_pattern_add_color_stop_rgba(night,1,.067,.069,.14,1);gradient(night);
 for(int j=1;j<170;j++)star(31+j*73%1214,90+j*j*11%700,j%7?1.4:4,.24+j%6*.042);
 star(58,53,12,1);txt(87,62,28,"小白    /    4.0   PREVIEW   8",0xfaf7ff,1);
 txt(905,60,20,"WINDOWS    ·    NATIVE CAPTURE",0xe0dafd,1);
 rule(46,834,1234,834,ice,.26);
 txt(46,884,23,"Windows 原生测试窗口录制    ·    背景与字幕后加",0xd2ceed);
 cairo_destroy(cr);cr=cairo_create(canvas);
 size_t k=0;
 for(int i=0;i<720;i++){
  int t=i*1000/30;
  while(k+1<samples.size()&&samples[k+1].t<=t)++k;
  auto& s=samples[k];
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);
  int ends[]={2350,5010,6600,7980,13660,17750,20150,23400};
  int scene=0;while(scene<8&&t>=ends[scene])scene++;
  if(scene!=4&&s.x>380){
   txt(125,433,51,scene==8?"回到桌面":titles[scene],whiteInk,1);
   txt(127,498,22,scene==8?"晚点再见。":captions[scene],0xd5ccf5);
  }
  H layer=cairo_image_surface_create_for_data(s.data.data(),0,s.w,s.h,s.w*4);
  cairo_set_source_surface(cr,layer,x0+s.x,y0+s.y);cairo_paint_with_alpha(cr,s.alpha/255.);
  cairo_surface_destroy(layer);
  char tm[60];std::snprintf(tm,sizeof(tm),"00:%02d    /    00:24",t/1000);
  txt(1040,884,21,tm,ice,1);rule(46,834,46+1188*i/719,834,whiteInk,.92);
  cairo_surface_flush(canvas);std::fwrite(cairo_image_surface_get_data(canvas),4,w*h,stdout);
 }
 cairo_destroy(cr);cairo_surface_destroy(bg);cairo_surface_destroy(canvas);
}
