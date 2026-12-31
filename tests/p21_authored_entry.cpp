// Real PetProc/act, new art resources and unchanged original input.
#include "capture.cpp"
static void advance(Q t){now=ticks=t;PetProc(pet,0x113,1,0);inspect(checks);}
int main(int argc,char**argv){
 int size=argc>1?std::atoi(argv[1]):386;
 workRect={0,0,1920,1080};initDemo(size);cfg.eco=cfg.quiet=0;act(SILVER);act(VIEW_BODY);dismiss();
 // Center frame on a safe elevated window edge; separate from P20 legacy test.
 fakeExternal=&handles[99];fakeForeground=fakeExternal;window(fakeExternal).visible=1;
 const int y=(size>=700?900:520);
 fakeExternalRect={300,y,1550,y+190};Pt hip=Perch::hip(frame);
 cfg.x=850-hip.x;cfg.y=y-hip.y;clampPet();movePet();draw();perchMenuTarget=fakeExternal;act(PERCH_WINDOW);
 advance(ticks+350);TEST(perch.target==fakeExternal);nextBlink=~0ULL;mouse={9000,9000};
 Q zero=ticks;int changed=0,draws=0,air=0,authored=0;
 act(AUTHORED_REACH);TEST(fx.reaching(now)&&authoredReach.rig.ready);
 Q reachStart=now;int n=frame.pitch*frame.totalH();auto base=(U*)alloc(4ULL*n);
 for(int i=0;i<n;i++)base[i]=bits[i];
 for(int i=1;i<=126;i++){
  advance(reachStart+i*1000/30);TEST(stage==Seated);
  if(fx.reaching(now))for(int j=0;j<n;j++)if(bits[j]!=base[j]){changed++;break;}
 }
 TEST(changed>45&&!fx.reaching(now));release(base);
 act(AUTHORED_FLIGHT);TEST(dir.route.active&&dir.route.directed);
 Q start=now;bool offered=authoredFlight;
 for(int i=1;i<=183;i++){
  advance(start+i*1000/30);
  if(stage==Airborne){air++;if(authoredFlight){authored++;TEST(authoredK1.ready);TEST(frame.w==AppK1::fitW(nominalHeight));}}
  if(dir.route.running(now))draws++;
 }
 TEST(air>90&&draws>140&&!dir.route.active&&stage==Seated);
 if(size==386)TEST(offered&&authored>90);
 TEST(!empty&&!borders&&!violation&&!clipped);
 freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"P21 actual reach changed %d frames; authored=%d air=%d, route complete, %d checks\n",changed,authored,air,checks);
}
