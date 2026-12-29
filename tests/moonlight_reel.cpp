// Silent, normal-speed showcase. Character and motion come from the app's
// layered-window surface. Only the backdrop and captions are presentation.
#include "capture.cpp"
namespace reel {
H cr;
void ink(U c,double a=1){cairo_set_source_rgba(cr,((c>>16)&255)/255.,((c>>8)&255)/255.,(c&255)/255.,a);}
void text(int x,int y,double size,const char* label,U col=0xfbf8ff,int bold=0){
 ink(col);cairo_select_font_face(cr,"Noto Sans CJK SC",0,bold);cairo_set_font_size(cr,size);
 cairo_move_to(cr,x,y);cairo_show_text(cr,label);
}
void line(int x,int y,int x1,int y1,U rgb,double alpha,double width=1){
 ink(rgb,alpha);cairo_set_line_width(cr,width);cairo_move_to(cr,x,y);cairo_line_to(cr,x1,y1);cairo_stroke(cr);
}
void star(float x,float y,float r,double a){
 ink(0xfff6d9,a);
 for(int i=0;i<8;i++){
  float u=x+std::cos(i*.78539816)*r*(i%2?.22:1),v=y+std::sin(i*.78539816)*r*(i%2?.22:1)*1.3;
  if(!i)cairo_move_to(cr,u,v);else cairo_line_to(cr,u,v);
 }cairo_close_path(cr);cairo_fill(cr);
}
void glow(int x,int y,int r){
 H p=cairo_pattern_create_radial(x,y,0,x,y,r);
 cairo_pattern_add_color_stop_rgba(p,0,.42,.35,.69,.38);
 cairo_pattern_add_color_stop_rgba(p,1,.23,.16,.48,0);
 cairo_set_source(cr,p);cairo_paint(cr);cairo_pattern_destroy(p);
}
void background(int w,int h,bool compare){
 H p=cairo_pattern_create_linear(0,0,w,h);
 cairo_pattern_add_color_stop_rgba(p,0,.065,.066,.146,1);
 cairo_pattern_add_color_stop_rgba(p,1,.086,.10,.202,1);
 cairo_set_source(cr,p);cairo_paint(cr);cairo_pattern_destroy(p);
 if(compare){glow(445,h/2,605);glow(w-515,h/2,710);}
 else glow(w/2,h/2,975);
 for(int i=1;i<=271;i++){
  int x=std::abs(2347*i+93*i*i)%w,y=139+std::abs(i*607+i*i*113)%(h-266);
  ink(0xddd3ff,.16+double(i%7)/27);cairo_arc(cr,x,y,i%5*.27+.46,0,6.29);cairo_fill(cr);
  if(!(i%24))star(x,y,4+i%7,.69);
 }
}
void paint(int x,int y,double k=1){
 cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,k,k);
 H pic=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
 cairo_set_source_surface(cr,pic,0,0);cairo_pattern_set_filter(cairo_get_source(cr),2);
 cairo_paint(cr);cairo_restore(cr);cairo_surface_destroy(pic);
}
void tap(Pt p){
 mouse={displayAt.x+p.x,displayAt.y+p.y};
 L loc=L(U(p.y)<<16|U(p.x));
 TEST(hitAt(p.x,p.y));
 PetProc(pet,0x201,1,loc);PetProc(pet,0x202,0,loc);mouse={9000,9000};
}
void compare(){
 initDemo(960);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();draw();
 H sheet=cairo_image_surface_create(0,1920,1260);cr=cairo_create(sheet);
 background(1920,1260,true);
 text(71,83,37,"小白   /   白龙娘桌面伙伴",0xf8f5ff,1);
 text(1516,80,23,"BAI    ·    STUDY PET     /     4.0",0xc4c4eb);
 line(70,122,1850,122,0xc5c5ff,.27);
 line(869,186,869,1074,0xc5c5ff,.23);
 paint(96,127,.92);
 act(MOONLIGHT);for(int i=0;i<48;i++){ticks+=33;PetProc(pet,0x113,1,0);}paint(823,136);
 text(293,1177,33,"P21    /    经典坐姿",0xdad8f7,1);
 text(1245,1177,33,"P23    /    掌心星航",0xffeac6,1);
 TEST(cairo_surface_write_to_png(sheet,"docs/Bai-P23.png")==0);
 cairo_destroy(cr);cairo_surface_destroy(sheet);freeFrame();
}
void film(){
 constexpr int w=1440,h=1080;
 workRect={0,0,w,904};initDemo(710);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();
 cfg.x=867;cfg.y=138;clampPet();movePet();draw();
 H bg=cairo_image_surface_create(0,w,h);cr=cairo_create(bg);background(w,h,false);
 text(50,70,36,"掌心星航",0xfbf8ff,1);text(256,68,23,"小白    /    白龙娘桌面伙伴",0xcfcaee);
 text(1110,67,22,"P23    ·    MOONLIGHT",0xffe4b2);
 line(50,101,1390,101,0xbdb7f6,.28);line(50,1009,1390,1009,0xbdb7f6,.28);
 cairo_destroy(cr);
 H film=cairo_image_surface_create(0,w,h);cr=cairo_create(film);
 Q t=ticks;act(MOONLIGHT);
 Pt touch{};int click=-200;
 for(int i=0;i<390;i++){
  ticks=t+i*1000/30;PetProc(pet,0x113,1,0);
  if(i==173||i==219){
   Pt local=i==173?moonlight.head:moonlight.palm;
   touch={displayAt.x+local.x,displayAt.y+local.y+102};
   click=i;tap(local);
  }
  inspect(i);TEST(moonlight.on);
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);paint(displayAt.x,displayAt.y+102);
  if(i-click<21){
   double k=(i-click)/21.;
   ink(0xffedc9,.96*(1-k));cairo_set_line_width(cr,3);
   cairo_arc(cr,touch.x,touch.y,8+k*59,0,6.29);cairo_stroke(cr);
  }
  const char* cue=i<42?"01     托起星光":i<110?"02     展翼腾空":i<170?"03     收翼，回到原位":i<219?"04     轻触额头":i<268?"05     轻点掌心，再飞一次":i<341?"06     追逐星光":"07     落座";
  text(50,1057,25,cue,0xeeeaff,1);
  text(1056,1056,20,"程序渲染     /     1×     /     30 FPS",0xbab7d9);
  line(50,1009,50+1340*i/389,1009,0xffdfaa,1,3);
  cairo_surface_flush(film);
  TEST(std::fwrite(cairo_image_surface_get_data(film),4,w*h,stdout)==w*h);
 }
 TEST(!empty&&!violation&&!borders&&!clipped);
 cairo_destroy(cr);cairo_surface_destroy(film);cairo_surface_destroy(bg);freeFrame();
}
}
int main(int argc,char**){if(argc>1)reel::compare();else reel::film();}
