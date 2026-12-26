// Exposure strips at fixed time. Compile with the same flags as preview.cpp.
#include "capture.cpp"
int main(){
 initDemo(386);
 for(int mode=0;mode<4;mode++){
  bool close=mode==0;
  frame.fit(close?WindowSeat:Seated,close?850:960,1600);
  int id=close?120:99+mode+1;
  U* skin=raster(id,frame.w,frame.h);
  U* lids=raster(close?121:113,frame.w,frame.h);
  U* out=(U*)alloc(frame.pitch*frame.totalH()*4);
  TEST(skin&&lids&&out);
  int step=0;
  for(int q:{0,64,128,192,256}){
   ResponseMotion idle{};
   if(close)paintClose(frame,out,{skin,lids,nullptr,nullptr},Idle,4000,800,q,0,idle,false);
   else frame.draw(out,skin,lids,Pose(mode-1),4000,q,800,0,&idle);
   int w=close?296:161,h=close?164:93;
   int x=frame.pad+(close?250:225),y=frame.pad+(close?365:156);
   H img=cairo_image_surface_create_for_data((B*)(out+x+y*frame.pitch),0,w,h,frame.pitch*4);
   char path[70];std::snprintf(path,sizeof(path),"obj/lash%d-%d.png",mode,step++);
   TEST(!cairo_surface_write_to_png(img,path));cairo_surface_destroy(img);
  }
  release(skin);release(lids);release(out);
 }
 freeFrame();TEST(live.empty());
}
