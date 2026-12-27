#include "capture.cpp"
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):386,suit=argc>2?std::atoi(argv[2]):0;
 bool film=argc>3;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();
 mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 Q zero=now;
 for(int i=0;i<150;i++){
  now=ticks=zero+i*1000/30;
  if(i==12)act(BOOK);
  if(i==85)act(TEMP_IDLE);
  draw();inspect(i);
  TEST(current==((i>=12&&i<85)?Read:Idle));
  if(i==85)TEST(pickup.studyStart==zero+400);
  if(i==20||i==96)TEST(pickup.canvas&&pickup.dir==(i==20?1:-1));
  if(i==64||i==145)TEST(!pickup.canvas&&!pickup.dir);
  if(film)std::fwrite(bits,4,frame.pitch*frame.totalH(),stdout);
 }
 // Reverse twice before reaching a stop. Both commands run at the
 // current time, so direction may change but the timeline must not jump.
 act(BOOK);now=ticks+=600;draw();TEST(pickup.phase==600);
 Q originalStart=pickup.studyStart;
 act(TEMP_IDLE);draw();TEST(pickup.dir==-1&&pickup.phase==600);
 TEST(pickup.studyStart==originalStart);
 now=ticks+=180;draw();TEST(pickup.phase==420);
 act(BOOK);draw();TEST(pickup.dir==1&&pickup.phase==420);
 TEST(pickup.studyStart==originalStart&&poseStart==originalStart);
 dragging=true;draw();TEST(!pickup.canvas&&!pickup.dir);dragging=false;
 act(TEMP_IDLE);draw();now=ticks+=350;draw();TEST(pickup.dir==-1);
 act(suit==0?NIGHT:SILVER);draw();TEST(!pickup.canvas&&!pickup.dir);
 act(TEMP_IDLE);draw();act(BOOK);draw();TEST(pickup.dir);
 showPet(false);TEST(!pickup.canvas&&!pickup.dir);showPet(true);
 act(TEMP_IDLE);draw();dir.pref.reduce=1;draw();
 TEST(!pickup.dir&&!pickup.canvas);act(BOOK);draw();TEST(!pickup.dir);
 dir.pref.reduce=0;cfg.eco=1;act(TEMP_IDLE);draw();TEST(!pickup.dir);
 cfg.eco=0;act(BOOK);draw();TEST(pickup.dir);act(DRINK);draw();TEST(!pickup.dir);
 act(TEMP_IDLE);draw();act(BOOK);draw();TEST(pickup.dir);
 act(VIEW_PEEK);draw();TEST(!pickup.dir&&!pickup.canvas);
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS pickup %d suit %d (%d checks)\n",h,suit,checks);
}
