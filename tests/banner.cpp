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

int main(){
 initDemo(680);cfg.outfit=Star;dir.pref.view=CloseUp;now=ticks+=414;
 TEST(paintPet());now=ticks+=860;TEST(paintPet());
 H canvas=cairo_image_surface_create(0,1500,685);cr=cairo_create(canvas);
 H bg=cairo_pattern_create_linear(0,0,1480,530);
 cairo_pattern_add_color_stop_rgba(bg,0,.053,.061,.135,1);
 cairo_pattern_add_color_stop_rgba(bg,.51,.147,.142,.287,1);
 cairo_pattern_add_color_stop_rgba(bg,1,.105,.095,.206,1);gradient(bg);
 H pt=cairo_pattern_create_radial(1050,386,78,1073,401,591);
 cairo_pattern_add_color_stop_rgba(pt,0,.83,.76,1,.88);
 cairo_pattern_add_color_stop_rgba(pt,.72,.61,.49,.84,.33);
 cairo_pattern_add_color_stop_rgba(pt,1,.29,.20,.55,0);gradient(pt);
 for(int r:{373,402,412}){
  color(0xfff5ff,.2);cairo_arc(cr,1086,413,r,0,PI*2);cairo_set_line_width(cr,1.6);cairo_stroke(cr);
 }
 for(int i=0;i<211;i++){
  double x=(811*i+417)%1476+12,y=(43*i*i+170*i+77)%663+11;
  if(x<654&&y>45&&y<630)continue;
  if(i%13==0)star(x,y,4+i%9,.79);else{color(0xe1ddff,.24+i%6*.072);cairo_arc(cr,x,y,1.1+i%4*.36,0,2*PI);cairo_fill(cr);}
 }
 for(int i=0;i<5;i++){
  int x=695+i*126,y=22+i*98;
  cairo_move_to(cr,x-88,y+123);cairo_line_to(cr,x+298,y-52);
  color(0xd2cbff,.14);cairo_set_line_width(cr,1.1);cairo_stroke(cr);
  star(x,y+83,11,.8);
 }
 H petSurface=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
 cairo_set_source_surface(cr,petSurface,1086-frame.pitch/2,24-frame.pad);cairo_paint(cr);
 cairo_surface_destroy(petSurface);
 star(110,100,15,1);
 txt(151,110,25,"B A I    /    D E S K T O P    P E T",0xd3cef0,1);
 color(0xffffff);cairo_select_font_face(cr,"Noto Serif CJK SC",0,1);cairo_set_font_size(cr,150);
 cairo_move_to(cr,84,308);cairo_show_text(cr,"小白");
 card(418,229,199,62,31,0xd5cdff,.13);
 txt(442,270,24,"4.0  Preview 6",0xe4dfff,1);
 txt(97,406,55,"白龙娘桌面伙伴",0xf5f0ff,1);
 txt(99,478,31,"摸摸头，看看她藏起的小虎牙。",0xd8d5f1);
 color(0xe1d7ff,.34);cairo_move_to(cr,98,535);cairo_line_to(cr,582,535);
 cairo_set_line_width(cr,1);cairo_stroke(cr);
 txt(98,598,26,"Windows 11   /   x64     ·     支持离线陪伴",0xb6c6ea);
 TEST(!cairo_surface_write_to_png(canvas,"docs/bai.png"));
 cairo_destroy(cr);cairo_surface_destroy(canvas);freeFrame();
}
