#pragma once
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
void glow(int x,int y,int r){
 H p=cairo_pattern_create_radial(x,y,0,x,y,r);
 cairo_pattern_add_color_stop_rgba(p,0,.42,.35,.69,.38);
 cairo_pattern_add_color_stop_rgba(p,1,.23,.16,.48,0);
 cairo_set_source(cr,p);cairo_paint(cr);cairo_pattern_destroy(p);
}
void paint(int x,int y,double k=1){
 cairo_save(cr);cairo_translate(cr,x,y);cairo_scale(cr,k,k);
 H pic=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
 cairo_set_source_surface(cr,pic,0,0);cairo_pattern_set_filter(cairo_get_source(cr),2);
 cairo_paint(cr);cairo_restore(cr);cairo_surface_destroy(pic);
}
}
