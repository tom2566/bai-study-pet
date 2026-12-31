// An input-driven demonstration. The same PetProc as Bai.exe processes every
// press, release and drag. Only the background, captions and cursor are added.
#define BAI_SHORT
#include "preview.cpp"
static L localPoint(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
struct Beat {int first,down,up,x,y;Spot spot;const char* title;const char* line;};
constexpr Beat beats[]={
 {0,33,106,374,360,Head,"按住额头","稍微停一会儿，她会闭上眼睛，轻轻靠过来。"},
 {166,197,204,572,158,Horn,"轻碰龙角","角尖亮一下，小白会往另一边躲。"},
 {284,308,313,422,402,Head,"摸摸头","再摸一下，她就消气了。"},
 {414,450,459,155,332,Wing,"拨动翅膀","碰到的这侧先动，另一侧跟着轻轻一颤。"},
 {546,579,590,906,559,Tail,"碰一下尾巴","尾尖先缩一下，再轻轻甩开。"},
 {682,712,793,472,329,Body,"拖动与松手","衣摆和发梢跟着移动，松手时轻轻回弹。"}
};
int main(int argc,char** argv){
 int px=argc>1?std::atoi(argv[1]):768;
 bool video=argc==1;
 initDemo(px);cfg.quiet=cfg.eco=0;book.follow=1;
 act(NIGHT);act(VIEW_PEEK);dismiss();now=ticks+=530;draw();nextBlink=now+2290;
 H bg=cairo_image_surface_create(0,ww,hh),screen=cairo_image_surface_create(0,ww,hh);
 cr=cairo_create(bg);cover();cairo_destroy(cr);cr=cairo_create(screen);
 int scene=0,x=0,y=0;Pt origin=displayAt;
 Q zero=now;
 int stills[]={17,42,70,112,124,200,209,224,321,329,345,358,424,455,468,583,602,767,808};
 for(int i=0;i<870;++i){
  now=ticks=zero+i*1000/60;
  if(scene+1<count(beats)&&i==beats[scene+1].first)++scene;
  const auto& b=beats[scene];
  if(i==414){act(SILVER);act(VIEW_BODY);dismiss();draw();origin=displayAt;}
  if(i==682){act(TEMP_IDLE);origin=displayAt;}
  int cx=frame.pad+frame.w*b.x/1000,cy=frame.pad+frame.h*b.y/1000;
  if(i<b.down){
   int near=ease(i-b.first,b.down-b.first);
   x=cx+(1024-near)*frame.w/4300;y=cy+(near-1024)*frame.h/8900;
  }else{x=cx;y=cy;}
  if(i==b.down){
   int best=9999;
   for(int u=-32;u<=32;++u)for(int v=-32;v<=32;++v){
    int p=cx+u,q=cy+v;
    if(p<0||q<0||p>=frame.pitch||q>=frame.totalH()||u*u+v*v>=best)continue;
    if((bits[q*frame.pitch+p]>>24)<210||zone(stage,(p-frame.pad)*1000/frame.w,(q-frame.pad)*1000/frame.h,current)!=b.spot)continue;
    best=u*u+v*v;x=p;y=q;
   }
   TEST(best<9999);
  }
  mouse={displayAt.x+x,displayAt.y+y};
  if(i==b.down){
   TEST(PetProc(pet,0x84,0,localPoint(mouse.x,mouse.y))==1);
   PetProc(pet,0x201,1,localPoint(x,y));TEST(pressed&&downSpot==b.spot);
  }
  if(i>b.down&&i<=b.up){
   mouse=dragPoint;
   if(scene==5){
    int t=i-b.down;
    mouse.x-=peak(t,102)*frame.h/3900;mouse.y-=peak(t,88)*frame.h/8000;
    PetProc(pet,0x200,1,localPoint(x,y));
   }
  }
  if(i==b.up){
   if(scene==5)TEST(dragging);
   PetProc(pet,0x202,0,localPoint(mouse.x-displayAt.x,mouse.y-displayAt.y));
   TEST(!pressed);if(!scene)TEST(!bubbleUntil&&current==Idle);
  }
  if(i>b.up+16)mouse={8900,8900};
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==70)TEST(fx.press.sample(now).eyes==256);
  bool snap=false;for(int shot:stills)if(i==shot)snap=true;
  if(!video&&!snap)continue;
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);
  double scale=small(1.,small(898./frame.pitch,805./frame.totalH()));
  double l=(ww-frame.pitch*scale)*.5,top=560-frame.totalH()*scale*.5;
  if(scene==5){l+=(displayAt.x-origin.x)*scale;top+=(displayAt.y-origin.y)*scale;}
  H art=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
  cairo_save(cr);cairo_translate(cr,l,top);cairo_scale(cr,scale,scale);
  cairo_set_source_surface(cr,art,0,0);cairo_pattern_set_filter(cairo_get_source(cr),2);
  cairo_paint_with_alpha(cr,opacity/255.);cairo_restore(cr);cairo_surface_destroy(art);
  int tail=b.up+16-i;
  if(tail>0&&argc<3){
   double mx=l+(mouse.x-displayAt.x)*scale,my=top+(mouse.y-displayAt.y)*scale;
   double k=small(1.,small((i-b.first)/8.,tail/16.));
   double r=pressed?6.:10.;
   color(0x322558,.62*k);cairo_arc(cr,mx,my,r+2,0,2*PI);cairo_fill(cr);
   color(pressed?0xffdfc3:0xfffaff,.98*k);cairo_arc(cr,mx,my,r,0,2*PI);cairo_set_line_width(cr,2.2);cairo_stroke(cr);
  }
  txt(57,1065,42,b.title,whiteInk,1);txt(58,1127,28,b.line,0xe6e6ff);
  char number[28];std::snprintf(number,sizeof(number),"%02d    /    06",scene+1);txt(765,1060,23,number,dim);
  for(int j=0;j<6;j++)card(58+j*142,1164,131,4,2,j<=scene?ice:0x5b5886,.92);
  cairo_surface_flush(screen);
  if(snap){
   char path[80];std::snprintf(path,sizeof(path),"obj/tap-%d-%03d.png",px,i);
   TEST(!cairo_surface_write_to_png(screen,path));
  }
  if(video)std::fwrite(cairo_image_surface_get_data(screen),4,ww*hh,stdout);
 }
 cairo_destroy(cr);cairo_surface_destroy(screen);cairo_surface_destroy(bg);
 std::fprintf(stderr,"%d px: 870 frames. Empty %d, alpha %d, edge %d, outside %d.\n",px,empty,violation,borders,clipped);
 freeFrame();TEST(live.empty()&&!liveBytes);return empty||violation||borders||clipped;
}
