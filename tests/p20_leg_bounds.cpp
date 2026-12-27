// Mathematical regression for exact P20 fast paths. This is independent
// of the actual 210-frame p19_step replay and checks every Q8 source row.
#include "capture.cpp"
static LegMotion::Bounds legacyBounds(int y){
 int i=0,lo=0,hi=count(LegMotion::knots)-2;
 while(lo<hi){int m=(lo+hi+1)/2;if(LegMotion::knots[m]*256<=y)lo=m;else hi=m-1;}i=lo;
 int a=LegMotion::knots[i]*256,b=LegMotion::knots[i+1]*256;
 int t=limit((y-a)*1024/(b-a),0,1024);
 auto interp=[&](const int* k){return k[i]*256+(k[i+1]-k[i])*t/4;};
 int l=interp(LegMotion::farL);
 return {interp(LegMotion::nearL),interp(LegMotion::nearR),l,l+interp(LegMotion::farW)};
}
int main(){
 const auto& table=LegMotion::sourceBounds();
 for(int y=LegMotion::BoundTable::first-1024;y<=LegMotion::BoundTable::last+1024;y++){
  auto a=legacyBounds(y),b=table.at(y);
  TEST(a.nl==b.nl&&a.nr==b.nr&&a.fl==b.fl&&a.fr==b.fr);
  // Include the complete original half-pixel feather, not just opaque core.
  TEST(b.nl-128>=230*256&&b.nr+128<=511*256);
  TEST(b.fl-128>=152*256&&big(b.nl,b.fr)+128<=440*256);
 }
 for(int a=-2048;a<=2048;a++)TEST(LegMotion::ramp(a)==limit(a*3/5,0,256));
 for(int d=1;d<=1664;d++){
  LegMotion::Divisor div;div.set(d);
  TEST(div.apply(-2147483647-1,d)==(-2147483647-1)/d);
  TEST(div.apply(2147483647,d)==2147483647/d);
  for(int q:{0,1,257,1024,65535,2147483647/d})for(int r:{-1,0,1,d-1,d,d+1}){
   L value=L(q)*d+r;
   if(value>2147483647||value<-2147483647)continue;
   int n=int(value);TEST(div.apply(n,d)==n/d);TEST(div.apply(-n,d)==-n/d);
  }
 }
 unsigned long long countPoints=0,rejected=0;
 for(int t=0;t<StepBeat::duration;t+=5){
  LegMotion legs{};legs.start(StepBeat::at(t),743,960);if(!legs.visible)continue;
  for(int y=800*256;y<=1500*256;y+=19*256+37)for(int x=100*256;x<=700*256;x+=17*256+29){
   Pt p{x,y};Pt a=legs.far.inverse(p),b=legs.near.inverse(p);
   bool far=legs.far.canSample(p),near=legs.near.canSample(p);
   if(!far){TEST(!LegMotion::farMask(a,legacyBounds(a.y),true));rejected++;}
   if(!near){TEST(!LegMotion::nearMask(b,legacyBounds(b.y)));rejected++;}
   countPoints+=2;
  }
 }
 TEST(rejected>countPoints/4);
 std::printf("PASS exact Q8 silhouette, division and directional ROI (%d checks): %llu candidate samples, %llu rejected mathematically zero, static table %zu bytes\n",checks,countPoints,rejected,sizeof(LegMotion::BoundTable));
}
