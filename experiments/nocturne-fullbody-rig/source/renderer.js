/* Seam-free local knee motion on one complete, independently painted leg texture.
   This is 2D articulation ONLY: no new hidden pixels and no 3D turn are synthesized.
   Source may include a fully authored thigh/knee/shin/boot. Rotation is applied only
   below knee, with a C^1 joint band. Hip motion remains a separate manifest group.
   Both the browser's Canvas and Node Canvas can run the same module. */
const BaiLegDeform = (() => {
  const cache = new WeakMap();
  const clamp=(x,a,b)=>Math.max(a,Math.min(b,x));
  const smooth=t=>{t=clamp(t,0,1);return t*t*(3-2*t);};
  function weight(y,kneeY,halfBand){ return smooth((y-kneeY+halfBand)/(2*halfBand)); }
  function forward(x,y,knee,halfBand,theta) {
    const a=theta*weight(y,knee[1],halfBand), c=Math.cos(a),s=Math.sin(a),
      u=x-knee[0],v=y-knee[1];
    return [knee[0]+c*u-s*v,knee[1]+s*u+c*v];
  }
  // For a fixed output pixel, source y obeys v = -sin(theta*w(v))*dx + cos(...)*dy.
  // Since only the small band is nonrigid, most pixels use a closed-form solution.
  // Newton on the remaining band is bounded and followed by a residual check.
  function inverse(x,y,knee,halfBand,theta) {
    const X=x-knee[0], Y=y-knee[1],c=Math.cos(theta),s=Math.sin(theta);
    if(Y<=-halfBand) {
      // strict inverse of static thigh; verify a competing bent solution does not matter,
      // because accepted source configurations have monotonic band map/no folds.
      return [x,y];
    }
    let v=-s*X+c*Y;
    if(v>=halfBand)return [knee[0]+c*X+s*Y,knee[1]+v];
    v=clamp(v,-halfBand,halfBand);
    for(let i=0;i<7;i++){
      const t=clamp((v+halfBand)/(2*halfBand),0,1),
        a=theta*t*t*(3-2*t), C=Math.cos(a),S=Math.sin(a),
        f=v+S*X-C*Y, d=1+(C*X+S*Y)*theta*3*t*(1-t)/halfBand;
      if(Math.abs(f)<1e-4)break;
      if(d<.15)return null;
      v=clamp(v-f/d,-halfBand,halfBand);
    }
    const a=theta*smooth((v+halfBand)/(2*halfBand)), C=Math.cos(a),S=Math.sin(a);
    if(Math.abs(v+S*X-C*Y)>.15)return null;
    return [knee[0]+C*X+S*Y,knee[1]+v];
  }
  function getTexture(rig,layer,newCanvas,scale) {
    const im=rig.images.get(layer.file);
    if(!im)throw Error('missing authored leg image '+layer.file);
    const w=layer.size?.[0]||im.width,h=layer.size?.[1]||im.height,
      nx=Math.max(1,Math.round(w*scale)),ny=Math.max(1,Math.round(h*scale));
    let o=cache.get(layer);
    if(o?.nx===nx&&o?.ny===ny&&o.im===im)return o;
    const tex=newCanvas(nx,ny),ctx=tex.getContext('2d',{willReadFrequently:true});
    ctx.imageSmoothingEnabled=true;ctx.imageSmoothingQuality='high';
    ctx.drawImage(im,0,0,nx,ny);
    const rgba=ctx.getImageData(0,0,nx,ny).data,
      premul=new Float32Array(rgba.length);
    for(let i=0;i<rgba.length;i+=4){
      const a=rgba[i+3]/255;
      premul[i]=rgba[i]*a;premul[i+1]=rgba[i+1]*a;premul[i+2]=rgba[i+2]*a;premul[i+3]=rgba[i+3];
    }
    o={im,w,h,nx,ny,sx:nx/w,sy:ny/h,premul,output:newCanvas(1,1)};cache.set(layer,o);return o;
  }
  function bounding(w,h,knee,halfBand,theta) {
    let minX=Infinity,minY=Infinity,maxX=-Infinity,maxY=-Infinity;
    // extrema at one horizontal edge for each source y; sample fine in joint region,
    // plus exact outside-band endpoints. 4px conservative padding prevents clipping.
    let ys=[0,h,clamp(knee[1]-halfBand,0,h),clamp(knee[1]+halfBand,0,h)];
    for(let i=0;i<=24;i++)ys.push(clamp(knee[1]-halfBand+2*halfBand*i/24,0,h));
    for(let y of ys)for(let x of [0,w]){
      const p=forward(x,y,knee,halfBand,theta);
      minX=Math.min(minX,p[0]);minY=Math.min(minY,p[1]);maxX=Math.max(maxX,p[0]);maxY=Math.max(maxY,p[1]);
    }
    return [Math.floor(minX)-4,Math.floor(minY)-4,Math.ceil(maxX)+4,Math.ceil(maxY)+4];
  }
  function draw(rig,ctx,layer,params,newCanvas){
    const bend=layer.bend||{},o=layer.origin||[0,0],knee=bend.knee;
    if(!knee||!(bend.halfBand>0))throw Error('legBend requires knee and positive band: '+layer.id);
    let deg=0;for(const [k,c] of Object.entries(bend.rotate||{}))deg+=(params[k]||0)*c;
    let theta=clamp(deg,-(bend.limit||12),bend.limit||12)*Math.PI/180;
    if(Math.abs(theta)<.00005){rig.drawImage(ctx,layer);return;}
    const m=ctx.getTransform(),scale=clamp(Math.hypot(m.a,m.b),.25,bend.maxSampleScale||1.45),t=getTexture(rig,layer,newCanvas,Math.max(scale,Math.min(1,scale*1.6)));
    // Use one consistent floating canonical coordinate system despite integer raster rounding.
    const k=[(knee[0]-o[0]),(knee[1]-o[1])],hb=bend.halfBand;
    // Tail can bend along x; swapping the axes reflects handedness, hence -theta.
    const horizontal=bend.axis==='x',kk=horizontal?[k[1],k[0]]:k;
    const bounds=horizontal?bounding(t.h,t.w,kk,hb,-theta):bounding(t.w,t.h,k,hb,theta);
    const [x0,y0,x1,y1]=horizontal?[bounds[1],bounds[0],bounds[3],bounds[2]]:bounds;
    const w=Math.max(1,Math.ceil((x1-x0)*scale)),h=Math.max(1,Math.ceil((y1-y0)*scale));
    if(t.output.width!==w||t.output.height!==h){t.output.width=w;t.output.height=h;}
    const oc=t.output.getContext('2d'),id=oc.createImageData(w,h),dst=id.data,src=t.premul,sw=t.nx,sh=t.ny;
    let inverseFails=0;
    for(let y=0;y<h;y++)for(let x=0;x<w;x++){
      const qx=x0+(x+.5)/scale,qy=y0+(y+.5)/scale;
      let p=horizontal?inverse(qy,qx,kk,hb,-theta):inverse(qx,qy,k,hb,theta);
      if(!p){inverseFails++;continue;}
      if(horizontal)p=[p[1],p[0]];
      const fx=p[0]*t.sx-.5,fy=p[1]*t.sy-.5,ix=Math.floor(fx),iy=Math.floor(fy),
        ax=fx-ix,ay=fy-iy,dx=(y*w+x)*4;
      if(ix>=sw||iy>=sh||ix< -1||iy< -1)continue;
      let A=0,R=0,G=0,B=0;
      for(let j=0;j<2;j++)for(let i=0;i<2;i++){
        const sx=ix+i,sy=iy+j;
        if(sx<0||sy<0||sx>=sw||sy>=sh)continue;
        const wt=(i?ax:1-ax)*(j?ay:1-ay),si=(sy*sw+sx)*4;
        R+=wt*src[si];G+=wt*src[si+1];B+=wt*src[si+2];A+=wt*src[si+3];
      }
      if(A>.001){dst[dx]=255*R/A;dst[dx+1]=255*G/A;dst[dx+2]=255*B/A;dst[dx+3]=A;}
    }
    oc.putImageData(id,0,0);
    ctx.drawImage(t.output,o[0]+x0,o[1]+y0,w/scale,h/scale);
    rig.stats.draws++;
    // Nonzero count can be outside paint; diagnostic only. An actual inverse failure
    // through opaque silhouette must be checked in real pose images, not hand-waved.
    rig.stats.legInverseFails=(rig.stats.legInverseFails||0)+inverseFails;
  }
  return {draw,forward,inverse,weight,bounding};
})();
if(typeof module!=='undefined'&&module.exports)module.exports=BaiLegDeform;

