#include "capture.cpp"
static L packedPoint(int x,int y){return L((U(y)&65535u)<<16|(U(x)&65535u));}
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):770;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 int suit=argc>2?std::atoi(argv[2]):0;act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();now=ticks+=560;draw();nextBlink=~0ULL;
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
  if(i==44)TEST(sleeveId==131+suit&&snowCells&&current==Idle);
  if(i%6==0||argc>3){
   H art=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),frame.pitch*4);
   char file[80];std::snprintf(file,sizeof(file),"obj/snow-%d-%d-%03d.png",suit,h,i);
   TEST(!cairo_surface_write_to_png(art,file));cairo_surface_destroy(art);
  }
 }
 TEST(!fx.snowAt&&xp==cfg.xp&&clicks==clickCounts[Body]&&!bubbleUntil);
 // Keep the arm up past an entire tap. Time in the air must not count
 // against recovery, and releasing the button cannot queue a second gift.
 PetProc(pet,0x201,1,packedPoint(x,y));
 Q down=now;
 for(int dt:{86,135,460,1175,2350,4290,4520}){
  now=ticks=down+dt;PetProc(pet,0x113,1,0);inspect(200+dt);
  TEST(fx.offering==(dt>=135));
  if(dt>=1175)TEST(fx.progress(now)==fx.apex&&fx.skyAt==down+135&&fx.snowing(now));
 }
 PetProc(pet,0x202,0,packedPoint(x,y));
 TEST(!fx.offering&&fx.progress(now)==fx.apex&&fx.skyAt==down+135);
 now=ticks+=625;draw();TEST(fx.progress(now)==fx.apex+625);inspect(190);
 now=ticks+=670;draw();TEST(!fx.snowAt&&!fx.skyAt&&xp==cfg.xp&&clicks==clickCounts[Body]);
 // Capture loss, movement after a hold and a same-size wardrobe change.
 for(int i=0;i<3;i++){
  mouse={displayAt.x+x,displayAt.y+y};
  PetProc(pet,0x201,1,packedPoint(x,y));now=ticks+=1490;draw();
  TEST(fx.offering&&fx.snowing(now));
  if(i==0)PetProc(pet,0x215,0,0);
  if(i==1){
   mouse.x-=13;PetProc(pet,0x200,1,packedPoint(x-13,y));TEST(dragging);
   PetProc(pet,0x202,0,packedPoint(x-13,y));
  }
  if(i==2){
   PetProc(pet,0x202,0,packedPoint(x,y));act(suit==2?KNIT:NIGHT);dismiss();draw();
  }
  TEST(!fx.snowAt&&!fx.offering&&!pressed);
 }
 now=ticks+=610;draw();
 PetProc(pet,0x201,1,packedPoint(x,y));now=ticks+=46;
 PetProc(pet,0x202,0,packedPoint(x,y));
 TEST(snowCells&&fx.snowAt&&sleeveId==131+cfg.outfit&&cfg.outfit!=suit);
 now=ticks+=2340;draw();
 act(PLAY_REEL);TEST(fx.snowAt);act(VIEW_PEEK);TEST(!fx.snowAt&&!snowCells);
 act(VIEW_BODY);dismiss();now=ticks+=400;draw();
 int wx=frame.pad+frame.w*161/1000,wy=frame.pad+frame.h*345/1000;
 mouse={displayAt.x+wx,displayAt.y+wy};
 TEST(PetProc(pet,0x84,0,packedPoint(mouse.x,mouse.y))==1);
 PetProc(pet,0x201,1,packedPoint(wx,wy));now=ticks+=60;
 PetProc(pet,0x202,0,packedPoint(wx,wy));
 // P16 replaces the first wing tap's brief wink with a complete stretch.
 // Assert the intentional new trajectory, then ensure the original brief
 // wink still works when a second tap is within the stretch cooldown.
 TEST(downSpot==Wing&&current==Idle&&fx.stretching(now));
 Q stretchStart=now;
 now=ticks=stretchStart+266;draw();TEST(fx.stretch(now).wing[0].fold>fx.stretch(now).wing[1].fold);inspect(145);
 now=ticks=stretchStart+1366;draw();TEST(fx.stretch(now).lids>0&&fx.stretch(now).reach>900);inspect(146);
 now=ticks=stretchStart+3440;draw();TEST(!fx.stretching(now)&&current==Idle);inspect(147);
 mouse={displayAt.x+wx,displayAt.y+wy};
 PetProc(pet,0x201,1,packedPoint(wx,wy));now=ticks+=60;
 PetProc(pet,0x202,0,packedPoint(wx,wy));
 TEST(downSpot==Wing&&current==Idle&&!fx.stretching(now)&&fx.winkStart>now);
 now=ticks+=266;draw();TEST(fx.wink(now)>0);inspect(148);
 // Release phase used to push the top curl across the transparent
 // border when the neck lift coincided with an inhale. Vary the clock
 // independently of the arm progress, including the demo start time.
 act(TEMP_IDLE);dismiss();mouse={9000,9000};
 for(int n=0;n<12;n++){
  now=ticks+=2601;fx.reset();fx.offer(now,cfg.outfit,false);
  for(int ms:{1510,1560,1600,1611,1650,1700}){
   now=ticks=fx.snowAt+ms;draw();TEST(fx.snowAt&&snowCells);inspect(ms);
  }
 }
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
}
