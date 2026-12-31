#include "capture.cpp"
constexpr double PI=3.14159265359;
H cr;
void color(U c,double a=1){cairo_set_source_rgba(cr,((c>>16)&255)/255.,((c>>8)&255)/255.,(c&255)/255.,a);}
void txt(int x,int y,double size,const char* text,U col=0xf8f6ff,int weight=0){
 color(col);cairo_select_font_face(cr,"Noto Sans CJK SC",0,weight);cairo_set_font_size(cr,size);cairo_move_to(cr,x,y);cairo_show_text(cr,text);
}
void card(int x,int y,int w,int h,int radius,U col,double alpha){
 cairo_new_path(cr);color(col,alpha);int r=radius;
 cairo_arc(cr,x+w-r,y+r,r,-PI/2,0);cairo_arc(cr,x+w-r,y+h-r,r,0,PI/2);
 cairo_arc(cr,x+r,y+h-r,r,PI/2,PI);cairo_arc(cr,x+r,y+r,r,PI,PI*1.5);cairo_close_path(cr);cairo_fill(cr);
}
void star(double x,double y,double r,double v){
 color(0xece6ff,v);for(int j=0;j<8;j++){double a=j*PI/4,m=j%2?r*.23:r;
 if(!j)cairo_move_to(cr,x+m,y);else cairo_line_to(cr,x+std::cos(a)*m,y+std::sin(a)*m*1.28);}
 cairo_close_path(cr);cairo_fill(cr);
}
void gradient(H pattern){
 cairo_set_source(cr,pattern);cairo_paint(cr);cairo_pattern_destroy(pattern);
}

