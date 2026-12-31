#pragma once
#include "fullrig.h"
// Canonical registration for the approved Moon seated portrait.
// All joints are reusable model coordinates. A node can exist without
// independent artwork; it is then explicitly marked unavailable by the
// asset manifest, not represented as a complete skinned body.
namespace fullrig {
enum MoonBone {
 Root,Pelvis,Lumbar,Chest,Neck,Head,
 LShoulder,LElbow,LWrist,RShoulder,RElbow,RWrist,
 LHip,LKnee,LAnkle,RHip,RKnee,RAnkle,
 LWingRoot,LWingTip,RWingRoot,RWingTip,
 TailRoot,TailMiddle,TailTip,
 LHairRoot,LHairTip,RHairRoot,RHairTip,AhogeRoot,AhogeTip,MoonBoneCount
};
constexpr Bone moonBones[MoonBoneCount]={
 {-1,{q(527),q(790)}},{Root,{q(505),q(790)}},{Pelvis,{q(500),q(650)}},{Lumbar,{q(488),q(535)}},
 {Chest,{q(485),q(430)}},{Neck,{q(485),q(315)}},
 {Chest,{q(410),q(527)}},{LShoulder,{q(343),q(641)}},{LElbow,{q(361),q(477)}},
 {Chest,{q(625),q(540)}},{RShoulder,{q(575),q(670)}},{RElbow,{q(355),q(685)}},
 {Pelvis,{q(425),q(822)}},{LHip,{q(208),q(790)}},{LKnee,{q(328),q(1170)}},
 {Pelvis,{q(470),q(830)}},{RHip,{q(270),q(775)}},{RKnee,{q(382),q(1180)}},
 {Chest,{q(285),q(504)}},{LWingRoot,{q(170),q(478)}},
 {Chest,{q(803),q(505)}},{RWingRoot,{q(920),q(480)}},
 {Pelvis,{q(710),q(1100)}},{TailRoot,{q(920),q(1028)}},{TailMiddle,{q(990),q(841)}},
 {Head,{q(342),q(255)}},{LHairRoot,{q(285),q(475)}},
 {Head,{q(658),q(276)}},{RHairRoot,{q(720),q(720)}},
 {Head,{q(405),q(132)}},{AhogeRoot,{q(385),q(62)}}
};
// Semantically meaningful independent art layer IDs. Not all are
// present in the flattened P19 source. Additional complete artwork
// supplies them without altering the transform, skin or renderer.
enum Part {Base,LWing,RWing,Tail,LHair,RHair,Ahoge,LeftArm,RightArm,LeftLeg,RightLeg,HeadLayer,ChestLayer,PelvisLayer};
inline I smooth(I t){t=clamp(t,0,one);return times(times(t,t),3*one-2*t);}
inline I ramp(I value,I begin,I end){
 if(end<=begin)return 0;
 return smooth(I(L(value-begin)*one/(end-begin)));
}
inline Vertex three(V p,V uv,I a,I b,I c,I wb,I wc){
 Vertex v=rigid(p,uv,a);wb=clamp(wb,0,one);wc=clamp(wc,0,one);
 if(wb+wc>one)wb=one-wc;
 v.weights[0]={a,one-wb-wc};v.weights[1]={b,wb};v.weights[2]={c,wc};
 return v;
}
// Distal art has a pinned overlap strip at its root. Parent-only
// vertices in that strip cannot drift away while tip bones flex.
// This registration is intentionally conservative for the incomplete
// legacy texture. Meshes for future PSD layers can provide explicit
// vertex weights instead of this procedural template.
inline Vertex moonVertex(Part part,V p,V uv){
 switch(part){
 case LWing:{
  I root=ramp(q(275)-p.x,0,q(110)),tip=ramp(q(210)-p.x,0,q(105));
  return three(p,uv,Chest,LWingRoot,LWingTip,times(root,one-tip),times(root,tip));}
 case RWing:{
  I root=ramp(p.x-q(810),0,q(110)),tip=ramp(p.x-q(870),0,q(105));
  return three(p,uv,Chest,RWingRoot,RWingTip,times(root,one-tip),times(root,tip));}
 case Tail:{
  I root=ramp(p.x-q(690),0,q(180)),mid=ramp(q(1120)-p.y,0,q(220));
  I tip=ramp(q(960)-p.y,0,q(220));
  I wTip=times(times(root,mid),tip),wMid=times(times(root,mid),one-tip),wRoot=times(root,one-mid);
  Vertex v=rigid(p,uv,Pelvis);v.weights[0].weight=one-wTip-wMid-wRoot;
  v.weights[1]={TailRoot,wRoot};v.weights[2]={TailMiddle,wMid};v.weights[3]={TailTip,wTip};return v;}
 case LHair:{
  I distal=ramp(p.y-q(320),0,q(225));I pin=ramp(p.y-q(265),0,q(135));
  return three(p,uv,Head,LHairRoot,LHairTip,times(pin,one-distal),times(pin,distal));}
 case RHair:{
  I distal=ramp(p.y-q(420),0,q(350));I pin=ramp(p.y-q(295),0,q(190));
  return three(p,uv,Head,RHairRoot,RHairTip,times(pin,one-distal),times(pin,distal));}
 case Ahoge:{
  I root=ramp(q(125)-p.y,0,q(65)),tip=ramp(q(78)-p.y,0,q(65));
  return three(p,uv,Head,AhogeRoot,AhogeTip,times(root,one-tip),times(root,tip));}
 case LeftArm:return rigid(p,uv,LWrist);
 case RightArm:return rigid(p,uv,RWrist);
 case LeftLeg:return rigid(p,uv,LAnkle);
 case RightLeg:return rigid(p,uv,RAnkle);
 case HeadLayer:return rigid(p,uv,Head);
 case ChestLayer:return rigid(p,uv,Chest);
 case PelvisLayer:return rigid(p,uv,Pelvis);
 default:return rigid(p,uv,Root);
 }
}
// Non-loop motion: prepare, spread, react, return. Signed distal spring
// follows the authored joint curve with separate inertia. No oscillation
// is added to the stationary portrait. The earlier classic source stays
// available as the byte-exact idle path until full hidden layers exist.
struct MoonMotion {
 Spring leftTip{},rightTip{},tail{},hairLeft{},hairRight{};
 static constexpr I duration=4600;
 static I leftTarget(I t){
  constexpr Key keys[]={{0,0},{420,-7200},{1320,15100},{2350,11400},{3040,-3200},{4160,0},{4600,0}};
  return sample(keys,7,t);
 }
 static I rightTarget(I t){return -leftTarget(max(0,t-120));}
 static I tailTarget(I t){
  constexpr Key keys[]={{0,0},{480,-4200},{1460,11000},{2540,8400},{3400,-3400},{4260,0},{4600,0}};
  return sample(keys,7,t);
 }
 static I headFollow(I t){
  constexpr Key keys[]={{0,0},{620,5300},{1410,-2800},{2810,0},{3530,2000},{4300,0},{4600,0}};
  return sample(keys,7,t);
 }
 void reset(){
  leftTip={};rightTip={};tail={};hairLeft={};hairRight={};
  leftTip.stiffness=q(130);leftTip.damping=q(18);rightTip=leftTip;
  tail.stiffness=q(76);tail.damping=q(13);
  hairLeft.stiffness=q(115);hairLeft.damping=q(14);hairRight=hairLeft;
 }
 void evaluate(I t,Pose* p){
  t=clamp(t,0,duration);
  for(I i=0;i<MoonBoneCount;i++)p[i]=Pose{};
  leftTip.advance(t,[](I u){return leftTarget(u)/2;});
  rightTip.advance(t,[](I u){return rightTarget(u)/2;});
  tail.advance(t,[](I u){return tailTarget(u);});
  hairLeft.advance(t,[](I u){return headFollow(u);});
  hairRight.advance(t,[](I u){return -headFollow(max(0,u-110));});
  p[LWingRoot].angle=leftTarget(t);p[RWingRoot].angle=rightTarget(t);
  p[LWingTip].angle=leftTip.value;p[RWingTip].angle=rightTip.value;
  p[TailRoot].angle=tail.value/3;p[TailMiddle].angle=tail.value/2;p[TailTip].angle=tail.value/3;
  p[LHairRoot].angle=hairLeft.value/3;p[LHairTip].angle=hairLeft.value;
  p[RHairRoot].angle=hairRight.value/3;p[RHairTip].angle=hairRight.value;
  p[AhogeRoot].angle=hairLeft.value/2;p[AhogeTip].angle=hairLeft.value;
  // Preserve the exact classic rest matrices once all tracks finish.
  // A short final envelope removes the residual spring velocity before
  // the rig yields back to the original idle rendering path.
  I rest=one-ramp(q(t),q(4300),q(duration));
  for(I i=0;i<MoonBoneCount;i++)p[i].angle=times(p[i].angle,rest);
 }
};
} // namespace fullrig
