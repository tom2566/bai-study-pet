// Small, repeatable motion studies for the project page. No screen capture.
#include "capture.cpp"
int main(int argc,char**){
 bool wings=argc>1;
 initDemo(420);
 TEST(makeFrame(wings?Airborne:WindowSeat));
 H square=cairo_image_surface_create(0,320,320);
 H painter=cairo_create(square);
 H art=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),frame.pitch*4);
 H sky=cairo_pattern_create_radial(155,173,22,170,154,238);
 cairo_pattern_add_color_stop_rgba(sky,0,.32,.29,.51,1);
 cairo_pattern_add_color_stop_rgba(sky,1,.068,.076,.15,1);
 for(int i=0;i<(wings?34:40);i++){
  int ms=i*50;
  if(wings){
   Route r{};r.launch(1,{0,0,1600,900});
   int t=i*1704/34;
   FlightPose p=r.at(1+t,{1000,500},frame.pitch,frame.pitch);
   p.bank=cycle(t+103,568)*17/1024;p.scale=1024;
   const U* layers=flightImage();TEST(layers);
   paintFlight(frame,bits,layers,p,t);
  }else{
   ResponseMotion face{};
   face.winkStart=5610;
   face.lookX=cycle(ms,2000)*3/4;face.neckX=cycle(ms+1860,2000)/2;
   paintClose(frame,bits,{pixelsFor(129),pixelsFor(121),nullptr,nullptr},Idle,5000+ms,ms,eyeClose(ms-1440,false),0,face,false);
  }
  inspect(i);cairo_surface_mark_dirty(art);
  cairo_set_source(painter,sky);cairo_paint(painter);
  double scale=wings?.808:1.12;
  cairo_save(painter);
  cairo_translate(painter,160-(frame.pitch/2.-(wings?0:12))*scale,160-(frame.totalH()/2.+(wings?0:6+cycle(i,40)/512.))*scale);
  cairo_scale(painter,scale,scale);
  cairo_set_source_surface(painter,art,0,0);cairo_pattern_set_filter(cairo_get_source(painter),2);
  cairo_paint(painter);cairo_restore(painter);cairo_surface_flush(square);
  std::fwrite(cairo_image_surface_get_data(square),4,320*320,stdout);
 }
 cairo_pattern_destroy(sky);cairo_surface_destroy(art);cairo_destroy(painter);cairo_surface_destroy(square);
 freeFrame();TEST(live.empty()&&!violation&&!borders&&!empty);
}
