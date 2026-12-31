// Original hand animation, in moon_bai's 1024 x 1536 registration.
// node tools/draw_cradle.cjs  (requires @napi-rs/canvas)
const {createCanvas,Path2D}=require('@napi-rs/canvas');
const {writeFileSync}=require('node:fs');
const sheet=createCanvas(960,720), out=sheet.getContext('2d');
const tile=createCanvas(768,576),c=tile.getContext('2d');
const curve=(a,b,u)=>a.map((v,i)=>v+(b[i]-v)*u);
function keyed(a,b,d,t){
 const s=Math.min(2,Math.max(0,t));
 return s<1?curve(a,b,s):curve(b,d,s-1)
}
function path(data,fill,stroke,width=1){
 const p=new Path2D(data);
 if(fill){c.fillStyle=fill;c.fill(p)}
 if(stroke){c.strokeStyle=stroke;c.lineWidth=width;c.stroke(p)}
}
function shade(x1,y1,x2,y2,colors){
 const g=c.createLinearGradient(x1,y1,x2,y2);
 colors.forEach((v,i)=>g.addColorStop(i/(colors.length-1),v));
 return g
}
// Fingertips are rounded at full flexion. The proximal segment stays
// buried in the palm so a bend never exposes the base of a finger.
const ink='#995665',rim='#fff9f0';
function ribbon(points,radii,tone){
 const p=[];
 for(let i=0;i<points.length;i+=2)p.push([points[i],points[i+1]]);
 const norm=([x,y])=>{let r=Math.hypot(x,y);return [-y/r,x/r]};
 const delta=(a,b)=>[a[0]-b[0],a[1]-b[1]];
 const n=p.map((a,i)=>norm(delta(p[Math.min(3,i+1)],p[Math.max(0,i-1)])));
 const edge=f=>p.map(([x,y],i)=>[x+n[i][0]*f*radii[i],y+n[i][1]*f*radii[i]]);
 function line(e){
  let s='';
  for(let j=1;j<=3;j++){
   let a=e[j-1],b=e[j];
   if(j<3)s+=' L'+curve(a,b,.57)+' Q'+b+' '+curve(b,e[j+1],.38);
   else s+=' Q'+curve(a,b,.65)+' '+b;
  }
  return s
 }
 const upper=edge(1),lower=edge(-1),tip=p[3],end=delta(tip,p[2]);
 const ext=curve(tip,[tip[0]+end[0],tip[1]+end[1]],7/Math.max(1,Math.hypot(...end)));
 const shape='M'+upper[0]+line(upper)+' Q'+ext+' '+lower[3]+line(lower.slice().reverse())+' Z';
 path(shape,shade(...upper[1],...lower[1],tone),ink,1.05);
 // A soft plane of reflected light crosses the near side of each joint.
 c.save();c.clip(new Path2D(shape));
 const pad=c.createRadialGradient(...p[1],1,...p[1],14);
 pad.addColorStop(0,'#fff3df82');pad.addColorStop(1,'#ffd2cf00');
 c.fillStyle=pad;c.fillRect(p[1][0]-14,p[1][1]-14,28,28);
 c.restore();
 let h=edge(.65);
 path('M'+h[0]+line(h),null,'#fff8efcc',1.65);
 const nail=curve(tip,p[2],.54),root=curve(tip,p[2],.68);
 path('M'+upper[3]+' Q'+nail+' '+curve(root,lower[2],.24)+' Q'+curve(tip,lower[3],.69)+' '+tip+' Z','#fff2edb3');
 for(let j=1;j<3;j++)
  path('M'+lower[j]+' Q'+curve(lower[j],p[j],.26)+' '+curve(p[j],p[j-1],.11),null,'#b567746e',.87);
}
function hand(t){
 c.resetTransform();c.clearRect(0,0,768,576);c.scale(4,4);c.translate(-16,-288);
 c.lineJoin='round';c.lineCap='round';
 const rose=['#fff5e7','#ffe6db','#fbcac4','#e1a4ab','#ba7b90'];
 const cool=['#fff3ea','#ffdcd6','#f1b4b7','#ca8798','#ab687d'];
 const ivory=['#fff9ee','#ffe9dc','#ffd4ca','#f8bdbc','#dc9ba6'];
 // Far plane, proximal / middle / distal phalanges. The index unfolds last.
 ribbon(keyed([128,394,94,393,69,390,51,393],[130,394,93,384,72,369,62,354],
  [137,383,105,364,101,343,114,332],t-.024*Math.sin(Math.PI*t)),[10,8.2,6.7,4.0],cool);
 ribbon(keyed([131,400,96,390,70,376,49,372],[135,397,96,376,81,352,76,337],
  [142,386,109,354,112,333,130,329],t),[10.8,8.8,6.8,4.3],rose);
 // Opposed thumb and the thenar pad. Keep the wrist in registration.
 const [x,y,b,d,e,f,g,h]=keyed([102,354,108,351,126,363,151,363],
   [114,343,120,340,132,357,155,358],[146,339,153,335,155,351,169,354],t);
 const [a,l,m,v]=keyed([112,407,136,418],[112,397,137,416],[129,389,156,410],t);
 path('M197 368 Q183 358 '+g+' '+h+' Q'+e+' '+f+' '+b+' '+d+' Q'+x+' '+y+' '+(x+1)+' '+(y+7)+
 ' C'+(x+8)+' '+(y+21)+' 147 369 140 380 Q139 390 '+(a+6)+' '+(l-11)+' L'+(a+4)+' '+(l-3)+' Q'+(a+16)+' '+(l+3)+' '+m+' '+v+' Q172 412 190 410 L201 417 Z',
 shade(156,361,166,416,['#fff6ec','#ffded5','#fff3ea','#ffdad3','#e2b2be']),ink,1.02);
 path('M'+(x+3)+' '+(y+1)+' Q'+e+' '+(f+3)+' '+g+' '+(h+3),null,rim,2.2);
 c.save();c.clip(new Path2D('M'+(a+7)+' '+(l-11)+' L145 374 L171 361 L196 380 L186 401 L'+(a+13)+' '+(l-4)+' Z'));
 path('M137 386 Q145 369 166 367 Q152 375 150 380 Q168 374 184 380 Q163 379 141 397 L114 399 Q131 395 137 386','#ec9d9e67');
 path('M119 402 C138 395 160 379 184 379 Q192 379 198 384 Q182 376 142 398 Z','#fffdf6');
 path('M141 381 Q148 373 154 372 M119 395 Q128 393 131 398',null,'#c38188',.9);
 c.restore();
 // Near plane. Ring and little fingers roll towards the thumb earlier.
 ribbon(keyed([128,405,100,396,84,378,72,365],[134,402,102,382,94,360,90,346],
  [144,395,118,368,121,351,136,344],t+.049*Math.sin(Math.PI*t)),[10,8.0,6.4,3.9],rose);
 ribbon(keyed([135,411,111,401,100,385,90,377],[142,406,116,392,108,374,105,365],
  [155,397,133,383,131,368,142,361],t+.077*Math.sin(Math.PI*t)),[8.7,7.2,5.8,3.4],ivory);
 // Roll the edge of the palm over the bases of the foreground fingers.
 path('M'+a+' '+l+' Q'+(a+11)+' '+(l+3)+' '+(a+20)+' '+(l-5)+' Q166 377 187 380 L194 408 Q176 411 '+m+' '+v+' Q'+(a+9)+' '+(v-2)+' '+a+' '+l,
 shade(149,384,159,417,['#fff1ea','#ffe3db','#f4c8cd','#d8a1af']));
 path('M'+a+' '+l+' Q'+(a+9)+' '+(v-2)+' '+m+' '+v+' Q176 411 191 410',null,ink,1.16);
 const base=c.createRadialGradient(a+13,l-4,1,a+13,l-4,17);
 base.addColorStop(0,'#ffe4ddff');base.addColorStop(.55,'#ffded2cd');base.addColorStop(1,'#ffd4cd00');
 path('M'+(a-4)+' '+(l-9)+' Q'+(a+18)+' '+(l-19)+' '+(a+23)+' '+(l-10)+' L'+(a+30)+' '+(l-1)+' L'+(a+12)+' '+(l+4)+' Z',base);
 path('M'+(a+6)+' '+(l-5)+' Q'+(a+10)+' '+(l-11)+' '+(a+17)+' '+(l-8),null,'#fff7ed',1.5);
 path('M'+(a+20)+' '+(l-4)+' Q166 377 183 380',null,'#fff9f4c9',1.8);
}
out.imageSmoothingQuality='high';
for(let i=0;i<25;i++){
 hand(i/12);out.drawImage(tile,i%5*192,Math.floor(i/5)*144,192,144);
}
writeFileSync('assets/cradle.png',sheet.toBuffer('image/png'));
