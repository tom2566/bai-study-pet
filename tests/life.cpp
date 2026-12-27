#include "capture.cpp"
static L localPt(int x,int y){return L((U(y)&65535)<<16|(U(x)&65535));}
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):386;
 bool film=argc>2&&std::strcmp(argv[2],"film")==0;
 bool stills=argc>2&&std::strcmp(argv[2],"stills")==0;
 // All 160 source triangles must retain orientation over the entire
 // non-looping timeline, before the screen-space posture transform.
 double minRatio=1e9;
 for(int t=0;t<LifeBeat::duration;t+=10){
  LifeMesh mesh{};mesh.start(nullptr,LifeBeat::at(t));
  for(int j=0;j<count(LifeMesh::ys)-1;j++)for(int i=0;i<count(LifeMesh::xs)-1;i++){
   const int x=LifeMesh::xs[i]*256,y=LifeMesh::ys[j]*256;
   const int X=LifeMesh::xs[i+1]*256,Y=LifeMesh::ys[j+1]*256;
   Pt a=mesh.deform(x,y),b=mesh.deform(X,y),c=mesh.deform(X,Y),d=mesh.deform(x,Y);
   auto area=[](Pt a,Pt b,Pt c){return L(b.x-a.x)*(c.y-a.y)-L(b.y-a.y)*(c.x-a.x);};
   double ref=double(X-x)*(Y-y);
   double ab=area(a,b,c)/ref,ac=area(a,c,d)/ref;
   TEST(ab>0.0&&ac>0.0);if(ab<minRatio)minRatio=ab;if(ac<minRatio)minRatio=ac;
  }
 }
 std::fprintf(stderr,"Minimum source-space triangle area ratio %.4f\n",minRatio);
 {ResponseMotion motion{};TEST(motion.beginLife(1000));TEST(motion.living(2000));
  TEST(!motion.beginLife(2000));motion.finishLife();TEST(!motion.living(2010));
  TEST(!motion.beginLife(14000));TEST(motion.beginLife(15000));
  TEST(!motion.living(15000+LifeBeat::duration));}
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(SILVER);act(VIEW_BODY);dismiss();mouse={9000,9000};now=ticks+=1200;draw();nextBlink=~0ULL;
 int x=0,y=0,best=10000000;
 int wantedX=frame.pad+frame.w*460/1000,wantedY=frame.pad+frame.h*195/1000;
 for(int j=frame.pad;j<frame.pad+frame.h;j++)for(int i=frame.pad;i<frame.pad+frame.w;i++){
  if((bits[j*frame.pitch+i]>>24)<210||zone(stage,(i-frame.pad)*1000/frame.w,(j-frame.pad)*1000/frame.h,current)!=Head)continue;
  int dx=i-wantedX,dy=j-wantedY,d=dx*dx+dy*dy;
  if(d<best){best=d;x=i;y=j;}
 }
 TEST(best<10000000);Q zero=now;int area=frame.pitch*frame.totalH();
 std::fprintf(stderr,"Life clip: %dx%d, 240 frames 30 Hz, forehead down f15/up f38\n",frame.pitch,frame.totalH());
 for(int i=0;i<240;i++){
  now=ticks=zero+i*1000/30;
  if(i>=15&&i<=38)mouse={displayAt.x+x,displayAt.y+y};else mouse={9000,9000};
  if(i==15){PetProc(pet,0x201,1,localPt(x,y));TEST(pressed&&downSpot==Head);}
  if(i==38){PetProc(pet,0x202,0,localPt(x,y));TEST(!pressed&&current==Idle);TEST(fx.living(now));}
  PetProc(pet,0x113,1,0);inspect(i);
  if(i==90)TEST(fx.living(now)&&fx.life(now).raise>900&&fx.life(now).joy>500);
  if(i==192)TEST(!fx.living(now));
  if(film)std::fwrite(bits,4,area,stdout);
  if(stills&&(i==58||i==65||i==76||i==90||i==100||i==125||i==157||i==170)){
   H pic=cairo_image_surface_create_for_data((B*)bits,0,frame.pitch,frame.totalH(),4*frame.pitch);
   char file[80];std::snprintf(file,sizeof(file),"obj/life-%d-frame-%d.png",h,i);
   TEST(!cairo_surface_write_to_png(pic,file));cairo_surface_destroy(pic);
  }
 }
 TEST(!empty&&!borders&&!violation&&!clipped);freeFrame();TEST(!liveBytes);
 std::fprintf(stderr,"PASS life %d (%d checks)\n",h,checks);
}