#ifndef BAI_PREVIEW_FPS
#define BAI_PREVIEW_FPS 30
#endif
constexpr int ww=960,hh=1200,FPS=BAI_PREVIEW_FPS;
static_assert(FPS==30||FPS==60);
constexpr U ice=0xc6eaff,whiteInk=0xfffbff,dim=0xbdb7da;
void rule(int x,int y,int x1,int y1,U col,double alpha){
 cairo_new_path(cr);color(col,alpha);cairo_move_to(cr,x,y);cairo_line_to(cr,x1,y1);cairo_set_line_width(cr,1.3);cairo_stroke(cr);
}
void cover(){
 H bg=cairo_pattern_create_linear(0,0,ww*0.65,hh);
 cairo_pattern_add_color_stop_rgba(bg,0,.069,.082,.165,1);
 cairo_pattern_add_color_stop_rgba(bg,.45,.157,.145,.292,1);
 cairo_pattern_add_color_stop_rgba(bg,1,.056,.075,.159,1);gradient(bg);
 H pt=cairo_pattern_create_radial(460,534,10,443,450,574);
 cairo_pattern_add_color_stop_rgba(pt,0,.72,.65,.94,.7);cairo_pattern_add_color_stop_rgba(pt,.72,.40,.35,.73,.23);
 cairo_pattern_add_color_stop_rgba(pt,1,.30,.29,.79,0);gradient(pt);
 for(int i=0;i<3;++i){
  color(i==1?ice:0xe7cdff,i==1?.14:.21);cairo_set_line_width(cr,1);
  cairo_arc(cr,480,558,351+25*i,0,PI*2);cairo_stroke(cr);
 }
 for(int i=0;i<120;i++){
  double r=i%5?373:367,k=i*PI/60;
  rule(480+std::cos(k)*r,558+std::sin(k)*r,480+std::cos(k)*379,558+std::sin(k)*379,0xcfd2ff,i%5?.18:.48);
 }
 star(69,75,19,1);
 txt(112,95,49,"小白",whiteInk,1);
 txt(255,88,26,"白龙娘桌宠",0xe0d9ff);
 card(773,45,132,59,29,0xc0baff,.13);txt(792,85,25,"4.0 P11",whiteInk,1);
 txt(112,134,18,"B A I    /    D E S K T O P    C O M P A N I O N",0xbbbfe5);
 rule(49,996,911,996,0xdad8ff,.33);
}
const char* titles[]={"掌心初雪","探头近景","摸摸头","轻碰龙角","飞一圈","趴着读星图","咖啡时间","抱星入眠","星轨夜航","霜雪居家","星绕龙角","一起读书","点亮今天","轻轻顺毛","月下衣橱","换个距离","我们的回忆","再看一眼"};
const char* captions[]={"轻点膝上的手，等她送你一片雪花。","把小白缩小，她会把下巴搁在袖子上。","呆毛又翘起来了？那就再摸一下。","轻一点，我的角会痒。","掠过桌面，转个弯，再回到出发的地方。","点一下书页，她会翻到下一张星图。","给自己留几分钟，喝杯咖啡吧。","嘘，星星已经睡着了。","天黑以后，把星座披在身上。","把月光织进袖口。明天见。","用鼠标绕脸画一圈，她会眨眼，唤来一颗星。","和小白一起读书。现在专注的任务是电磁感应。","专注完成，金色星光落下。演示已快进计时。","在额头上方轻轻往返，她会顺势闭眼、歪头。","三套衣服一起看，选好再换。","同一套衣服，也可以试试探头近景。","先遮住答案，试着自己想一想。","记得就延长间隔，想再练就留到明天。"};
H panels[4]{};int endMs=42000;
void portraitFrame(H background,int ms,int scene){
 cairo_set_source_surface(cr,background,0,0);cairo_paint(cr);
 for(int i=0;i<103;i++){
  double x=(311*i+131)%935+12,y=(23*i*i+173*i+181)%810+172;
  double alpha=.28+.2*std::sin(ms*.002+3.1*i);
  if(i%10==0)star(x,y,i%7+5,alpha+.12);
  else{color(0xe7ebff,alpha);cairo_arc(cr,x,y,(i%3)*.6+.83,0,PI*2);cairo_fill(cr);}
 }
 if(scene>=14){
  H page=panels[scene-14];
  int pw=cairo_image_surface_get_width(page),ph=cairo_image_surface_get_height(page);
  double k=small(790./pw,766./ph);
  int x=int((ww-pw*k)/2),y=int(557-ph*k/2);
  card(x-9,y-9,int(pw*k)+18,int(ph*k)+18,15,0xe4ddff,.34);
  cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,k,k);
  cairo_set_source_surface(cr,page,0,0);cairo_pattern_set_filter(cairo_get_source(cr),2);
  cairo_paint(cr);cairo_restore(cr);
  txt(79,155,16,"WINDOWS    /    实窗截取",ice);
 }else{
 H petBitmap=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
 double factor=small(1.,small(912./frame.pitch,816./frame.totalH()));
 double x=(ww-factor*frame.pitch)*.5,y=556-factor*frame.totalH()*.5;
 if(stage==Airborne){
  factor=small(904./(workRect.r-workRect.l),825./(workRect.b-workRect.t));
  x=28+(displayAt.x-workRect.l)*factor;y=556+(displayAt.y-workRect.t-(workRect.b-workRect.t)*.5)*factor;
 }
 cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,factor,factor);
 cairo_set_source_surface(cr,petBitmap,0,0);cairo_pattern_set_filter(cairo_get_source(cr),2);
 cairo_paint_with_alpha(cr,opacity/255.);cairo_restore(cr);
 cairo_surface_destroy(petBitmap);
 if(ms>=28200&&ms<=29400){
  double end=(ms-28200)*2*PI/1180;
  for(int j=10;j>=0;--j){
   double a=end-j*.068;if(a<0)continue;
   double cx=x+factor*(frame.pad+frame.w*.46+frame.h*.185*std::cos(a));
   double cy=y+factor*(frame.pad+frame.h*.52+frame.h*.185*std::sin(a));
   if(j==0)star(cx,cy,11,1);
   else{color(ice,.6-j*.05);cairo_arc(cr,cx,cy,4-j*.3,0,PI*2);cairo_fill(cr);}
  }
 }
 if(ms>=38300&&ms<=39700){
  double a=(ms-38300)*PI/380;
  double px=x+factor*(frame.pad+frame.w*.46+frame.h*.121*std::cos(a));
  double py=y+factor*(frame.pad+frame.h*.45);
  color(0x544486,.72);cairo_arc(cr,px,py,15,0,2*PI);cairo_fill(cr);
  star(px,py,11,1);
 }
 }
 char index[48];std::snprintf(index,48,"%02d    /    %02d",scene+1,endMs==42000?14:18);
 txt(56,1063,39,titles[scene],whiteInk,1);txt(758,1060,23,index,dim);
 txt(57,1124,29,captions[scene],0xe6e6ff);
 card(57,1164,846,4,2,0x5b5886,.55);
 card(57,1164,big(4,ms*846/endMs),4,2,ice,.97);
}
#ifndef BAI_SHORT
int main(int argc,char** argv){
 int size=argc>1?std::atoi(argv[1]):770;
 bool video=argc==1,take=argc>2;
 initDemo(size);cfg.quiet=0;
 // Windows CI creates these with PrintWindow on the test application only.
 if(video||take){
  const char* names[]={"wardrobe","closeup","memories","reveal"};
  int loaded=0;
  for(int i=0;i<4;i++){
   char name[80];std::snprintf(name,80,"obj/panel/%s.png",names[i]);
   H img=cairo_image_surface_create_from_png(name);
   if(cairo_surface_status(img)){cairo_surface_destroy(img);continue;}
   panels[i]=img;loaded++;
  }
  TEST(!loaded||loaded==4);if(loaded)endMs=52000;
 }
 H bg=cairo_image_surface_create(0,ww,hh),screen=cairo_image_surface_create(0,ww,hh);
 cr=cairo_create(bg);cover();cairo_destroy(cr);cr=cairo_create(screen);
 Q zero=ticks;double cpu=0;int n=0;
 act(PLAY_REEL);
 int keyshots[]={750,2960,3700,4766,5467,7167,8180,8570,8980,9834,10750,12340,13020,14340,14834,15150,16634,18430,21750,24830,26800,30000,30600,33200,35600,36100,38900,39600,40000,41300,43000,45500,48000,51000};
 for(int i=0;i<endMs*FPS/1000;++i){
  int ms=i*1000/FPS;
  now=ticks=zero+ms;
  int scene=ms>=25800?9:ms>=23400?8:0;
  if(ms==23400){endReel();act(VIEW_BODY);act(NIGHT);}
  if(ms==25800){act(VIEW_PEEK);act(KNIT);}
  if(ms<2350)mouse={displayAt.x+frame.pitch/2+int(std::cos(ms*.002)*frame.h*.83),displayAt.y+frame.h/7};
  else if(ms<5050)mouse={displayAt.x+frame.pitch/2+int(std::sin(ms*.002)*frame.h*.27),displayAt.y+frame.h/2};
  else mouse={9000,9000};
  if(ms==28200){cfg.quiet=0;act(SILVER);dismiss();act(VIEW_PEEK);book.follow=1;}
  if(ms>=28200&&ms<=29400){
   double a=(ms-28200)*2*PI/1180;
   mouse={displayAt.x+frame.pad+frame.w*46/100+int(frame.h*.185*std::cos(a)),displayAt.y+frame.pad+frame.h*52/100+int(frame.h*.185*std::sin(a))};
  }
  if(ms==29700)TEST(fx.cometAt&&!fx.reward);
  if(ms==31800){mouse={9000,9000};act(SILVER);dismiss();startOne(1,L"电磁感应");dir.lounge=true;}
  // Advance the test clock to the deadline. The production completion path
  // awards minutes, starts the break, and triggers the golden trail.
  if(ms==34800){zero+=57000;now=ticks=zero+ms;tick();TEST(focus.phase==2&&fx.reward);}
  if(ms>=28200)scene=ms<31800?10:ms<34800?11:12;
  if(ms==37800){stopOne();act(VIEW_PEEK);act(NIGHT);dismiss();fx.reset();mouse={9000,9000};}
  if(ms>=38300&&ms<=39700){
   double a=(ms-38300)*PI/380;
   mouse={displayAt.x+frame.pad+frame.w*46/100+int(frame.h*.121*std::cos(a)),displayAt.y+frame.pad+frame.h*45/100};
  }
  if(ms==39600)TEST(fx.petting.begin&&temper.get(now)==Cozy);
  if(ms>=37800)scene=ms<42000?13:14+(ms-42000)/2500;
  auto clock=std::clock();
  PetProc(pet,0x113,1,0);
  cpu+=double(std::clock()-clock)/CLOCKS_PER_SEC;
  if(ms<23400)scene=reelScene;
  TEST(scene>=0&&scene<18);
  if(i%FPS==FPS-1)PetProc(pet,0x113,2,0);
  inspect(i);n++;
  bool snap=false;char file[48];
  if(take||video)for(auto k:keyshots)if((k*FPS+999)/1000==i){snap=true;std::snprintf(file,48,"obj/frame-%05d.png",k);}
  if(!video&&!snap)continue;
  portraitFrame(bg,ms,scene);cairo_surface_flush(screen);
  if(snap)TEST(!cairo_surface_write_to_png(screen,file));
  if(video)std::fwrite(cairo_image_surface_get_data(screen),4,ww*hh,stdout);
 }
 std::fprintf(stderr,"Size %d px. %d frames, render CPU %.3f ms/frame including loads. Empty %d, alpha errors %d, edge pixels %d, outside work area %d.\n",size,n,1000.*cpu/n,empty,violation,borders,clipped);
 cairo_destroy(cr);cairo_surface_destroy(screen);cairo_surface_destroy(bg);
 for(auto p:panels)if(p)cairo_surface_destroy(p);
 freeFrame();TEST(live.empty()&&liveBytes==0);
 return violation||borders||empty||clipped?1:0;
}
#endif
