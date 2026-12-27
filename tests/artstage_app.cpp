#include "capture.cpp"
static void advanceArt(int ms){ticks+=ms;PetProc(pet,0x113,1,0);}
static void pointer(Pt p){mouse={displayAt.x+p.x,displayAt.y+p.y};}
static void letterClick(){
 Pt p=artStage.letterCenter(frame);TEST(hitAt(p.x,p.y));pointer(p);
 L at=L((U(p.y)&65535)<<16|(U(p.x)&65535));
 PetProc(pet,0x201,1,at);TEST(pressed);
 PetProc(pet,0x202,0,at);TEST(!pressed);
}
int main(int argc,char**argv){
 int size=argc>1?std::atoi(argv[1]):386;
 initDemo(size);cfg.quiet=cfg.eco=0;act(VIEW_BODY);dismiss();
 act(ATELIER_MODE);TEST(artStage.active()&&artStage.frameIndex()==0);
 TEST(!bubbleUntil);
 Pt p=artStage.letterCenter(frame);TEST(hitAt(p.x,p.y));pointer(p);
 advanceArt(20);advanceArt(260);advanceArt(500);
 TEST(artStage.player.phase>0&&artStage.player.target==1850&&!bubbleUntil);
 letterClick();TEST(artStage.invites==1&&bubbleUntil>now&&artStage.player.target==9000);
 mouse={9000,9000};advanceArt(600);act(ATELIER_PAUSE);int phase=artStage.player.phase;
 advanceArt(450);TEST(artStage.player.phase==phase&&artStage.player.paused);
 act(ATELIER_PAUSE);advanceArt(300);TEST(artStage.player.phase>phase);
 act(ATELIER_REVERSE);phase=artStage.player.phase;advanceArt(100);
 TEST(artStage.player.phase<phase&&artStage.invites==1);
 act(ATELIER_RETURN);advanceArt(9000);TEST(!artStage.player.phase);
 act(ATELIER_REPLAY);FILE* out=nullptr;
 if(size==386)out=std::fopen("obj/atelier-app-386.bgra","wb");
 Q start=ticks;int w=frame.pitch,h=frame.totalH();
 for(int i=0;i<=216;i++){
  ticks=start+i*9000/216;PetProc(pet,0x113,1,0);inspect(i);
  TEST(artStage.active());
  if(out)TEST(std::fwrite(bits,4,w*h,out)==size_t(w*h));
 }
 if(out)std::fclose(out);
 TEST(artStage.player.phase==0&&artStage.frameIndex()==0&&artStage.invites==1);
 TEST(!empty&&!borders&&!violation&&!clipped);
 act(ATELIER_MODE);TEST(!artStage.active()&&!artStage.base);
 freeFrame();TEST(!liveBytes);
 std::printf("PASS Atelier actual command/hover/click/pause/reverse/replay/exit size=%d %dx%d %d checks peak=%llu\n",size,w,h,checks,peakBytes);
}
