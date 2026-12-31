const {spawn}=require('node:child_process'),{once}=require('node:events');
const fs=require('fs'),{createCanvas,GlobalFonts}=require('@napi-rs/canvas');
function take(name){
 const [dim,...rows]=fs.readFileSync('obj/'+name+'.tsv','utf8').trim().replace(/^Sleeve:.*\r?\n/,'').split(/\r?\n/).map(r=>r.trim().split(/ +/).map(Number))
 const [w,h]=dim,fd=fs.openSync('obj/'+name+'.raw','r'),buf=Buffer.alloc(w*h*4);
 let c=createCanvas(w,h),ctx=c.getContext('2d'),im=ctx.createImageData(w,h);
 function frame(i,pointer=false,day=false){
  if(fs.readSync(fd,buf,0,buf.length,i*buf.length)!==buf.length)throw Error('short '+i)
  const data=im.data,bg=day?[239,239,247]:[23,23,43];
  for(let j=0;j<buf.length;j+=4){
   const k=(255-buf[j+3])/255;data[j]=buf[j+2]+bg[0]*k;data[j+1]=buf[j+1]+bg[1]*k;data[j+2]=buf[j]+bg[2]*k;data[j+3]=255;
  }
  ctx.putImageData(im,0,0);
  if(pointer){
   let [,x,y]=rows[i];ctx.save();ctx.translate(x,y);
   ctx.lineWidth=2;ctx.lineJoin='round';ctx.strokeStyle='#30203d';ctx.fillStyle=i>=208&&i<=210||i===305?'#ffc668':'white';
   ctx.beginPath();ctx.moveTo(0,0);for(const [a,b] of [[1,17],[5,13],[9,21],[12,19],[8,11],[15,11]])ctx.lineTo(a,b);ctx.closePath();ctx.stroke();ctx.fill();ctx.restore();
  }
  return c
 }
 return {w,h,rows,frame}
}
GlobalFonts.registerFromPath('C:/Windows/Fonts/msyh.ttc','BaiUI');
const ff=process.env.FFMPEG||'ffmpeg';
const name=process.argv[2],mode=process.argv[3],dest=process.argv[4];
const pair=mode==='compare',unlit=mode==='unlit',w=pair?984:492,h=492;
const c=createCanvas(w,h),ctx=c.getContext('2d');
const a=pair?take('p25'):null,b=take(name);
function make(i,showPointer){
 ctx.fillStyle='#17172b';ctx.fillRect(0,0,w,h);
 if(pair){
  ctx.drawImage(a.frame(i,showPointer),10,52);
  ctx.fillStyle='#37344d';ctx.fillRect(491,28,1,436);
 }
 ctx.drawImage(b.frame(i,showPointer),w-482,pair?52:41);
 if(pair){
  for(let n=0;n<2;n++){
   ctx.fillStyle=n?'#ffcf8a':'#c6c2df';
   ctx.font='bold 19px "Segoe UI"';ctx.fillText(n?'P26':'P25',32+492*n,37);
   ctx.font='16px BaiUI';ctx.fillText(n?'星落指间':'藏在心口的星星',82+492*n,36);
  }
 }
}
async function main(){
 let p=spawn(ff,['-y','-v','error','-f','rawvideo','-pixel_format','rgba','-video_size',w+'x'+h,'-framerate','30','-i','-','-an','-pix_fmt','yuv420p','-c:v','libx264','-threads','4','-preset','medium','-crf','14','-movflags','+faststart',dest+'.mp4'],{stdio:['pipe','inherit','inherit'],windowsHide:true});
 for(let i=0;i<b.rows.length;i++){
  if(pair&&i===219){
    make(i,false);fs.writeFileSync(dest+'.png',c.toBuffer('image/png'))
  }
  make(i,!unlit);
  const data=ctx.getImageData(0,0,w,h).data;
  if(!p.stdin.write(Buffer.from(data.buffer)))await once(p.stdin,'drain');
 }
 p.stdin.end();let [rc]=await once(p,'exit');if(rc)throw Error('encode '+rc);
 console.log(dest,b.rows.length,fs.statSync(dest+'.mp4').size)
}
main().catch(e=>{console.error(e);process.exitCode=1})

