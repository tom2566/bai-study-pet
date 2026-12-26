#include "capture.cpp"
static L packedPoint(int x,int y){return L((U(y)&65535u)<<16|(U(x)&65535u));}
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):770;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();now=ticks+=560;draw();nextBlink=~0ULL;
 int x=frame.pad+frame.w*262/1000,y=frame.pad+frame.h*458/1000;
 mouse={displayAt.x+x,displayAt.y+y};
 TEST(PetProc(pet,0x84,0,packedPoint(mouse.x,mouse.y))==1);
 now=ticks+=43;draw();TEST(fx.handAt);
 int xp=cfg.xp,clicks=clickCounts[Body];
 PetProc(pet,0x201,1,packedPoint(x,y));now=ticks+=72;
 PetProc(pet,0x202,0,packedPoint(x,y));TEST(fx.snowAt==now&&animMs==(frame.h>=700?30:15));
 Q start=now;
 for(int i=0;i<=144;i++){
  now=ticks=start+i*1000/60;
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==44)TEST(snowCells&&current==Idle);
  if(i%6==0||argc>2){
   H art=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),frame.pitch*4);
   char file[80];std::snprintf(file,sizeof(file),"obj/snow-%d-%03d.png",h,i);
   TEST(!cairo_surface_write_to_png(art,file));cairo_surface_destroy(art);
  }
 }
 TEST(!fx.snowAt&&xp==cfg.xp&&clicks==clickCounts[Body]&&!bubbleUntil);
 act(PLAY_REEL);TEST(fx.snowAt);act(VIEW_PEEK);TEST(!fx.snowAt&&!snowCells);
 act(VIEW_BODY);dismiss();now=ticks+=400;draw();
 int wx=frame.pad+frame.w*161/1000,wy=frame.pad+frame.h*345/1000;
 mouse={displayAt.x+wx,displayAt.y+wy};
 TEST(PetProc(pet,0x84,0,packedPoint(mouse.x,mouse.y))==1);
 PetProc(pet,0x201,1,packedPoint(wx,wy));now=ticks+=60;
 PetProc(pet,0x202,0,packedPoint(wx,wy));
 TEST(downSpot==Wing&&current==Idle&&fx.winkStart>now);
 now=ticks+=266;draw();TEST(fx.wink(now)>0);inspect(145);
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
}
