'use strict';
const {armPerformancePose}=require('./arm_motion');
const rad=a=>a*Math.PI/180;
function rot(v,d){let a=rad(d);return [Math.cos(a)*v[0]-Math.sin(a)*v[1],Math.sin(a)*v[0]+Math.cos(a)*v[1]]}
const add=(a,b)=>[a[0]+b[0],a[1]+b[1]],sub=(a,b)=>[a[0]-b[0],a[1]-b[1]], norm=a=>Math.hypot(...a);
const shoulder=[374,448],elbow=[334,660],wrist=[302,523],tip=[270,380];
const points=[];for(let i=0;i<=360;i++){let p=armPerformancePose(i/30),a=12*p.armLift,b=-22*p.elbowCurl,c=18*p.wristWave;let e=add(shoulder,rot(sub(elbow,shoulder),a)),w=add(e,rot(sub(wrist,elbow),a+b)),h=add(w,rot(sub(tip,wrist),a+b+c));points.push({t:i/30,e,w,h});if(Math.abs(norm(sub(e,shoulder))-norm(sub(elbow,shoulder)))>1e-5||Math.abs(norm(sub(w,e))-norm(sub(wrist,elbow)))>1e-5||Math.abs(norm(sub(h,w))-norm(sub(tip,wrist)))>1e-5)throw Error('length drift');}
const scale=386/1491;console.log(JSON.stringify({sampleCount:points.length,neutral:points[0],end:points.at(-1),wristExcursionPx386:Math.max(...points.map(x=>norm(sub(x.w,wrist))))*scale,fingertipExcursionPx386:Math.max(...points.map(x=>norm(sub(x.h,tip))))*scale,maxFingertipStepPx386:Math.max(...points.slice(1).map((x,i)=>norm(sub(x.h,points[i].h))))*scale,minTipX:Math.min(...points.map(x=>x.h[0])),maxTipX:Math.max(...points.map(x=>x.h[0]))},null,2));
