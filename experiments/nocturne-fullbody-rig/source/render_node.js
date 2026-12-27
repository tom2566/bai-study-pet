// Exact same independent part renderer as the browser UI; node canvas offline evidence export.
const fs=require('fs'),path=require('path'),{pathToFileURL}=require('url');
const sharp=require('sharp');
const {createCanvas}=require('@napi-rs/canvas'),{Rig,performancePose}=require('./renderer.js');
async function main(){
 const manifest=path.resolve(process.argv[2]),dest=path.resolve(process.argv[3]),W=+(process.argv[4]||580),H=+(process.argv[5]||580);
 fs.mkdirSync(dest,{recursive:true});
 const model=JSON.parse(fs.readFileSync(manifest,'utf8')),canvas=createCanvas(W,H);
 const rig=await new Rig(canvas,model,pathToFileURL(manifest).href).load();
 rig.viewport={width:W,height:H};rig.stageHeight=H-4;rig.deviceScale=2;
 const png=async()=>sharp(await canvas.encode("png")).resize(W,H,{kernel:'lanczos3'}).png().toBuffer()
 const states={
  rest:{},lookLeft:{eyeX:-1},lookRight:{eyeX:1},lookUp:{eyeY:-1},lookDown:{eyeY:1},blinkL:{eyeOpenL:0},blinkR:{eyeOpenR:0},blinkBoth:{eyeOpenL:0,eyeOpenR:0},blinkMid:{eyeOpenL:.5,eyeOpenR:.5},smile:{smile:.8},mouth:{mouthOpen:.55,smile:.55},roll:{headRoll:1},tilt:{headX:1,headY:1},hair:{hairX:1,hairY:.7},combo:{headX:-.8,headY:.65,headRoll:-.6,eyeX:.7,eyeY:-.5,eyeOpenL:.24,eyeOpenR:.9,smile:.7,mouthOpen:.25,hairX:1}
 };
 for(const x of [-1,0,1])for(const y of [-1,0,1])states['grid_'+(x+1)+'_'+(y+1)]={headX:x,headY:y,headRoll:x*.65,eyeX:-x,eyeY:y,eyeOpenL:.42+.3*(x+1),eyeOpenR:.42+.3*(1-x),smile:.6,mouthOpen:.32,hairX:-x,hairY:y*.5};
 Object.assign(states,{armRaised:{armLift:.7,elbowCurl:0},armOut:{elbowCurl:1,wristWave:-1},wave:{armLift:.25,elbowCurl:.05,wristWave:.8},kneesLeft:{kneeL:-1,kneeR:-.8},kneesRight:{kneeL:.8,kneeR:1},tailLeft:{tailSwing:-1},tailRight:{tailSwing:1},bodyLean:{pelvisRoll:.9,headRoll:-.7},fullCombo:{armLift:.25,elbowCurl:.1,wristWave:.7,kneeL:-.75,kneeR:-.65,tailSwing:.7,pelvisRoll:.6,headRoll:-.8,eyeX:.3,eyeOpenL:0,smile:.8,mouthOpen:.5}});
 const log={};
 const save=async(name,v)=>{rig.reset();rig.setAll(v,true);rig.draw();const buf=await png();fs.writeFileSync(path.join(dest,name+'.png'),buf);log[name]={params:{...rig.params},stats:{...rig.stats},view:{...rig.view}};if(rig.stats.flip)throw Error('triangle flip in '+name);};
 for(const [k,v] of Object.entries(states))await save(k,v);
 const fps=+(process.argv[6]||0);
 if(fps){const fdir=path.join(dest,'frames');fs.mkdirSync(fdir,{recursive:true});for(let i=0;i<12*fps;i++){rig.reset();rig.setAll(performancePose(i/fps),true);rig.draw();if(rig.stats.flip)throw Error('triangle flip frame '+i);fs.writeFileSync(path.join(fdir,String(i).padStart(4,'0')+'.png'),await png());}}
 fs.writeFileSync(path.join(dest,'metrics.json'),JSON.stringify(log,null,2));console.log('Rendered',Object.keys(states).length,'arbitrary poses',fps?12*fps+' param-driven frames':'', model.name);
}
main().catch(e=>{console.error(e);process.exit(1)})