/* Bai independently layered part viewer. Canvas 2D, local-only, no network assets. */
'use strict';
const clamp=(v,a=-1,b=1)=>Math.max(a,Math.min(b,v));
const lerp=(a,b,t)=>a+(b-a)*t;
const sm=t=>{t=clamp(t,0,1);return t*t*(3-2*t)};
const ease=(a,b,t)=>sm((t-a)/(b-a));
const copy=x=>JSON.parse(JSON.stringify(x));
const def={headX:0,headY:0,headRoll:0,eyeX:0,eyeY:0,eyeOpenL:1,eyeOpenR:1,smile:0,mouthOpen:0,browL:0,browR:0,breath:0,hairX:0,hairY:0,armLift:0,elbowCurl:1,wristWave:0,kneeL:0,kneeR:0,tailSwing:0,pelvisRoll:0};
const controls=[
 ['头部','headX','轻转头',-1,1,.01],['头部','headY','轻抬低',-1,1,.01],['头部','headRoll','头部倾斜',-1,1,.01],
 ['视线','eyeX','视线水平',-1,1,.01],['视线','eyeY','视线垂直',-1,1,.01],['视线','eyeOpenL','左眼开合',0,1,.01],['视线','eyeOpenR','右眼开合',0,1,.01],
 ['表情','smile','微笑',0,1,.01],['表情','mouthOpen','张嘴',0,1,.01],['表情','browL','左眉',-1,1,.01],['表情','browR','右眉',-1,1,.01],
 ['生命感','breath','呼吸',0,1,.01],['生命感','hairX','发丝惯性X',-1,1,.01],['生命感','hairY','发丝惯性Y',-1,1,.01],
 ['手部','armLift','抬手',0,1,.01],['手部','elbowCurl','肘部',0,1,.01],['手部','wristWave','手腕',-1,1,.01],
 ['身体','kneeL','左膝摆动',-1,1,.01],['身体','kneeR','右膝摆动',-1,1,.01],['身体','tailSwing','鳞尾惯性',-1,1,.01],['身体','pelvisRoll','坐姿重心',-1,1,.01]
];
function ctx2(canvas){return canvas.getContext('2d',{alpha:true,desynchronized:false})}
const inNode=typeof document==='undefined';
function newCanvas(w,h){if(inNode)return require('@napi-rs/canvas').createCanvas(w,h);const c=document.createElement('canvas');c.width=w;c.height=h;return c}
function transformPoint(m,p){return [m.a*p[0]+m.c*p[1]+m.e,m.b*p[0]+m.d*p[1]+m.f]}
function at(ctx,x,y,a=0,sx=1,sy=1,dx=0,dy=0){ctx.translate(x+dx,y+dy);if(a)ctx.rotate(a);if(sx!==1||sy!==1)ctx.scale(sx,sy);ctx.translate(-x,-y)}
function coeff(o,params){let n=0;for(const [k,v] of Object.entries(o||{})) n+=(params[k]||0)*v;return n}
function controlBound(o,key,params){return coeff(o?.[key],params)}
function affineFromTriangle(src,dst){
 const [a,b,c]=src,[p,q,r]=dst, x1=b[0]-a[0],y1=b[1]-a[1],x2=c[0]-a[0],y2=c[1]-a[1];
 const det=x1*y2-y1*x2;if(Math.abs(det)<1e-8)return null;
 const u1=q[0]-p[0],v1=q[1]-p[1],u2=r[0]-p[0],v2=r[1]-p[1];
 const A=(u1*y2-u2*y1)/det,B=(v1*y2-v2*y1)/det,C=(u2*x1-u1*x2)/det,D=(v2*x1-v1*x2)/det;
 return [A,B,C,D,p[0]-A*a[0]-C*a[1],p[1]-B*a[0]-D*a[1]]
}
function area(a,b,c){return (b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])}
class Rig {
 constructor(canvas,manifest,base){this.canvas=canvas;this.ctx=ctx2(canvas);this.m=manifest;this.base=base;this.images=new Map();this.params={...def};this.target={...def};this.velocity={};this.features=new Set(manifest.features||[]);this.stageHeight=386;this.zoom=1;this.viewport={width:canvas.clientWidth,height:canvas.clientHeight};this.running=true;this.clock=0;this.stats={draws:0,flip:0,loadMs:0};this.groupMap=new Map((manifest.groups||[]).map(g=>[g.id,g]));this.layers=(manifest.layers||[]).slice().sort((a,b)=>(a.order||0)-(b.order||0));}
 async load(){
  const t=performance.now(),files=new Set();
  for(const o of this.layers){if(o.file)files.add(o.file);if(o.kind==='eye'){for(const key of ['white','iris','highlight','upper','lower','closed','skin'])if(o[key]?.file)files.add(o[key].file)}
   if(o.kind==='mouth'){for(const key of ['cavity','upper','lower','teeth','tongue','closed'])if(o[key]?.file)files.add(o[key].file)}}
  await Promise.all([...files].map(file=>{if(inNode){const uri=new URL(file,this.base);const src=uri.protocol==='file:'?require('url').fileURLToPath(uri):uri.href;return require('@napi-rs/canvas').loadImage(src).then(im=>this.images.set(file,im))}return new Promise((res,rej)=>{const im=new Image();im.onload=()=>{this.images.set(file,im);res()};im.onerror=()=>rej(new Error('无法加载图层: '+file));im.src=new URL(file,this.base).href})}));
  this.stats.loadMs=performance.now()-t;
  for(const layer of this.layers){if(layer.kind==='eye'){if(!layer.white?.file||!layer.iris?.file)throw Error('eye must have actual white + iris artwork: '+layer.id);
   if(!layer.opening?.left||!layer.opening?.right||!layer.opening?.upper||!layer.opening?.lower)throw Error('eye requires opening landmarks: '+layer.id);
   const box=layer.box;if(!box||box.length!==4)throw Error('eye requires box x,y,w,h: '+layer.id);
   layer.buffer=newCanvas(box[2],box[3]);layer.maskBuffer=newCanvas(box[2],box[3]);}
  if(layer.kind==='mouth'){if(!layer.cavity?.file||!layer.upper?.file||!layer.lower?.file)throw Error('mouth requires cavity + upper + lower plates: '+layer.id);
   if(!layer.box)throw Error('mouth requires box: '+layer.id);layer.buffer=newCanvas(layer.box[2],layer.box[3]);}
  }
  return this;
 }
 set(name,value,immediate=false){if(!(name in def))return;let lo=name.startsWith('eyeOpen')||['smile','mouthOpen','breath','armLift'].includes(name)?0:-1;this.target[name]=clamp(+value,lo,1);if(immediate)this.params[name]=this.target[name];}
 setAll(p,immediate=false){for(const [k,v] of Object.entries(p))this.set(k,v,immediate)}
 reset(){this.target={...def};this.params={...def};this.velocity={}}
 spring(dt){
  // Critically damped facial control and deliberately underdamped independent hair.
  dt=clamp(dt,.001,.032);
  const p=this.params;
  for(const key of Object.keys(def)){const hair=key.startsWith('hair'),omega=hair?12: key.startsWith('eyeOpen')?38:20, damp=hair?0.78:1;
   let tar=this.target[key];
   if(hair&&!this.manualHair)tar=clamp(this.target[key]+(key==='hairX'?-p.headX*.65-p.headRoll*.3:-p.headY*.55));
   let v=this.velocity[key]||0;v+=(omega*omega*(tar-p[key])-2*damp*omega*v)*dt;
   p[key]+=v*dt;this.velocity[key]=v;
   const min=key.startsWith('eyeOpen')||['smile','mouthOpen','breath','armLift'].includes(key)?0:-1;
   if(p[key]<min||p[key]>1){p[key]=clamp(p[key],min,1);if(v*(p[key]===min?-1:1)>0)this.velocity[key]=0}
  }
 }
 groupTransform(ctx,id,p,seen=new Set()){
  if(!id)return;const g=this.groupMap.get(id);if(!g)return;if(seen.has(id))throw Error('group cycle '+id);seen.add(id);this.groupTransform(ctx,g.parent,p,seen);this.applyMotion(ctx,g,p);seen.delete(id)
 }
 applyMotion(ctx,part,p){const pivot=part.pivot||[0,0],m=part.motion||{};at(ctx,pivot[0],pivot[1],controlBound(m,'rotate',p)*Math.PI/180,1+controlBound(m,'scaleX',p),1+controlBound(m,'scaleY',p),controlBound(m,'dx',p),controlBound(m,'dy',p));}
 drawImage(ctx,layer,dx=0,dy=0){if(!layer?.file)return;const im=this.images.get(layer.file);if(!im)throw Error('missing '+layer.file);const pos=layer.origin||[0,0];ctx.drawImage(im,pos[0]+dx,pos[1]+dy,layer.size?.[0]||im.width,layer.size?.[1]||im.height);this.stats.draws++;}
 drawMesh(ctx,layer,p){
  const mesh=layer.mesh,im=this.images.get(layer.file),origin=layer.origin||[0,0];
  const w=layer.size?.[0]||im.width,h=layer.size?.[1]||im.height,nx=mesh.cols||3,ny=mesh.rows||6;
  const offX=controlBound(mesh,'dx',p),offY=controlBound(mesh,'dy',p),bend=controlBound(mesh,'bend',p);
  if(Math.hypot(offX,offY,bend)<.02){this.drawImage(ctx,layer);return}
  // UV source on the original registered sprite. Distal displacement follows squared root distance.
  const sw=im.width,sh=im.height,dir=mesh.axis||'y',reverse=mesh.reverse||false;
  let src=[],dst=[];
  for(let j=0;j<=ny;j++)for(let i=0;i<=nx;i++){
    const u=i/nx,v=j/ny,t0=dir==='x'?u:v,t=reverse?1-t0:t0,f=t*t;const qx=origin[0]+u*w,qy=origin[1]+v*h;
    src.push([u*sw,v*sh]);
    dst.push([qx+offX*f+bend*f*(u-.5),qy+offY*f]);
  }
  for(let j=0;j<ny;j++)for(let i=0;i<nx;i++){
   const a=j*(nx+1)+i,b=a+1,c=a+nx+1,d=c+1;
   for(const ix of [[a,b,d],[a,d,c]]){
    const S=ix.map(i=>src[i]),D=ix.map(i=>dst[i]);if(area(...D)<=0){this.stats.flip++;continue}
    const M=affineFromTriangle(S,D);if(!M)continue;
    ctx.save();ctx.beginPath();ctx.moveTo(...D[0]);ctx.lineTo(...D[1]);ctx.lineTo(...D[2]);ctx.closePath();ctx.clip();
    ctx.transform(...M);ctx.drawImage(im,0,0);ctx.restore();this.stats.draws++;
   }
  }
 }
 eyeShape(ctx,opening,open,ox=0,oy=0){
  // Endpoints remain anatomically fixed. Upper and lower lid curves close onto a single baseline.
  const l=opening.left,r=opening.right,upper=opening.upper,lower=opening.lower;
  const base=opening.closed||[[lerp(l[0],r[0],.33),lerp(l[1],r[1],.33)],[lerp(l[0],r[0],.67),lerp(l[1],r[1],.67)]];
  const U=upper.map((q,i)=>[lerp(base[i][0],q[0],open),lerp(base[i][1],q[1],open)]);
  const L=lower.map((q,i)=>[lerp(base[i][0],q[0],open),lerp(base[i][1],q[1],open)]);
  const q=p=>[p[0]+ox,p[1]+oy];ctx.beginPath();ctx.moveTo(...q(l));ctx.bezierCurveTo(...q(U[0]),...q(U[1]),...q(r));ctx.bezierCurveTo(...q(L[1]),...q(L[0]),...q(l));ctx.closePath()
 }
 eye(ctx,l,p){
  const [x,y,w,h]=l.box, c=l.buffer,b=ctx2(c),m=ctx2(l.maskBuffer);
  const open=clamp(p[l.openParam||('eyeOpen'+(l.side||'L'))]??1,0,1);
  if(l.skin?.file)this.drawImage(ctx,l.skin);
  const white=l.white;const gazeX=(l.travel?.[0]||0)*p.eyeX,gazeY=(l.travel?.[1]||0)*p.eyeY;
  b.setTransform(1,0,0,1,0,0);m.setTransform(1,0,0,1,0,0);b.clearRect(0,0,w,h);m.clearRect(0,0,w,h);b.save();m.save();
  if(open>.005){
   // Sclera supplies its own true alpha mask. A geometric aperture cuts the independent iris and highlights.
   this.drawImage(b,white,-x,-y);b.save();b.globalCompositeOperation='source-over';this.drawImage(b,l.iris,gazeX-x,gazeY-y);this.drawImage(b,l.highlight,gazeX-x,gazeY-y);b.restore();
   this.drawImage(m,white,-x,-y);m.globalCompositeOperation='destination-in';this.eyeShape(m,l.opening,open,-x,-y);m.fillStyle='#fff';m.fill();m.globalCompositeOperation='source-over';
  }
  b.restore();m.restore();b.save();b.globalCompositeOperation='destination-in';b.drawImage(l.maskBuffer,0,0);b.restore();ctx.drawImage(c,x,y);
  const blend=l.closed?.file?ease(0.015,.17,open):1;
  // Local independently painted eyelid textures (not a full-face crossfade).
  // Blend is restricted to the small lid aperture near complete closure.
  function lid(self,asset,upper){if(!asset?.file)return;ctx.save();const piv=asset.pivot||[(l.opening.left[0]+l.opening.right[0])/2,(l.opening.left[1]+l.opening.right[1])/2];
   const shift=(asset.blinkDown||0)*(1-open);
   ctx.globalAlpha*=blend;at(ctx,...piv,0,1,asset.blinkSquash===false?1:Math.max(.45,open*.55+.45),0,upper?shift:-shift);self.drawImage(ctx,asset);ctx.restore();}
  lid(this,l.upper,true);lid(this,l.lower,false);
  if(l.closed?.file&&blend<1){ctx.save();ctx.globalAlpha*=1-blend;this.drawImage(ctx,l.closed);ctx.restore()}
 }
 mouth(ctx,l,p){
  const opening=clamp(p.mouthOpen,0,1),smile=clamp(p.smile,0,1),center=l.center||[l.box[0]+l.box[2]/2,l.box[1]+l.box[3]/2];
  const show=ease(.025,.20,opening),sy=.13+.87*opening;
  if(l.closed?.file&&show<1){ctx.save();ctx.globalAlpha*=1-show;at(ctx,center[0],center[1],0,1+smile*.055,1,0,-.8*smile);this.drawImage(ctx,l.closed);ctx.restore()}
  if(show>0){ctx.save();ctx.globalAlpha*=show;at(ctx,center[0],center[1],0,1+smile*.055,sy,0,-.7*smile);
   // Real cavity (including actual visible enamel and tongue in its source), and separately isolated upper/lower lips.
   this.drawImage(ctx,l.cavity);this.drawImage(ctx,l.teeth);this.drawImage(ctx,l.tongue);this.drawImage(ctx,l.upper);this.drawImage(ctx,l.lower);ctx.restore()
  }
 }

