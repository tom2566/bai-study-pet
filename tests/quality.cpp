// Render fixed-size, fixed-clock portraits through the production message handler.
#include "capture.cpp"
int main(){
 initDemo(386);
 for(int height:{160,260,386,580,832}){
  zoom(height);
  for(int mode=0;mode<2;++mode){
   act(mode?VIEW_PEEK:VIEW_BODY);
   for(int suit=0;suit<3;++suit){
    act(suit==0?SILVER:suit==1?KNIT:NIGHT);dismiss();fx.reset();nextBlink=~0ULL;
    poseStart=700000;now=ticks=800000;draw();now=ticks=800450;draw();inspect(height);
    H img=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),frame.pitch*4);
    char path[100];std::snprintf(path,sizeof(path),"obj/qa-%d-%d-%d.png",height,mode,suit);
    TEST(!cairo_surface_write_to_png(img,path));cairo_surface_destroy(img);
   }
  }
 }
 freeFrame();TEST(!liveBytes&&!empty&&!violation&&!borders);
}
