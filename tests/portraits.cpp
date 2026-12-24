#include "capture.cpp"
int main(){
 initDemo(800);
 for(int suit=0;suit<3;suit++)for(int pose=4;pose<6;pose++){
  int id=resourceBase(suit)+pose;
  U* image=raster(id,1055,1491);TEST(image);
  H surf=cairo_image_surface_create_for_data((B*)image,0,1055,1491,1055*4);
  char path[64];std::snprintf(path,64,"obj/look-%d-%d.png",suit,pose);
  TEST(!cairo_surface_write_to_png(surf,path));cairo_surface_destroy(surf);release(image);
 }
 freeFrame();TEST(live.empty()&&liveBytes==0);
}
