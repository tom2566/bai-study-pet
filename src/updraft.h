#pragma once
// Parent transforms for the seated airborne pose. Units are milliseconds,
// radians, and pixels in the 1024 x 1536 painting. Positive y points down.
struct Updraft {
 struct Beat {
  float gather,drive,crest,returning;
  static Beat at(float ms){
   // Fold upwards against the load, drive down, then brake after the apex.
   // The wing reverses direction while the body is still rising.
   return {envelope(ms,0,385,432,824),
           envelope(ms,401,786,820,1310),
           envelope(ms,476,1040,1080,1840),
           envelope(ms,1120,1610,1650,2280)};
  }
  Beat operator*(float w)const{
   return {gather*w,drive*w,crest*w,returning*w};
  }
  Beat operator+(Beat b)const{
   return {gather+b.gather,drive+b.drive,crest+b.crest,returning+b.returning};
  }
  float sweep()const{return -gather+.78f*drive-.38f*returning;}
  float height()const{return 43*gather-124*crest+16*returning;}
 };
 silk::Pivot pelvis,ribs;
 V offset;
 float torso,bank,upperArm,outerArm,palmRoll;
 float shoulder,spar,tip,fan,drag,hem,balance,tailRoot,tailEnd;
 float thigh,calf,point,toe,look,watch;
 void solve(float t,float attention,float reply,float pat){
  // All delayed channels are evaluated from the same clock. This keeps a
  // resize or missed frame from feeding a large error into a spring.
  float phase=float(int(t)%6000);
  float patWeight=1-envelope(reply,0,170,1670,2310);
  float rest=(1-attention)*patWeight*(1-envelope(pat,0,310,985,1600));
  auto at=[&](float delay){
   Beat idle=Beat::at((phase-delay)*.72f)*(.79f*rest);
   Beat catchStar=Beat::at((reply-delay)*1.1f);
   Beat nuzzle=Beat::at((pat-delay)*1.85f)*(.53f*patWeight);
   return idle+catchStar+nuzzle;
  };
  Beat wing=at(0),elbow=at(94),outer=at(205);
  Beat trunk=at(68),head=at(155),knee=at(204),ankle=at(345);
  Beat silk=at(242),tipTail=at(332);
  float roll=osc(t-200,6000)*rest;
  float breathe=osc(t-590,3000)*rest;
  // Translate the pelvis once, counter-rotate the shoulders above the
  // sash. Both leg roots share the seat, including the hidden rear knee.
  bank=.045f*roll+.104f*trunk.gather-.102f*trunk.crest+.037f*trunk.returning;
  torso=-.058f*roll-.218f*trunk.gather+.221f*trunk.crest-.064f*trunk.returning;
  pelvis.set({534,808},bank);
  ribs.set({589,687},torso);
  offset={18*roll-31*trunk.gather+34*trunk.crest-9*trunk.returning,
          trunk.height()+10*breathe};
  look=.088f*head.gather-.155f*head.crest+.042f*head.returning;
  watch=rest*envelope(phase,95,446,1090,1920);
  upperArm=bank+torso;
  outerArm=.174f*head.gather-.246f*head.crest+.07f*head.returning;
  palmRoll=.14f*elbow.drive-.11f*silk.crest;
  // The leading edge is driven at the shoulder, with a delayed change
  // in camber and a folding wrist. The membrane has no independent clock.
  shoulder=wing.sweep();
  spar=elbow.sweep();tip=outer.sweep();
  fan=.136f*wing.gather-.042f*elbow.drive+.088f*outer.returning;
  drag=silk.height()-trunk.height();
  hem=ankle.height()-trunk.height();
  balance=.77f*silk.gather-silk.crest+.42f*silk.returning;
  tailRoot=.30f*elbow.gather-.125f*elbow.crest+.07f*elbow.returning;
  tailEnd=.60f*tipTail.gather-.33f*tipTail.crest+.16f*tipTail.returning;
  thigh=.285f*knee.crest-.125f*knee.gather-.112f*knee.returning;
  calf=-.31f*ankle.crest+.171f*ankle.gather+.10f*ankle.returning;
  point=-.16f*ankle.crest+.12f*ankle.returning;
  toe=.29f*knee.crest-.15f*knee.returning;
 }
 V seat(V q)const{return pelvis.apply(q)+offset;}
 V body(V q,float y)const{
  return seat(ribs.apply(q,1-fade(y,562,825)));
 }
};
