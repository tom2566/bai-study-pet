#include "capture.cpp"
int main(){
 initDemo(800);
 for(int suit=0;suit<3;suit++)for(int pose=0;pose<6;pose++){
  int id=resourceBase(suit)+pose;
  U* image=raster(id,1055,1491);TEST(image);
  if(pose<=2){
   frame.setup(960);frame.w=1055;frame.h=1491;
   U* shut=raster(113,1055,1491);TEST(shut);
   for(int y=200;y<460;y++)for(int x=340;x<620;x++){
    U& v=image[y*1055+x];v=frame.closeAt(v,shut,x*256,y*256,256,Pose(pose),suit);
   }
   release(shut);
  }
  H surf=cairo_image_surface_create_for_data((B*)image,0,1055,1491,1055*4);
  char path[64];std::snprintf(path,64,"obj/look-%d-%d.png",suit,pose);
  TEST(!cairo_surface_write_to_png(surf,path));cairo_surface_destroy(surf);release(image);
 }
 freeFrame();TEST(live.empty()&&liveBytes==0);
}
