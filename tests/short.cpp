// Fixed-clock vertical trailer. Only title cards, backdrop and cursor
// are added here. All animation and hit tests use the shipping window proc.
#define BAI_SHORT
#include "preview.cpp"
static L at(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
struct Cue {int start,down,up,x,y; Spot part; const char* title;const char* line;};
constexpr Cue story[]={
 {0,14,145,266,459,Body,"这颗星星，送给你。","星轨夜航  /  按住手背，让它停一会儿"},
 {232,256,261,266,459,Body,"袖子里藏着一只蝴蝶。","霜雪居家  /  轻点手背"},
 {408,431,436,266,459,Body,"接住，别让它化了。","月白机能  /  轻点手背"},
 {582,609,616,573,163,Horn,"角可不能乱摸。","探头近景  /  碰一下龙角"},
 {694,717,724,390,406,Head,"好啦，和好。","再摸摸头，看看小虎牙。"}
};
int main(){
 initDemo(770);cfg.quiet=cfg.eco=0;dir.pref.view=Classic;cfg.outfit=Star;
 now=ticks+=430;dismiss();draw();nextBlink=now+4420;
 H bg=cairo_image_surface_create(0,ww,hh),out=cairo_image_surface_create(0,ww,hh);
 cr=cairo_create(bg);cover();cairo_destroy(cr);cr=cairo_create(out);
 int scene=0;Q start=now;
 for(int i=0;i<840;i++){
  now=ticks=start+i*1000/60;
  if(scene+1<count(story)&&i==story[scene+1].start)scene++;
  auto& b=story[scene];
  if(i==232){act(KNIT);dismiss();draw();}
  if(i==408){act(SILVER);dismiss();draw();}
  if(i==582){act(NIGHT);act(VIEW_PEEK);dismiss();draw();}
  int x=frame.pad+frame.w*b.x/1000,y=frame.pad+frame.h*b.y/1000;
  int to=ease(i-b.start,b.down-b.start);
  int off=ease(i-b.up,19);
  x+=(1024-to+off)*frame.w/5400;y-=(1024-to+off)*frame.h/9200;
  mouse=i<b.up+20?Pt{displayAt.x+x,displayAt.y+y}:Pt{9000,9000};
  if(i==b.down){
   TEST(PetProc(pet,0x84,0,at(mouse.x,mouse.y))==1);
   PetProc(pet,0x201,1,at(x,y));TEST(pressed&&downSpot==b.part);
  }
  if(i==b.up)PetProc(pet,0x202,0,at(x,y));
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==129)TEST(fx.offering&&fx.progress(now)==fx.apex&&sleeveId==133);
  if(i==160)TEST(!fx.offering&&fx.snowing(now));
  if(i==312)TEST(fx.snowing(now)&&sleeveId==132);
  if(i==487)TEST(fx.snowing(now)&&sleeveId==131);
  if(i==654)TEST(current==Angry);
  if(i==759)TEST(current==Happy);
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);
  H layer=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
  int l=(ww-frame.pitch)/2,top=560-frame.totalH()/2;
  cairo_set_source_surface(cr,layer,l,top);cairo_paint_with_alpha(cr,opacity/255.);
  cairo_surface_destroy(layer);
  double a=small(ease(i-b.start,10),1024-off)/1024.;
  if(a>0){
   int r=pressed?8:12;
   color(0x322555,.53*a);cairo_arc(cr,x+l,y+top,r+2,0,2*PI);cairo_fill(cr);
   color(pressed?0xffffbb:0xffffff,a);cairo_arc(cr,x+l,y+top,r,0,2*PI);cairo_set_line_width(cr,3);cairo_stroke(cr);
  }
  txt(56,1069,43,b.title,whiteInk,1);
  txt(57,1134,27,scene==0&&i>=b.up?"松开，让它飞回夜空。":b.line,0xe2ddff);
  txt(622,1129,19,"tom2566 / bai-study-pet",ice,1);
  rule(57,1165,904,1165,ice,.24);rule(57,1165,57+i*847/839,1165,whiteInk,1);
  cairo_surface_flush(out);std::fwrite(cairo_image_surface_get_data(out),4,ww*hh,stdout);
 }
 cairo_destroy(cr);cairo_surface_destroy(bg);cairo_surface_destroy(out);
 freeFrame();TEST(!liveBytes&&!empty&&!violation&&!clipped&&!borders);
}
