/* Hierarchical shoulder-elbow-wrist articulation. Art pieces are independently painted. */
'use strict';
const clamp=(v,a=0,b=1)=>Math.max(a,Math.min(b,v));
const smooth=t=>{t=clamp(t);return t*t*(3-2*t)};
const rise=(a,b,t)=>smooth((t-a)/(b-a));
const band=(a,b,c,d,t)=>rise(a,b,t)-rise(c,d,t);
/** Curves in arbitrary parameter space. No prerendered video or image interpolation. */
function armPerformancePose(time) {
 const t=clamp(time,0,12);
 // Acknowledge viewer without abrupt starts, then a warm restrained wave and rest.
 const anticipation=.12*band(.2,.55,.66,.95,t);
 const lift=band(.8,2.0,7.3,9.2,t);
 const curl=0.75*band(1.1,2.25,7.15,9.05,t)-0.15*band(.25,.6,.7,1.0,t);
 const sway=band(2.10,2.54,6.35,7.2,t)*(.82*Math.sin(2*Math.PI*(t-2.10)/1.50));
 return {armLift:clamp(lift+anticipation),elbowCurl:clamp(curl,-1,1),wristWave:clamp(sway,-1,1)};
}
function augmentManifest(manifest,registered,opts={}) {
 const result=JSON.parse(JSON.stringify(manifest));
 const j=registered.joints,parent=opts.parent??'body';
 if (!j.shoulder||!j.elbow||!j.wrist) throw Error('Missing anatomical pivots');
 const ids=['armShoulder','armElbow','armWrist'];
 if((result.groups||[]).some(g=>ids.includes(g.id))) throw Error('Arm groups already exist');
 result.groups ||= [];
 result.groups.push(
  {id:ids[0],pivot:j.shoulder,parent,motion:{rotate:{armLift:opts.shoulderLiftDeg??12}}},
  {id:ids[1],pivot:j.elbow,parent:ids[0],motion:{rotate:{elbowCurl:opts.elbowCurlDeg??-22,armLift:opts.elbowCoupledDeg??0}}},
  {id:ids[2],pivot:j.wrist,parent:ids[1],motion:{rotate:{wristWave:opts.wristWaveDeg??18,armLift:opts.wristCoupledDeg??0}}});
 result.features=[...new Set([...(result.features||[]),'armLift','elbowCurl','wristWave'])];
 const prefix=opts.prefix||'';
 result.layers.push(...registered.layers.map(l=>({...l,file:prefix+l.file})));
 return result;
}
if(typeof module!=='undefined')module.exports={armPerformancePose,augmentManifest};
