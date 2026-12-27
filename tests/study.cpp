#include <vector>
#include "capture.cpp"
// Use the real seated menu and clock, with no independent animation layer.
int main(int argc,char** argv){
 int h=argc>1?std::atoi(argv[1]):386;
 int suit=argc>2?std::atoi(argv[2]):0;
 bool film=argc>3;
 initDemo(h);cfg.quiet=cfg.eco=0;book.follow=1;
 act(suit==0?SILVER:suit==1?KNIT:NIGHT);act(VIEW_BODY);dismiss();
 mouse={9000,9000};
 for(int cmd:{BOOK,DRINK}){
  now=ticks+=800;act(cmd);draw();Q zero=now;
  int n=film?144:100;
  for(int i=0;i<n;i++){
   int ms=film?i*1000/30:i*83;
   now=ticks=zero+ms;draw();inspect(i);
   TEST(current==(cmd==BOOK?Read:Coffee));
   TEST(frame.h==h);
   if(film)std::fwrite(bits,4,frame.pitch*frame.totalH(),stdout);
  }
  dir.pref.reduce=1;draw();
  std::vector<U> stable(bits,bits+frame.pitch*frame.totalH());
  now=ticks+=180;draw();
  TEST(!std::memcmp(stable.data(),bits,stable.size()*4));
  dir.pref.reduce=0;
 }
 freeFrame();TEST(!liveBytes&&!borders&&!violation&&!empty&&!clipped);
 std::fprintf(stderr,"PASS seated study %d / %d: %d checks\n",h,suit,checks);
}
