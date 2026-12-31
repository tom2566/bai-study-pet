// Common original/current flight runner: real FLY menu dispatch, fixed
// local observation viewport, 30 Hz. No generated frames or fit-to-size.
#include "capture.cpp"
#include <vector>
#include <algorithm>
int main(int argc,char**argv){
 int h=argc>1?std::atoi(argv[1]):386;
 bool film=argc>2&&strcmp(argv[2],"film")==0;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;act(SILVER);act(VIEW_BODY);dismiss();
 mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 const Q zero=now;int side=frame.totalH()+8;Pt chair=displayAt;
 std::vector<U> local(side*side);int air=0,seat=0,mask=0;Q prev=0;bool spatial=false;
#ifdef BAI_P19_FLIGHT_RIG
 // Each cell is a bilinear inverse map with a positive Jacobian at its
 // four corners. Sample every 5 ms across the real action and compare
 // the resulting local area against the original cell, including both
 // negative tuck and positive reach control values.
 double minArea=1e9;
 for(int age=0;age<=lapTime;age+=5){
  FlightRig rig{};rig.start(h*88/100,age);
  double step=double(rig.width-1)*256/(FlightRig::N-1);
  auto coord=[&](int x,int y){auto d=rig.grid[y][x];return std::pair<double,double>(x*step+d.x,y*step+d.y);};
  auto det=[](auto a,auto b,auto c){return (b.first-a.first)*(c.second-a.second)-(b.second-a.second)*(c.first-a.first);};
  for(int y=0;y<FlightRig::N-1;y++)for(int x=0;x<FlightRig::N-1;x++){
   auto a=coord(x,y),b=coord(x+1,y),c=coord(x+1,y+1),d=coord(x,y+1);
   double ratio=std::min(std::min(det(a,b,d),det(b,c,a)),std::min(det(c,d,b),det(d,a,c)))/(step*step);
   if(ratio<minArea)minArea=ratio;
   TEST(ratio>0.075);
  }
 }
 std::fprintf(stderr,"Flight rig %d px min sampled Jacobian %.4f\n",h,minArea);
#endif
 for(int i=0;i<215;i++){
  now=ticks=zero+i*1000/30;
  if(i==15){act(FLY);TEST(dir.route.active);
#ifdef BAI_P20_FLIGHT_SPACE
   spatial=dir.route.directed;
#endif
  }
  PetProc(pet,0x113,1,0);inspect(i);
  if(stage==Airborne){
   air++;TEST(dir.route.active&&flightImages);
   Q age=now-dir.route.begin;TEST(age<lapTime);
   mask|=1<<(int(age)*4/lapTime);
  }else{
   seat++;
   if(i>=187)TEST(!dir.route.active&&stage==Seated);
  }
  if(film){
   TEST(frame.pitch<=side&&frame.totalH()<=side);
   std::fill(local.begin(),local.end(),0);
   int x=(side-frame.pitch)/2,y=(side-frame.totalH())/2;
   for(int j=0;j<frame.totalH();j++)std::copy_n(bits+j*frame.pitch,frame.pitch,local.data()+(j+y)*side+x);
   // Output only foreground pixels, actual native dimensions and timestamps.
   std::fwrite(local.data(),4,local.size(),stdout);
  }
 }
 TEST(air>=(spatial?117:168)&&seat>=35&&mask==15);
 TEST(displayAt.x==chair.x&&displayAt.y==chair.y);
 TEST(!empty&&!borders&&!violation&&!clipped);
 act(FLY);TEST(dir.route.active);now=ticks+=950;PetProc(pet,0x113,1,0);act(FLY);
 TEST(!dir.route.active&&stage==Seated&&!flightImages);
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"Flight real entry %d px: %d airborne renders, %d seated, view %dx%d, complete/cancel passed (%d assertions)\n",h,air,seat,side,side,checks);
}
