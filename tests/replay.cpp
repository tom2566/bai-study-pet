// Input: gzip-decoded windows-reel.gz. Preserve every position and hold the
// last captured bitmap until the next timestamp. No optical flow.
#include <vector>
#define BAI_SHORT
#include "preview.cpp"
struct Sample {int t,x,y,w,h,alpha;std::vector<B> data;};
int main(int argc,char** argv){
 TEST(argc>=2&&argc<=7);
 FILE* stream=std::fopen(argv[1],"rb");TEST(stream);
 U times[7]{};size_t markCount=std::fread(times,4,7,stream);std::fclose(stream);
 TEST((markCount==4||markCount==5||markCount==7)&&times[0]>0);
 for(size_t j=1;j<markCount;j++)TEST(times[j]>times[j-1]&&times[j]<120000);
 U* marks=times+(markCount==7?2:0);
 int tour=int(times[markCount-1]);int hello=markCount>=5?int(marks[3]):tour;
 auto marker=[](const char* path,U* values,size_t count){
  FILE* f=std::fopen(path,"rb");TEST(f);TEST(std::fread(values,4,count,f)==count);
  TEST(std::fgetc(f)==EOF);std::fclose(f);TEST(values[0]==15&&values[1]>0);
 };
 U stretch[2]{},life[2]{},wave[3]{},step[3]{},flight[3]{};
 if(argc>2)marker(argv[2],stretch,2);
 if(argc>3)marker(argv[3],life,2);
 if(argc>4){marker(argv[4],wave,3);TEST(wave[2]>wave[1]&&wave[2]<U(tour));}
 if(argc>5){marker(argv[5],step,3);TEST(step[2]>step[1]&&step[2]<U(tour));}
 if(argc>6){marker(argv[6],flight,3);TEST(flight[2]>flight[1]&&flight[2]<U(tour));}
 if(stretch[1]&&life[1])TEST(stretch[1]<life[1]);
 if(life[1]&&wave[1])TEST(life[1]<wave[1]);
 if(step[1])TEST(life[1]<step[1]&&step[2]<wave[1]);
 if(flight[1])TEST(step[2]<flight[1]&&flight[2]<wave[1]);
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
 TEST(!samples.empty()&&samples.back().t>=tour+23900);
 TEST(maxX-minX<2048&&maxY-minY<1200);
 // Manual FLY can travel farther than the old staged reel. Retain every
 // native pixel and widen the canvas instead of scaling/cropping the pet.
 int w=big(1280,(maxX-minX+95)/2*2),h=big(928,(maxY-minY+185)/2*2);
 std::fprintf(stderr,"Native replay canvas %dx%d, samples %zu, bounds %d,%d..%d,%d\n",w,h,samples.size(),minX,minY,maxX,maxY);
 int x0=(w-maxX-minX)/2,y0=(h-maxY-minY)/2-14;
 H canvas=cairo_image_surface_create(0,w,h),bg=cairo_image_surface_create(0,w,h);cr=cairo_create(bg);
 H night=cairo_pattern_create_radial(w*859./1280,h*415./928,50,w*840./1280,h*481./928,big(w,h)*.75);
 cairo_pattern_add_color_stop_rgba(night,0,.29,.25,.46,1);
 cairo_pattern_add_color_stop_rgba(night,.6,.144,.139,.26,1);
 cairo_pattern_add_color_stop_rgba(night,1,.067,.069,.14,1);gradient(night);
 for(int j=1;j<170;j++)star(31+j*73%(w-66),90+j*j*11%(h-228),j%7?1.4:4,.24+j%6*.042);
 star(58,53,12,1);txt(87,62,28,step[1]?"小白    /    P19   BREAKTHROUGH":wave[1]?"小白    /    P18   MOTION RIG":"小白    /    4.0   NATIVE",0xfaf7ff,1);
 txt(w-375,60,20,"WINDOWS    ·    NATIVE CAPTURE",0xe0dafd,1);
 rule(46,h-94,w-46,h-94,ice,.26);
 txt(46,h-44,23,"Windows 原生测试窗口录制    ·    背景与字幕后加",0xd2ceed);
 cairo_destroy(cr);cr=cairo_create(canvas);
 size_t k=0;
 int frames=(tour+24000)*30/1000;
 for(int i=0;i<frames;i++){
  int t=i*1000/30;
  while(k+1<samples.size()&&samples[k+1].t<=t)++k;
  auto& s=samples[k];
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);
  int ends[]={2350,5010,6600,7980,13660,17750,20150,23400};
  int scene=0;while(scene<8&&t-tour>=ends[scene])scene++;
  if(flight[1]&&t>=int(flight[1])&&t<=int(flight[2])){
   txt(78,h-119,28,"飞一圈    /    新全身飞行骨架",whiteInk,1);
  }else if(step[1]&&t>=int(step[1])&&t<=int(step[2])){
   txt(78,433,51,"踢腿回应",whiteInk,1);
   txt(80,498,21,"轻点靴子，身体跟着回应。",0xd5ccf5);
  }else if(wave[1]&&t>=int(wave[1])&&t<=int(wave[2])){
   txt(78,433,51,"挥手问候",whiteInk,1);
   txt(80,498,21,"月白机能    /    新骨骼动作",0xd5ccf5);
  }else if(life[1]&&t>=int(life[1])&&t<int(life[1])+LifeBeat::duration){
   txt(78,433,51,"开心回应",whiteInk,1);
   txt(80,498,21,"长按额头，再松开。",0xd5ccf5);
  }else if(stretch[1]&&t>=int(stretch[1])&&t<int(stretch[1])+StretchPose::duration){
   txt(78,433,51,"展开龙翼",whiteInk,1);
   txt(80,498,21,"月白机能    /    经典坐姿",0xd5ccf5);
  }else if(markCount==7&&t<int(times[1])){
   bool opening=t<int(times[0]);
   txt(78,433,51,opening?"翻开书页":"收起书本",whiteInk,1);
   txt(80,498,21,"月白机能    /    经典坐姿",0xd5ccf5);
  }else if(t>=hello&&t<tour){
   txt(78,433,51,"挥手问候",whiteInk,1);
   txt(80,498,21,"嗨，很高兴见到你。",0xd5ccf5);
  }else if(t<tour){
   bool first=t<int(marks[1]);
   txt(78,433,51,first?"掌心星河":"琥珀蝶",whiteInk,1);
   const char* hint=t<int(marks[0])?"按住手背，让星星多停一会儿。":"松开，送它回到夜空。";
   txt(80,498,21,first?hint:"换上霜雪居家，轻点手背。",0xd5ccf5);
  }else if(scene!=4&&s.x>380){
   txt(78,433,51,scene==8?"回到桌面":titles[scene],whiteInk,1);
   txt(80,498,21,scene==8?"晚点再见。":captions[scene],0xd5ccf5);
  }
  H layer=cairo_image_surface_create_for_data(s.data.data(),0,s.w,s.h,s.w*4);
  cairo_set_source_surface(cr,layer,x0+s.x,y0+s.y);cairo_paint_with_alpha(cr,s.alpha/255.);
  cairo_surface_destroy(layer);
  char tm[60];std::snprintf(tm,sizeof(tm),"%02d:%02d    /    %02d:%02d",t/60000,t/1000%60,frames/1800,frames/30%60);
  txt(w-240,h-44,21,tm,ice,1);rule(46,h-94,46+(w-92)*i/(frames-1),h-94,whiteInk,.92);
  cairo_surface_flush(canvas);std::fwrite(cairo_image_surface_get_data(canvas),4,w*h,stdout);
 }
 cairo_destroy(cr);cairo_surface_destroy(bg);cairo_surface_destroy(canvas);
}