 draw(){
  const c=this.canvas,ctx=this.ctx,p=this.params,m=this.m;
  this.stats.draws=0;this.stats.flip=0;
  const dpr=this.deviceScale||Math.max(1.5,Math.min(typeof window!=='undefined'?window.devicePixelRatio||1:1,2)),ww=this.viewport.width,hh=this.viewport.height;
  if(c.width!==Math.round(ww*dpr)||c.height!==Math.round(hh*dpr)){c.width=Math.round(ww*dpr);c.height=Math.round(hh*dpr)}
  ctx.setTransform(dpr,0,0,dpr,0,0);ctx.clearRect(0,0,ww,hh);
  const canvasW=m.canvas.width,canvasH=m.canvas.height;
  const fit=Math.min(this.stageHeight/canvasH,(ww-4)/canvasW,(hh-4)/canvasH);
  this.view={scale:fit,x:(ww-canvasW*fit)/2,y:(hh-canvasH*fit)/2,w:canvasW,h:canvasH};
  ctx.imageSmoothingEnabled=true;ctx.imageSmoothingQuality='high';ctx.translate(this.view.x,this.view.y);ctx.scale(fit,fit);
  for(const l of this.layers){if(l.visible===false)continue;ctx.save();this.groupTransform(ctx,l.group,p);this.applyMotion(ctx,l,p);
   if(l.kind==='eye')this.eye(ctx,l,p);else if(l.kind==='mouth')this.mouth(ctx,l,p);else if(l.kind==='legBend')BaiLegDeform.draw(this,ctx,l,p,newCanvas);else if(l.mesh)this.drawMesh(ctx,l,p);else this.drawImage(ctx,l);
   ctx.restore();
  }
  return this.view;
 }
}
function performancePose(time){
 const t=clamp(time,0,12),p={...def},band=(a,b,c,d)=>ease(a,b,t)-ease(c,d,t);
 // Notice, turn toward viewer, smile and greet, settle. Each parameter remains independently interactive.
 let glance=band(.15,.65,1.1,1.9);let rise=band(.55,2.25,7.1,9.8),waveGate=band(2.25,2.6,6.7,7.3);
 p.eyeX=-.70*glance+.40*band(6.2,6.8,8.7,9.8);p.eyeY=.40*glance;
 p.headX=-.44*glance+.30*band(6.2,6.9,8.4,9.6);p.headY=.55*glance-.48*band(1.1,2.2,7.4,9.2);
 p.headRoll=-.74*band(.7,2.0,6.9,9.3)+.22*band(7.4,8.1,9.5,10.6);
 p.smile=.8*band(1.35,2.2,7.7,9.1);p.mouthOpen=.74*band(2.12,2.55,3.1,3.7)+.42*band(5.4,5.8,6.1,6.55);
 p.browL=.4*band(1.2,2.1,7.4,9.0);p.browR=.22*p.browL;
 for(const [start,dur,which] of [[.32,.24,'L'],[.35,.22,'R'],[3.96,.27,'L'],[4.01,.23,'R'],[5.04,.44,'L'],[8.42,.24,'L'],[8.47,.20,'R'],[11.0,.23,'L'],[11.035,.22,'R']]){ const f=(t-start)/dur;if(f>0&&f<1)p['eyeOpen'+which]=Math.min(p['eyeOpen'+which],1-Math.sin(Math.PI*f)**2);}
 p.breath=(.5-.5*Math.cos(2*Math.PI*t/4))*.66;
 p.armLift=.25*rise+.20*band(1.1,2.1,2.4,3.1);
 p.elbowCurl=clamp(1-rise+.08*waveGate*Math.sin(2*Math.PI*(t-2.25)/1.5),0,1);
 p.wristWave=.65*waveGate*Math.sin(2*Math.PI*(t-2.25)/1.5+.3);
 let pl=band(1.0,2.6,8.0,10.5);p.kneeL=.68*pl*Math.sin(2*Math.PI*(t-1)/4.8);p.kneeR=.60*pl*Math.sin(2*Math.PI*(t-1.25)/4.8);p.tailSwing=.62*pl*Math.sin(2*Math.PI*(t-.7)/4.4);p.pelvisRoll=.58*pl*Math.sin(2*Math.PI*(t-.8)/5.2);
 // Delayed crown and front/back hair follow upper-body anticipation, distinct phase from leg and tail movement.
 p.hairX=.67*band(1.0,2.8,7.2,9.8)-.21*band(8.2,9.0,9.7,10.8);p.hairY=-.25*rise;
 return p;
}
function performanceX(t){return -.72*(ease(.7,1.75,t)-ease(3.1,4.05,t))+.68*(ease(5.5,6.5,t)-ease(9.55,10.8,t))}
if(!inNode){window.BaiRig=Rig;window.performancePose=performancePose;}
async function main(){
 const query=new URLSearchParams(location.search),capture=query.has('capture');
 if(capture)document.body.classList.add('capture');
 const path=query.get('manifest')||'model/manifest.json',base=new URL(path,location.href);
 const stage=document.querySelector('#stage'),canvas=document.querySelector('#art'),status=document.querySelector('#status'),ctrls=document.querySelector('#controls');
 try{
  const manifest=window.BAI_INLINE_MANIFEST||await (await fetch(base)).json();const rig=await new Rig(canvas,manifest,base).load();window.rig=rig;
  if(manifest.name)document.querySelector('#title').textContent=manifest.name;
  if(manifest.subtitle)document.querySelector('#subtitle').textContent=manifest.subtitle;
  document.querySelector('#badge').textContent=manifest.badge||'真实部件控制';
  document.querySelector('#info').textContent=(manifest.description||'独立部件图层')+'｜'+rig.layers.length+' 个绘制单元；'+rig.images.size+' 个 PNG；可用参数 '+[...rig.features].join('、');
  rig.stageHeight=+query.get('height')||386;
  let selected=0;let current='';
  for(const [section,id,label,min,max,step] of controls){
   if(section!==current){current=section;const e=document.createElement('div');e.className='section';e.textContent=section;ctrls.append(e)}
   const e=document.createElement('label');e.className='ctrl';const text=document.createElement('span');text.textContent=label;
   const inpt=document.createElement('input');inpt.type='range';inpt.min=min;inpt.max=max;inpt.step=step;inpt.value=def[id];inpt.id='p_'+id;inpt.disabled=!rig.features.has(id);
   const value=document.createElement('span');value.className='value';value.id='v_'+id;value.textContent=def[id].toFixed(2);
   if(inpt.disabled){text.style.opacity=.5;value.textContent='—'}
   e.append(text,inpt,value);ctrls.append(e);
   inpt.oninput=()=>{demo=false;rig.manualHair=id.startsWith('hair')||rig.manualHair;if(id==='breath'||id.startsWith('eyeOpen'))document.querySelector('#idle').checked=false;if(id.startsWith('eye')&&!id.startsWith('eyeOpen')||id.startsWith('head'))document.querySelector('#follow').checked=false;rig.set(id,+inpt.value);value.textContent=(+inpt.value).toFixed(2);};
  }
  let demo=false,start=0,clickBlink=0,last=performance.now(),captureMode=capture;
  function resize(){const r=stage.getBoundingClientRect();rig.viewport={width:r.width,height:r.height};rig.draw()}
  const observer=new ResizeObserver(resize);observer.observe(stage);
  function size(n){rig.stageHeight=n;for(const v of [386,580,960])document.querySelector('#s'+v)?.classList.toggle('active',v===n);if(!capture){stage.style.height=Math.min(n+42,Math.max(440,window.innerHeight-120))+'px'}resize()}
  for(const n of [386,580,960])document.querySelector('#s'+n).onclick=()=>size(n);
  if(!capture)size(rig.stageHeight);
  for(const n of ['dark','light','clear'])document.querySelector('#'+n).onclick=()=>{stage.classList.toggle('light',n==='light');stage.classList.toggle('clear',n==='clear');for(const k of ['dark','light','clear'])document.querySelector('#'+k).classList.toggle('active',k===n)}
  stage.onpointermove=e=>{if(demo||capture||!document.querySelector('#follow').checked)return;const b=stage.getBoundingClientRect(),x=clamp((e.clientX-b.left-b.width/2)/(b.width*.45)),y=clamp((e.clientY-b.top-b.height*.42)/(b.height*.5));if(rig.features.has('eyeX'))rig.set('eyeX',x);if(rig.features.has('eyeY'))rig.set('eyeY',y);if(rig.features.has('headX'))rig.set('headX',x*.35);if(rig.features.has('headY'))rig.set('headY',y*.30)};
  stage.onpointerleave=()=>{if(!demo&&!capture){rig.set('eyeX',0);rig.set('eyeY',0);rig.set('headX',0);rig.set('headY',0)}};
  stage.onclick=()=>{if(!demo&&!capture)clickBlink=performance.now()};
  document.querySelector('#play').onclick=()=>{demo=true;start=performance.now();rig.manualHair=false;rig.reset()};
  document.querySelector('#reset').onclick=()=>{demo=false;rig.manualHair=false;rig.reset();};
  let frames=0,ts=performance.now(),idleStart=ts;
  function loop(now){
   if(!rig.running)return;
   if(!captureMode){
    let dt=Math.min(.032,(now-last)/1000);last=now;
    if(demo){const sec=(now-start)/1000;if(sec>12){demo=false;rig.reset()}else rig.setAll(performancePose(sec))}
    else {
     if(document.querySelector('#idle').checked){const t=(now-idleStart)/1000;rig.set('breath',(.5-.5*Math.cos(2*Math.PI*t/5.3))*.52);const period=4.9,blinkTime=(t+1.4)%period;for(const [i,key] of [[0,'eyeOpenL'],[.027,'eyeOpenR']]){const a=(blinkTime-i)/.28;rig.set(key,a>0&&a<1?1-Math.sin(Math.PI*a)**2:1)}}
     if(clickBlink){const a=(now-clickBlink)/240;if(a<1){const k=1-Math.sin(Math.PI*a)**2;rig.set('eyeOpenL',k);rig.set('eyeOpenR',k)}else{clickBlink=0;rig.set('eyeOpenL',1);rig.set('eyeOpenR',1)}}
    }
    rig.spring(dt);
   }
   rig.draw();frames++;
   if(!captureMode&&now-ts>170){
    for(const [,id] of controls){const v=document.querySelector('#v_'+id),input=document.querySelector('#p_'+id);if(v&&!input.disabled&&document.activeElement!==input){v.textContent=rig.params[id].toFixed(2);input.value=rig.params[id]}}
    status.textContent=(demo?'演示中 '+((now-start)/1000).toFixed(1)+'s':'实时参数')+' · '+Math.round(1000*frames/(now-ts))+'fps · '+rig.stats.draws+' 次部件绘制'+(rig.stats.flip?' · 网格翻折 '+rig.stats.flip:'');ts=now;frames=0;
   } requestAnimationFrame(loop);
  }
  window.capturePose=p=>{captureMode=true;rig.reset();rig.manualHair=true;rig.setAll(p,true);rig.draw();return {params:copy(rig.params),view:rig.view,stats:copy(rig.stats)}};
  window.captureAt=t=>window.capturePose(performancePose(t));
  window.setArtHeight=n=>{rig.stageHeight=n;rig.draw()};
  window.ready=true;
  resize();requestAnimationFrame(loop)
 }catch(e){status.textContent='加载失败: '+e.message;status.classList.add('error');window.loadError=e.stack;console.error(e)}
}
if(!inNode)document.addEventListener('DOMContentLoaded',main);
// Export geometry helpers for automated tests.
if(inNode)module.exports={Rig,performancePose,math:{affineFromTriangle,area,clamp,lerp,sm}};else window.BaiMath={affineFromTriangle,area,clamp,lerp,sm};
