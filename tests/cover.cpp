#define BAI_SHORT
#include "preview.cpp"
void snowfield(){
 H sky=cairo_pattern_create_linear(0,0,1050,570);
 cairo_pattern_add_color_stop_rgba(sky,0,.052,.063,.147,1);
 cairo_pattern_add_color_stop_rgba(sky,.46,.14,.144,.307,1);
 cairo_pattern_add_color_stop_rgba(sky,1,.32,.30,.51,1);gradient(sky);
 H light=cairo_pattern_create_radial(764,242,42,774,246,490);
 cairo_pattern_add_color_stop_rgba(light,0,.66,.68,.99,.87);
 cairo_pattern_add_color_stop_rgba(light,.68,.41,.45,.92,.24);
 cairo_pattern_add_color_stop_rgba(light,1,.23,.25,.74,0);gradient(light);
 for(int j=1;j<240;j++){
  int x=(j*853+15)%1120,y=(j*j*67+j*43)%524;
  if(x>55&&x<473&&y>40&&y<460)continue;
  if(j%11) {color(0xe4f3ff,.2+j%7*.063);cairo_arc(cr,x,y,.6+.32*(j%4),0,PI*2);cairo_fill(cr);}
  else star(x,y,3+j%7,.8);
 }
 for(int r:{303,327,333}){
  color(0xedeaff,r==327?.44:.22);cairo_arc(cr,804,348,r,0,2*PI);cairo_set_line_width(cr,1);cairo_stroke(cr);
 }
 for(int i=0;i<140;i++){
  double a=i*PI/70;
  double b=i%5?322:315;
  rule(804+b*std::cos(a),348+b*std::sin(a),804+327*std::cos(a),348+327*std::sin(a),0xeeeaff,.34);
 }
 star(78,73,12,1);
 txt(107,80,20,"B A I    S T U D Y    P E T",0xd8e4ff,1);
 color(0xfffbff);cairo_select_font_face(cr,"Noto Serif CJK SC",0,1);cairo_set_font_size(cr,131);
 cairo_move_to(cr,59,239);cairo_show_text(cr,"小白");
 txt(328,234,23,"4.0   P9",0xcedaff,1);
 txt(74,317,38,"掌心初雪",whiteInk,1);
 txt(75,366,24,"轻点手背，接住一片雪花。",0xd9dcfa);
 rule(76,414,401,414,ice,.35);star(406,414,6,.9);
 txt(76,464,19,"Windows 11   /   x64      ·      免安装",0xc8cbea);
}
int main(){
 initDemo(960);cfg.quiet=0;dir.pref.view=Classic;cfg.outfit=Moon;dismiss();now=ticks+=620;draw();nextBlink=~0ULL;
 H bg=cairo_image_surface_create(0,1120,524),screen=cairo_image_surface_create(0,1120,524);
 cr=cairo_create(bg);snowfield();cairo_destroy(cr);cr=cairo_create(screen);
 act(PLAY_REEL);Q zero=now;
 for(int i=0;i<56;i++){
  now=ticks=zero+i*1000/24;PetProc(pet,0x113,1,0);
  cairo_set_source_surface(cr,bg,0,0);cairo_paint(cr);
  H art=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),frame.pitch*4);
  cairo_set_source_surface(cr,art,803-frame.pitch/2,12-frame.pad);cairo_paint(cr);cairo_surface_destroy(art);
  if(i==21)TEST(!cairo_surface_write_to_png(screen,"obj/header.png"));
  cairo_surface_flush(screen);std::fwrite(cairo_image_surface_get_data(screen),4,1120*524,stdout);
 }
 cairo_destroy(cr);cairo_surface_destroy(screen);cairo_surface_destroy(bg);freeFrame();
}
