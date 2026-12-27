// P18 open-palm arm mesh, including all recoil ages and actual isolated
// anatomical coverage. The existing life.cpp continues to test P17 V-sign.
#include "capture.cpp"
#include <vector>
static L signedArea(Pt a,Pt b,Pt c){return L(b.x-a.x)*(c.y-a.y)-L(b.y-a.y)*(c.x-a.x);}
static void checkPlate(){
 TEST(waveArt&&fx.greetRadius>0);
 LifeMesh arm{};arm.start(waveArt,fx.meshBeat(now));
 TEST(arm.beat.wave&&arm.joint.reveal>=1000);
 Posture body{};body.set(now,fx,nullptr,nullptr);
 Posture::Arm rig{};rig.bind(body,arm);
 std::vector<U> isolated(frame.pitch*frame.totalH(),0);
 arm.paint(isolated.data(),frame,rig);
 for(auto px:isolated){
  U a=px>>24;TEST((px&255)<=a&&((px>>8)&255)<=a&&((px>>16)&255)<=a);
 }
 // These points are inside the approved source hand, not behind the
 // existing body. Alpha is checked on the transparent isolated mesh
 // render so underlying jacket/hair pixels cannot make the test pass.
 const Pt anatomical[]={{375,427},{368,370},{387,358},{406,352},{415,364},{424,408}};
 for(auto p:anatomical){
  int sourceAlpha=waveArt[(p.y-LifeArt::top)*LifeArt::w+p.x-LifeArt::left]>>24;
  Pt out=rig.screen(arm.deform(p.x*256,p.y*256));
  int x=frame.pad+(out.x*frame.w+1055*128)/(1055*256);
  int y=frame.pad+(out.y*frame.h+1491*128)/(1491*256);
  U best=0;int r=big(1,frame.h/386);
  for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++){
   int xx=x+dx,yy=y+dy;
   if(xx>=0&&yy>=0&&xx<frame.pitch&&yy<frame.totalH())
    best=big(best,isolated[yy*frame.pitch+xx]>>24);
  }
  std::fprintf(stderr,"Anatomy (%d,%d) source %d, transformed (%d,%d), isolated local alpha %u\n",p.x,p.y,sourceAlpha,x,y,best);
  TEST(sourceAlpha>=100&&best>=96);
 }
}
int main(){
 double minRatio=1e9;int poses=0;
 for(int t=0;t<LifeBeat::waveDuration;t+=10)
  for(int hit=0;hit<=420;hit+=10){
   LifeMesh mesh{};mesh.start(nullptr,LifeBeat::greeting(t,hit));poses++;
   for(int j=0;j<count(LifeMesh::ys)-1;j++)for(int i=0;i<count(LifeMesh::xs)-1;i++){
    const int x=LifeMesh::xs[i]*256,y=LifeMesh::ys[j]*256;
    const int X=LifeMesh::xs[i+1]*256,Y=LifeMesh::ys[j+1]*256;
    Pt a=mesh.deform(x,y),b=mesh.deform(X,y),c=mesh.deform(X,Y),d=mesh.deform(x,Y);
    const double ref=double(X-x)*(Y-y);
    double ab=signedArea(a,b,c)/ref,ac=signedArea(a,c,d)/ref;
    TEST(ab>0.0&&ac>0.0);
    if(ab<minRatio)minRatio=ab;if(ac<minRatio)minRatio=ac;
   }
  }
 std::fprintf(stderr,"P18 wave minimum source-space triangle area ratio %.4f, %d timeline/recoil combinations\n",minRatio,poses);
 initDemo(386);cfg.quiet=cfg.eco=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 act(HELLO_WAVE);now=ticks=fx.greetAt+1600;draw();checkPlate();
 int hx=fx.greetX,hy=fx.greetY;
 TEST(hitAt(hx,hy)&&fx.greetingHit(now,hx,hy));
 auto p=L((U(hy)&65535)<<16|(U(hx)&65535));mouse={displayAt.x+hx,displayAt.y+hy};
 PetProc(pet,0x201,1,p);TEST(pressed&&fx.greetPress&&fx.greetContact==now);
 PetProc(pet,0x202,0,p);TEST(!pressed&&!fx.greetPress&&fx.greeting(now));
 mouse={9000,9000};now=ticks+=205;draw();checkPlate();
 freeFrame();TEST(!liveBytes&&!waveArt);
 std::fprintf(stderr,"PASS P18 wave mesh (%d checks)\n",checks);
}
